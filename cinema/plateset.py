"""Resolve every actor to one region of an unmodified original casting sheet."""
from castbook import *
from functools import lru_cache
@lru_cache(None)
def get(p):return json.loads(p.read_text(encoding='utf8'))
@lru_cache(None)
def image_info(f):
 from PIL import Image
 with Image.open(f)as img:
  return img.size,sha(f)
def display(i):
 return {106:'薛蝌'}.get(i,ALL[i])
def portrait(i,*,loading=False):
 if i in (0,76):return None
 if i<33:
  f,n=photos(i);sheet=list(SHEETS.keys()).index(SIDES[i][0])+1
  expected=get(ROOT/'portraits.json')[i-1]
  assert sha_cached(f)==expected['sha256']and n+1==expected['slot'] and expected['name']==ALL[i]
  rows=1
 else:
  group,n=divmod(i-33,8)
  f=W/'anti/players'/('group13.jpg' if group==0 else 'group02.jpg' if group==1 else f'group{group+1:02}.png')
  if loading and not f.exists():return None
  sheet=9+group;rows=2
 (w,h),hashcode=image_info(f)
 assert abs(4/rows*.75-w/h)<.012,(w,h,f)
 x=n%4;y=n//4
 # The trim stays within each tile, with no neighboring panel or updo visible.
 tw,th=w/4,h/rows
 margin=0 if rows==1 else .018 if i<49 else .0137
 height=int(round((th*(1-2*margin))/4))*4
 width=height//4*3
 box=[round((x+.5)*tw-width*.5),round((y+.5)*th-height*.5),width,height]
 return dict(source=f,index=sheet,key=f'Plate{sheet:02}'+f.suffix,x=x,y=y,rowCount=rows,slot=n+1,sha256=hashcode,
             width=w,height=h,crop=box,origin='Antigravity' if sheet in (9,10) else 'ImageGen')
@lru_cache(None)
def sha_cached(f):return sha(f)
def serialize(i,loading=False):
 a=portrait(i,loading=loading)
 if a is None:return None
 a=a.copy();a.pop('source')
 return a
def verify(i):
 p=portrait(i)
 assert p
 lock=ROOT/'cast.lock.json'
 if lock.exists():
  expected=get(lock)['voices'][i]
  assert expected['name']==ALL[i] and expected['portrait']==serialize(i),(i,ALL[i],'face changed')
 return p
if __name__=='__main__':
 records=[serialize(i,True)for i in range(len(ALL))]
 print(len([p for p in records if p]),'portraits',len(set((p['slot'],p['sha256'])for p in records if p)))

