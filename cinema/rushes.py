from inspectshots import *
get=lambda p:json.loads(p.read_text(encoding='utf-8'))
a,b=map(int,sys.argv[1:3]);frame=int(sys.argv[3]) if len(sys.argv)>3 else 95
shots=get(UE/'Utilities/RubyFilm/Lenses.json')['shots']
tags=[v[0]for v in shots[a:b]]
sheet(tags,col=5,rows=40,ww=180,frame=frame,name=f'rush-{a}-{frame}')
print('Rushes',len(tags),frame,flush=True)

