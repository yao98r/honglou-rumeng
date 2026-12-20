"""Build uncompressed source pixels for UE texture arrays directly from verified
original scans, preserving all levels and the handcrafted palette. Source data
is compressed losslessly per slice for the commandlet. UE owns platform encoding.
"""
from pathlib import Path
from PIL import Image
import numpy as np
import zlib,io,hashlib,struct,json,time,argparse
BASE=Path(__file__).resolve().parent
ROOT=BASE.parents[1]
SOURCE=BASE/'Sources'
U32=struct.Struct('<I')
config=[]
START=time.time()

def center(color,index):
    pixels=np.asarray(color.convert('RGB'),dtype=np.float32)
    mag=pixels.mean(axis=2,keepdims=True)
    if index in (11,12):
        if index==12:mag=pixels.max(axis=2,keepdims=True)
        pixels=mag.repeat(3,axis=2)
    mean=pixels.mean(axis=(0,1),keepdims=True)
    chroma=(pixels+17.)/(mean+17.)
    tone=(mag+16.)/(mag.mean()+16.)
    weight=.91 if index in (4,5,6,7,9,10,13,15,16,17,18) else .42
    amount=.91 if index not in (2,12,14) else 1.96
    return Image.fromarray(np.clip(128.+((chroma*weight+tone*(1-weight))-1.)*amount*136.,7,249).astype('B'))

def verified(path,h):
    with path.open('rb') as stream:hashval=hashlib.file_digest(stream,'sha256').hexdigest()
    if hashval.lower()!=h.lower():raise ValueError('Source changed '+str(path))
    return path

def stack(name,N,images,*,srgb=False,gray=False,clamp=False,hi=False):
    fp=SOURCE/(name+'.rbt')
    tmp=fp.with_suffix('.tmp')
    width=height=0
    amount=0
    sections=[]
    flags=srgb+2*gray+4*clamp+8*hi
    with tmp.open('wb') as stream:
        for im in images:
            if amount==0:
                width,height=im.size
                stream.write(struct.pack('<4sIIIII',b'RBT5',1,width,height,N,flags))
            assert im.size==(width,height),(im.size,name)
            raw=im.convert('L').tobytes() if gray else im.convert('RGBA').tobytes('raw','BGRA')
            data=zlib.compress(raw,2)
            check=zlib.crc32(raw)
            assert zlib.decompress(data)==raw
            stream.write(struct.pack('<III',len(raw),len(data),check))
            stream.write(data)
            sections.append(check)
            amount+=1
    assert amount==N
    tmp.replace(fp)
    with fp.open('rb') as f:sha=hashlib.file_digest(f,'sha256').hexdigest()
    config.append(dict(name=name,w=width,h=height,slices=N,flags=int(flags),crc32=sections,sha256=sha))
    print('Texture',name,width,height,N,fp.stat().st_size,round(time.time()-START,2),flush=True)

def pages(path,N):
    with path.open('rb') as f:
        total,side=struct.unpack('<II',f.read(8))
        assert total==N
        for i in range(total):
            raw=f.read(U32.unpack(f.read(4))[0])
            im=Image.open(io.BytesIO(raw))
            im.load()
            assert im.size==(side,side)
            yield im
        assert not f.read(1)

def physical(library,detail):
    records=json.loads((library/'used.json').read_bytes())
    for i,item in enumerate(records):
        def photo(slot):
            f=item['files'][slot]
            path=verified(library/f['file'],f['sha256'])
            return Image.open(path).convert('RGB').resize((2048,2048),Image.Resampling.LANCZOS)
        if not detail:
            yield center(photo('Diffuse'),i)
        else:
            x,y,_=photo('nor_gl').split()
            ao,rough,_=photo('arm').split()
            # UE's normal green convention differs from the survey. Invert
            # only at shading, so this source preserves the measurements.
            yield Image.merge('RGBA',(x,y,rough,ao))

def banks(library,detail):
    records=json.loads((library/'used-models.json').read_bytes())
    for i,item in enumerate(records):
        key=item['key']
        for f in item['files'].values():verified(library/f['file'],f['sha256'])
        directory=library/key
        gltf=json.loads((directory/(key+'.gltf')).read_bytes())
        normals,colour,rough=[Image.open(directory/entry['uri']).convert('RGB') for entry in gltf['images']]
        if detail:
            ao,r,_=rough.split()
            if i<=1:ao=Image.new('L',normals.size,248)
            x,y,_=normals.split()
            yield Image.merge('RGBA',(x,y,r,ao))
        else:
            if i>=4:colour.putalpha(Image.open(directory/'textures'/'alpha.png').convert('L'))
            yield colour

def extract(src,library):
    SOURCE.mkdir(parents=True,exist_ok=True)
    stack('T_ClothAndStone',70,pages(src/'surfaces.hb',70),srgb=True)
    stack('T_Couplets',171,pages(src/'plaques.hb',171),srgb=True,clamp=True)
    stack('T_GoldEdge',171,pages(src/'gilding.hb',171),gray=True,clamp=True,hi=True)
    for flag in (False,True):
        key='Grain' if flag else 'Color'
        stack('T_Studio'+key,19,physical(library,flag),hi=True)
        stack('T_Bank'+key,6,banks(library,flag),srgb=not flag,hi=True)
    stack('T_Canopy',1,[Image.open(src/'lumen.hb')],clamp=True,hi=True)
    with (src/'meadow.hb').open('rb') as f:
        w,h,a,b,n,scale,ox,oz,_,_=struct.unpack('<6I4f',f.read(40))
        cells=Image.open(io.BytesIO(f.read(n))).convert('LA')
        assert cells.size==(w,h)
        ground,wet=cells.split()
        stack('T_Drainage',1,[Image.merge('RGB',(ground,wet,Image.new('L',(w,h),0)))],clamp=True)
    for mark in ('compass','jade','seal','silk','sprig','title','wash'):
        stack('T_UI_'+mark.title(),1,[Image.open(src/(mark+'.hb'))],clamp=True,hi=True,srgb=True)
    (SOURCE/'surface.json').write_text(json.dumps({'maps':config,'field':[ox,oz,w/scale,h/scale]},indent=2),encoding='utf8')
    print(len(config),'sources',sum(v['slices'] for v in config),'images')
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--source',type=Path,default=ROOT.parent/'RedChamber'/'content')
    p.add_argument('--library',type=Path,default=ROOT.parent/'art'/'library')
    args=p.parse_args()
    extract(args.source,args.library)
