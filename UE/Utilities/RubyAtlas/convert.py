"""Lossless pixel-for-pixel container conversion, without scaling or cropping."""
from pathlib import Path
from hashlib import sha256
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]

def convert(source=None):
    src=Path(source)if source else ROOT.parent/'RedChamber/content/map.hb'
    output=ROOT/'Content/Honglou/Data/MapBase.png'
    with Image.open(src) as im:
        assert im.format=='WEBP' and im.size==(5888,5760)
        input_hash=sha256(im.convert('RGB').tobytes()).hexdigest()
        output.parent.mkdir(parents=True,exist_ok=True)
        with output.with_suffix('.tmp').open('wb') as data:
            im.convert('RGB').save(data,format='PNG',compress_level=4)
    with Image.open(output.with_suffix('.tmp'))as png:
        assert png.size==(5888,5760)
        out_hash=sha256(png.convert('RGB').tobytes()).hexdigest()
        assert input_hash==out_hash
    output.with_suffix('.tmp').replace(output)
    print(output,output.stat().st_size,out_hash)

if __name__=='__main__':
    import sys
    convert(*sys.argv[1:])

