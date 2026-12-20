from castbook import *
plan=UE/'Utilities/RubyFilm'
shots=json.loads((plan/'Lenses.json').read_text(encoding='utf8'))['shots']
def add(run,sets):
 queue=[]
 for item in sets:
  s,takes=item
  for v in shots:
   if v[0].split('-h')[0]!=s:continue
   for w,(tilt,lens,height,back,pitch,yaw) in enumerate(takes):
    arg=v.copy()
    arg[0]+=f'-r{run}a{w}'
    arg[4:6]=[tilt,lens];arg.extend([height,back,pitch,yaw])
    queue.append(arg)
   print(v[0],len(takes))
 save(plan/f'scenery-{run:03}.json',dict(shots=queue))
 print(run,len(queue))
if __name__=='__main__':
 add(3,[
 ('s0096',[(65,68,156,357,4,72),(-65,68,169,325,5,-51),(179,70,154,180,5,160),(120,74,330,550,-12,90)]),
 ('s0279',[(0,68,135,460,1,2),(-21,63,157,176,1,-13),(170,59,169,129,0,165)]),
 ('s0430',[(0,61,141,370,-1,2),(-27,72,137,352,2,-15)]),
 ('s0307',[(26,55,142,201,4,13),(-20,61,159,247,5,-16)]),
 ('s1197',[(0,66,128,440,1,0),(24,74,154,714,-2,13),(-31,57,170,306,2,-20)]),
 ('i3215',[(-8,65,138,130,5,4),(143,75,155,104,3,154),(51,70,161,9,12,57)])
 ])

