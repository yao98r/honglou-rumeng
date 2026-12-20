"""Small, original foley studies for an old scarf and a letter.
Reproducible grain impulses in the same room as the earlier modal strikes."""
from foley import *
def envelope(time,center,duration):return np.exp(-((time-center)/duration)**2)
def silk():
 t=np.arange(round(SR*2.7))/SR
 x=0.
 for a,w,vol in [(.31,.14,.52),(.76,.11,.37),(1.11,.32,.79),(1.511,.217,.53),(1.81,.084,.59),(2.12,.184,.32)]:
  close=noise(t,693,3476)+noise(t,226,653)*.81+noise(t,5291,10511)*.267
  x+=envelope(t,a,w)*close*vol*(.76+.22*noise(t,9,26))
 x+=.17*noise(t,102,384)*envelope(t,1.635,.231)
 save_pcm('silk',x,.42)
def brush():
 t=np.arange(round(SR*3.53))/SR
 x=np.zeros(len(t))
 for j in range(27):
  pos=.076+.118*j+.024*rng.normal()
  a=rng.uniform(.19,.74)
  d=rng.uniform(.018,.074)
  z=noise(t,1516,6187)+.235*noise(t,517,1418)
  x+=envelope(t,pos,d)*a*z*(1.+.289*np.sin(t*math.tau*(42.+9.*j)))
 save_pcm('brush',x,.39)
def basin():
 t=np.arange(round(SR*2.5))/SR
 x=noise(t,76,234)*envelope(t,.091,.055)*.147
 for k,f in enumerate((232.,455.19,633.,941.36,1317.,1843.,2366.41,3148.18)):
  x+=ring(t,.093+.00042*k,f,2.4+.391*k,.12)*(.59/(k+1.)**.731)
 x+=.14*noise(t,381,1753)*envelope(t,.096,.009)
 save_pcm('basin',x,.554)
def wick():
 t=np.arange(round(SR*2.1))/SR
 x=noise(t,3478,9482)*envelope(t,.278,.056)*.54
 x+=noise(t,183,483)*envelope(t,.226,.17)*.841
 x+=noise(t,1377,3414)*envelope(t,.337,.21)*.498
 save_pcm('wick',x,.41)
if __name__=='__main__':
 silk();brush();basin();wick()
 print('FOLEY brush, silk, bronze, wick.')

