"""Package and independently verify the two script buses.
One mono WAV for each unit; they stay separate from MP4, ambience, music and effects."""
from continuity import *
import struct,os,wave,hashlib,sys,shutil
from collections import Counter
from pathlib import Path
BANK=CONTENT/'VoiceBook'
def groups(entry):
 out=[];last=0
 for k,i,ts in zip(entry['keys'],entry['actors'],entry['start'],strict=True):
  a=file(k)
  samples=(a.stat().st_size-44)//2
  start=ts*TICKS
  assert start>=last and samples>0 and k[:3]==entry['keys'][0][:3]
  last=start+samples
  out.append([k,i,start,samples])
 assert len(out)in(1,3) and last<=entry['frames']*TICKS
 return out
def relpath(k,i):
 assert re.fullmatch(r'[0-9]{3}-[0-9]{2}-(?:[NQF]|P[0-9]{2,3})',k)
 return Path('Narrator'if i in(0,76)else'Dialogue')/('C'+k[:3])/(k+'.wav')
def master(p,num):
 if p.stat().st_size!=44+2*num:raise ValueError((p,num))
 with p.open('rb')as f:
  head=f.read(44);raw=f.read()
 chunks=struct.unpack('<4sI8sIHHIIHH4sI',head)
 assert chunks==(b'RIFF',36+2*num,b'WAVEfmt ',16,1,1,24000,48000,2,16,b'data',2*num),p
 return hashlib.sha256(raw).hexdigest()
def compile_index(path=SRC/'ReelProgram.json'):
 old=json.loads(path.read_bytes());edits=json.loads((ROOT/'edits.json').read_bytes())
 assert len(old)==len(edits)==2784
 n=0
 for k,entry in edits.items():
  lines=groups(entry)
  old[k]=old[k][:2]+[lines];n+=len(lines)
 temp=path.with_suffix('.timing.tmp')
 save(temp,old,None);os.replace(temp,path)
 print('Timing',n,'in',len(old),'reels',flush=True)
def check(target,copy=False,expected=False):
 ref=json.loads((SRC/'ReelProgram.json').read_bytes())
 info={};cnt=Counter();total=0;t0=time.perf_counter()
 for reelkey,profile in ref.items():
  assert len(profile)==3
  for k,i,at,num in profile[2]:
   source=file(k)
   destination=target/relpath(k,i)
   q=data(k)
   assert i==q['actor'] and q['unit']==k and q['voice']==bible()[i]['hash']
   if expected and i==0:assert q['readingEdition']>=3,k
   assert k not in info
   if copy:
    destination.parent.mkdir(parents=True,exist_ok=True)
    if not destination.exists()or not destination.samefile(source):
     temp=destination.with_suffix('.part.wav')
     if temp.exists():raise RuntimeError('incomplete copy '+str(temp))
     try:os.link(source,temp)
     except OSError:shutil.copyfile(source,temp)
     assert master(temp,num)==q['pcm']
     os.replace(temp,destination)
   assert master(destination,num)==q['pcm'],str(destination)
   info[k]=[destination.relative_to(target).as_posix(),i,at,num,q['pcm'],reelkey]
   cnt[relpath(k,i).parts[0]]+=1
   total+=num
 assert sum(cnt.values())==len(info)==5214 and len(list(target.rglob('*.wav')))==5214
 save(ROOT/'qa/voicebook-proof.json',dict(voices=info,n=cnt,seconds=total/24000.),None)
 print('VOICEBOOK',target,cnt,len(info),round(total/24000.,2),'s',round(time.perf_counter()-t0,2),'sec taken',flush=True)
if __name__=='__main__':
 tasks=sys.argv[1:]
 if 'index'in tasks:compile_index()
 if 'install'in tasks:check(BANK,True,'final'in tasks)
 if 'verify'in tasks:check(Path(tasks[-1]),False,'final'in tasks)

