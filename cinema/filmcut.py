"""Honglou: conform each beat from real garden tracking shots, licensed synthetic speech and in-character takes."""
from continuity import *
from plateset import get
import subprocess,os,sys,argparse,numpy as np,wave,traceback
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache
from drape import make_alpha
FORMAT=9
REPORT=ROOT/'reports'
EXTRA=ROOT/'inserts'
AWARE=UE/'Utilities/RubySeason/Sources'
SH=ROOT/'qa'
SEED=1171
FPS=24
def stamp(s):return int.from_bytes(hashlib.sha256(s.encode()).digest()[:4],'little')
def realfile(b,i):return MOV/reel(b,i)
def note(b,i):return REPORT/(reel(b,i)+'.json')
def valid(path):return path.is_file()and path.stat().st_size>4096
@lru_cache(256)
def baseline(path,mt):
 with wave.open(str(path))as f:
  assert f.getnchannels()==1 and f.getframerate()==24000
  return f.readframes(f.getnframes())
def mix(cuts,frames,fp):
 # Preserve the master voice to sample accuracy. UE provides spatial wind, water and the score,
 # so changing music or ambience in the player never turns down character dialogue.
 buf=bytearray(frames*TICKS*2)
 for v in cuts:
  f=file(v['k']);x=baseline(f,f.stat().st_mtime_ns)
  assert hashlib.sha256(x).hexdigest()==v['m']['pcm']
  pos=v['s']*TICKS*2
  assert pos+len(x)<=len(buf)
  buf[pos:pos+len(x)]=x
 with wave.open(str(fp),'wb')as stream:
  stream.setparams((1,2,24000,len(buf)//2,'NONE','not compressed'))
  stream.writeframes(bytes(buf))
@lru_cache(None)
def sites():return get(ROOT/'locations.json')
def choose(b,i):
 timing=sites()[b['key']]
 ordinal=b['ordinal'];cover=timing['cover'];interior=timing['inside']
 # Aligned to one site/time/weather only. The only cutaways allowed are explicitly authored.
 a=interior[0]if interior else cover
 r=interior[-1]if interior else cover
 item=[a if (ordinal+i)%2==0 else r] if i else ([cover,a,r]if ordinal%3 else [a,cover,r])
 if not i and len(interior)==1 and item[1]==item[2]and ordinal%2:item[2]=cover
 if not i and len(interior)==2 and ordinal%3==0:item[1]=r;item[2]=cover
 return [SHOTS/(q+'.mp4')for q in item]
RETAKES=ROOT/'retakes.json'
@lru_cache(4)
def indexfile(path,mt):return get(path)
def fresh(path):return indexfile(path,path.stat().st_mtime_ns)
def shotPath(b,i,segment,normal):
 f=EXTRA/(key(b)+'-'+segment+'.mp4')
 if not i and valid(f):return f
 if RETAKES.exists():
  alt=fresh(RETAKES).get(normal.stem)
  if alt:return SHOTS.parent/alt
 return normal

def performance(k,actor):return actor not in (0,76)and k!='001-02-Q'
def needs(b,i):
 ret=[];src=choose(b,i)
 for kind,location in zip(one(b,i),src):
  for f in [file(kind),file(kind).with_suffix('.json'),shotPath(b,i,kind.split('-')[-1],location)]:
   if not valid(f)if f.suffix=='.mp4'else not f.is_file():ret.append(f.name)
  k=(i if i else speaker(b)if kind.endswith('Q')else 0)
  if performance(kind,k)and(not valid(take(kind)) or not (ROOT/'certificates'/kind[:3]/(kind+'.json')).is_file()):ret.append(take(kind).name)
 return ret
def cert(k,m):
 c=get(ROOT/'certificates'/k[:3]/(k+'.json'))
 assert m['actor']==c['character'] and m['voice']==c['voice'] and m['pcm']==c['pcm']
 im=bible()[m['actor']]['portrait']
 assert im['sha256']==c['portrait']and im['slot']==c['panel']
 assert c['bytes']==take(k).stat().st_size
 return c
def grade(b,inside=False,acting=False):
 h=b['hour'];c=b['climate']
 if acting:
  # Subtle grade per light source, preserving eye colour and exposure on the same performer.
  return (',eq=brightness=-0.016:contrast=1.01:gamma=0.99:saturation=.94'if h==0 else
   ',eq=brightness=-0.044:gamma=0.91:saturation=.86,colorbalance=bs=.047:bm=.038:rs=-.018'if h==3 else
   ',eq=brightness=-0.008:gamma=.972:saturation=.95,colorbalance=rm=.031:bm=-.023'if h==2 or inside else
   ',eq=brightness=0.012:saturation=0.97')
 return (',eq=brightness=-.013:saturation=.80:contrast=.94:gamma=.95'if h==1 and not inside else
 ',eq=brightness=-.018:saturation=.84:contrast=.98:gamma=1.02'if h!=3 else
 ',eq=saturation=.93:contrast=1.019:gamma=1.34:gamma_weight=.77:brightness=-.005')
@lru_cache(2048)
def checksum(path,mt):return sha(path)
def fingerprint(path):return checksum(path,path.stat().st_mtime_ns)
def proof(b,i):
 inputs=[]
 for unit,bg in zip(one(b,i),choose(b,i)):
  shot=shotPath(b,i,unit.split('-')[-1],bg)
  m=data(unit)
  inputs.append([unit,m['pcm'],shot.name,fingerprint(shot),fingerprint(take(unit)) if performance(unit,m['actor'])else''])
 if b['hour']==3:inputs.append(['moonlight',grade(b)])
 return hashlib.sha256(str(inputs).encode('utf8')).hexdigest()
def compile_clip(b,i,args):
 dest=realfile(b,i);dest.parent.mkdir(exist_ok=True,parents=True)
 rec=note(b,i)
 name=reel(b,i)
 if args.check and needs(b,i):return None,False
 stampid=proof(b,i)
 if not args.force and valid(dest)and rec.exists():
  saved=get(rec)
  if (saved['format']==FORMAT or (saved['format']==8 and not i and speaker(b)in(0,76))) and saved.get('inputs')==stampid and saved['bytes']==dest.stat().st_size and saved['hash']==sha(dest):return saved,False
 st=time.perf_counter()
 lines,cuts,frames=edit(b,i,strict=not args.pretest)
 if not args.pretest:assert lines==fresh(SRC/'Reels.json')[name],name+' subtitles'
 local=ROOT/'scratch'/name.replace('/','-')[:-4]
 local.mkdir(parents=True,exist_ok=True)
 track=local/'dialogue.wav'
 mix(cuts,frames,track)
 target=dest.with_suffix('.tmp.mp4')
 base=stamp(name);sources=choose(b,i)
 argsin=[];graph=[];tracks=[];notes=[];tmp=[track]
 ff=[FF,'-y','-v','error','-nostdin','-filter_complex_threads',str(args.threads),'-filter_threads','1']
 def add(p):
  count=len(argsin)//4
  argsin.extend(['-threads','1','-i',str(p)])
  return count
 for part,(v,source) in enumerate(zip(cuts,sources)):
  k=v['k'];m=v['m'];length=v['span']
  kind=k.split('-')[-1]
  footage=shotPath(b,i,kind,source)
  insert=footage.parent==EXTRA
  n=add(footage)
  face=performance(k,m['actor'])
  staging=dict(segment=k,shot=footage.name,frames=length,actor=m['actor'],voice=m['voice'],pcm=m['pcm'],at=v['s'])
  notes.append(staging)
  focus=source.stem[0]=='i' or b['site']>=1292
  t=length/FPS
  if not insert:
   tight=kind=='F' or (kind=='Q'and not face and base%2==0)
   h=608 if tight and not focus else 656 if tight else 672 if face else 720
   w=int(h*16/9)//2*2
   x=((1280-w)*[.5,.27,.72][(part+base)%3])//2*2
   y=((720-h)*[.53,.38,.61][(part+base)%3])//2*2
   setup=f"crop={w}:{h}:{int(x)}:{int(y)},"
   if face:setup+='scale=640:360:flags=bicubic,boxblur=4:2,scale=1280:720:flags=bicubic'
   else:setup+='scale=1280:720:flags=bicubic'
   setup+=grade(b,focus,False)
   if b['hour']==3 and b['site']in(96,1197):setup+=',eq=gamma=1.18:brightness=.037:saturation=1.02'
   if face:setup+=',eq=saturation=.82:brightness=-.024:contrast=.947'
   # Off-speed dolly for a single shot with the pan movement spread over the full line.
   setup+=f',settb=1/24000,setpts=(PTS-STARTPTS)*{max(1,length-1)/191:.10f},fps=24'
  else:
   setup='scale=1280:720:flags=bicubic,fps=24'
  layer='screen'+str(part)
  graph.append(f'[{n}:v]{setup},tpad=stop_mode=clone:stop=12,trim=end_frame={length},setsar=1,settb=1/24,setpts=N,format=yuv420p[{layer}]')
  if face:
   a=cert(k,m)
   assert a['hash']==fingerprint(take(k))
   mask=local/'matte.mkv'
   tmp.append(mask)
   perf=take(k)
   md=make_alpha(perf,mask,hz=args.hz)
   staging['edge']=md;staging['performance']=a['hash'];staging['face']=a['portrait'];staging['panel']=a['panel']
   j=add(perf);l=add(mask)
   # Place one tight, life-size closeup using the true animated matte. The cut never claims
   # a second party or a letter writer is present in the 3D environment.
   width=[570,606,594][(m['actor']+base)%3]
   # The upper matte of each shoulder must remain within the safe crop, even at maximum motion.
   cover=math.ceil((677-32)*384/max(376,md['edge']-5)/6)*6
   width=max(cover,width);height=width//3*4
   staging['crop']=width
   cx=[.39,.59,.455,.55][base%4]
   tx=round(1280*cx-width/2)//2*2
   top=32
   if i:tx=round(640-width/2+(-42 if base%2 else 42))
   # Pay for the 160ms handle in the take. Shift only the overlay, never the PCM master.
   start=v['open']/24.-a['head']
   ofs=max(0,round(start*24))
   graph.extend([f'[{j}:v]format=yuv444p{grade(b,focus,True)}[rgb]',f'[{l}:v]format=gray[alpha]',
   f'[rgb][alpha]alphamerge,scale={width}:{height}:flags=bicubic,setsar=1,format=yuva420p,fps=24,tpad=start_mode=clone:start={ofs}:stop_mode=clone:stop=9,trim=end_frame={length},settb=1/24,setpts=N[performer]',
   f'[{layer}][performer]overlay={tx}:{top}:eof_action=repeat:format=yuv420[composite]'])
   layer='composite'
  tracks.append('['+layer+']')
 graph.append(''.join(tracks)+(f'concat=n={len(tracks)}:v=1:a=0,'if len(tracks)>1 else'')+
 f'fps=24,trim=end_frame={frames},setsar=1,drawbox=x=0:y=0:w=iw:h=39:color=0x080f0d:t=fill,drawbox=x=0:y=ih-44:w=iw:h=46:color=0x080f0d:t=fill,fade=in:s=0:n=7,fade=out:s={frames-7}:n=7,format=yuv420p[programme]')
 a=add(track)
 enc=['-c:v','libx264','-threads',str(args.threads),'-preset',args.preset,'-crf',str(args.crf),'-maxrate','4600k','-bufsize','8M','-g','48','-bf','2','-profile:v','high','-level','4.0']
 finish=['-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-ar','48000','-ac','2','-c:a','aac','-b:a','128k','-movflags','+faststart','-metadata','title='+name,
          '-metadata','comment=Honglou-Film-'+str(FORMAT),'-fps_mode','cfr',str(target)]
 cmd=ff+argsin+['-filter_complex',';'.join(graph),'-map','[programme]','-map',f'{a}:a']+enc+finish
 rc=subprocess.run(cmd,capture_output=True)
 if rc.returncode:
  save(SH/'cut-fail.json',cmd)
  raise RuntimeError(k+' '+rc.stderr.decode('utf8',errors='replace')[-960:])
 assert valid(target)
 os.replace(target,dest)
 report=dict(format=FORMAT,inputs=stampid,key=name,frames=frames,duration=round(frames/24,5),cues=len(lines),parts=notes,bytes=dest.stat().st_size,hash=sha(dest),elapsed=round(time.perf_counter()-st,2))
 save(rec,report,None)
 for f in tmp:
  if f.is_file() and f.resolve().parent==local.resolve():f.unlink()
 if not list(local.iterdir()):local.rmdir()
 return report,True
def main():
 ap=argparse.ArgumentParser()
 ap.add_argument('--first',type=int,default=1);ap.add_argument('--end',type=int,default=121)
 ap.add_argument('--threads',type=int,default=5);ap.add_argument('--crf',type=int,default=20)
 ap.add_argument('--preset',default='veryfast');ap.add_argument('--hz',type=float,default=4.)
 ap.add_argument('--force',action='store_true');ap.add_argument('--check',action='store_true')
 ap.add_argument('--pretest',action='store_true');ap.add_argument('--plain',action='store_true');ap.add_argument('--only',default='')
 args=ap.parse_args();start=time.perf_counter();ready=new=missing=hits=0
 total_size=runtime=0
 chosen=set(args.only.split(','))
 for b,i in orders():
  if not args.first<=b['n']<args.end:continue
  if args.plain and (i or speaker(b)not in (0,76)):continue
  if args.only and reel(b,i)[:-4]not in chosen:continue
  hits+=1
  rec,created=compile_clip(b,i,args)
  if not rec:
   missing+=1;continue
  ready+=1
  if created:
   runtime+=rec['duration'];new+=1;total_size+=rec['bytes']
   if new<=8 or new%10==0:print('FILM',new,rec['key'],rec['frames'],rec['elapsed'],'actual',round(runtime/60,1),'minutes',round(total_size/1e6,1),'MB elapsed',round(time.perf_counter()-start,1),flush=True)
  if (SH/'filmcut.stop').exists():break
 print('CUT',hits,ready,'new',new,'waiting',missing,'seconds',round(runtime,1),'elapsed',round(time.perf_counter()-start,1),flush=True)
if __name__=='__main__':main()

