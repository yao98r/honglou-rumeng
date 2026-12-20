// First month, night. Lighted banks, artificial paper blossoms and nacre water lilies.
const vec3 red=vec3(1.,.118,.031),amber=vec3(1.162,.513,.091),moon=vec3(.386,.836,1.23);
vec3 eye,ray;float dist;
float wmod(float a,float w){return mod(a+.5*w,w)-.5*w;}
float tor(float r,float d){return soft(r+.002,r-.001,d);}
vec3 lantern(vec2 p,float id,float near,float intensity){
 // Silken ribbing, foot and tassel
 float seed=h1(4.57+id*10.79);
 vec3 hue=mix(red,amber,soft(.27,.48,seed));
 hue=mix(hue,vec3(.53,.926,1.),soft(.83,.92,seed));
 float r=length(p);
 float fade=exp(-r*r*.07);
 float x=abs(p.x),y=abs(p.y);
 vec3 halo=hue*(.319*fade+.773*exp(-1.17*r*r));
 float inner=length(p*vec2(1.28,1.17));
 float shell=soft(1.02+near,.96-near,inner)*soft(.784,.693,y);
 float beam=1.-.44*pow(.5+.5*cos(34.*asin(clamp(p.x*1.28,-1.,1.))),6.);
 float crown=soft(.49+near,.41-near,x)*soft(.88+near,.76-near,y)*soft(.65,.71,y)+soft(.24,.21,x)*soft(.72,.85,y)*soft(.996,.95,y);
 float tassel=soft(.176,.136,abs(p.x-.07*sin(1.22*time+id)*y))*soft(1.685,.966,-p.y)*soft(.87,.967,-p.y);
 return (hue*(1.23*beam+1.73*exp(-r*r*2.434))*shell+amber*.186*crown+red*.238*tassel+halo)*intensity;
}
vec3 bank(vec3 ro,vec3 d){
 vec2 sky=d.xy*vec2(.89,1.22);
 float m=length(d-normalize(vec3(-.328,.206,-.93)));
 vec3 c=vec3(.009,.027,.081)*(.67+fbm(vec3(7.26*sky,.023*time)))+moon*(.641*exp(-23.*m)+.839*tor(.029,m));
 c+=stars(sky*64.,.057)*.37;
 // Multitude of lights in branches, staged in three planes behind the path.
 for(int i=0;i<4;i++){
  float nplane=float(i);
  float z=-32.+nplane*4.21;
  vec2 q=ro.xy+(z-ro.z)*d.xy/d.z;
  float a=q.x;
  float b=sin(a*.32+nplane)+.49*sin(a*.68+nplane*16.)+.213*cos(a*1.97);
  float roof=1.39+1.68*b+2.5*(3.-nplane);
  float limit=soft(roof+1.23,roof-.15,q.y);
  float grove=soft(.16,.56,n(vec3(q*.96,nplane*8.71)));
  c=mix(c,vec3(.005,.014,.023)*(.44+grove),limit*grove*.77);
  q.y+=.356*sin(2.94*q.x+2.37*nplane)+.426*grove;q.x+=.116*cos(2.81*q.y);vec2 cell=q*vec2(.721,.634)+vec2(.682,.932)*nplane;
  float id=dot(floor(cell),vec2(98.238,426.17))+.734*nplane;
  vec3 h=h3(id);
  vec2 e=fract(cell)-.21-.58*h.xy;
  e.x+=sin(.981*time+36.2*h.z)*.022;
  vec2 p=e*mix(14.,8.7,h.z);
  vec3 hue=mix(red,amber,soft(.53,.7,h.x));
  if(h.z>=.45)hue+=moon*(.17*h.z);
  float rad=length(p);
  c+=hue*limit*soft(.18,.69,h.z)*(.894*soft(.79,.42,rad)+.44*exp(-.7*rad*rad)+.086*exp(-.057*rad*rad));
 }
 // Opposite bank, alternating balusters and vertical palace lanterns
 float t=(-9.73-ro.z)/d.z;
 vec2 q=ro.xy+d.xy*t;
 float post=floor(q.x/4.9+.5);
 float x=wmod(q.x,4.9);
 float stair=soft(.448,.436,q.y);
 float copper=soft(.183,.163,abs(x));
 float baluster=soft(.099,.072,abs(wmod(q.x,.49)))*soft(.477,.581,q.y)*soft(1.382,1.281,q.y);
 float block=max(soft(.509,.495,q.y),max(copper*soft(1.679,1.632,q.y),baluster));
 float rail=soft(.091,.073,abs(q.y-1.327));
 float trim=soft(.072,.061,abs(q.y-.553));
 vec3 tint=mix(red,amber,soft(.2,.64,h1(post*10.79+4.57)));
 vec3 marble=(.22+.12*cos(14.*x)+.23*n(vec3(q*17.,2.)))*vec3(.176,.25,.301);
 marble*=.41+.592*soft(-.32,1.31,q.y);
 float v=length(vec2(x,q.y-2.13));
 marble+=tint*(.087+.68*exp(-2.4*v*v))*(.61+.391*n(vec3(27.*q,1.)));
 marble*=.896+.206*cos(81.*q.y);
 if(q.y<.375)marble*=.503+.32*soft(.1,.22,abs(wmod(q.x+floor(q.y*7.)*.35,.69)));
 c=mix(c,marble,sat(max(block,max(rail,trim))));
 vec2 lamps=vec2(x,q.y-2.148)/.47;
 c+=lantern(lamps,post,.024,.779+.043*sin(2.4*time+post));
 float size=abs(wmod(q.x-2.45,4.9));
 float halo=exp(-.69*length(vec2(size,q.y-1.93)));
 return c+.138*moon*halo;
}
float ripple(vec2 p){
 float z=time;
 float layer=.33*sin(p.x*4.+p.y*7.+z*1.74)+.343*sin(6.9*p.y-2.4*p.x+1.5*z);
 layer+=.61*n2(p*vec2(3.7,11.)+vec2(z*1.1,.5*z))+.107*n2(p*vec2(11.,41.)-vec2(.356*z,.92*z));
 return .0145*layer;
}
vec3 canal(vec3 ro,vec3 d){
 vec3 p=ro+d*min(116.,-ro.y/min(-.001,d.y));
 if(d.y>=0.||p.z< -9.73)return bank(ro,d);
 float e=.004;
 vec2 uv=p.xz;
 vec3 N=normalize(vec3(ripple(uv-vec2(e,0))-ripple(uv+vec2(e,0)),2.*e,ripple(uv-vec2(0,e))-ripple(uv+vec2(0,e))));
 N=normalize(mix(vec3(0,1,0),N,.39+.431*soft(13.,.91,length(p-ro))));
 vec3 spec=reflect(d,N);
 spec.y=abs(spec.y);
 spec.z=min(-.265,spec.z);
 vec3 mir=bank(p,normalize(spec));
 vec3 body=vec3(.003,.021,.027)*(.47+n2(p.xz));
 return body+mir*(.144+.657*pow(1.-sat(-d.y),2.42))+.4*soft(.47,.67,mir.g)*mir;
}
// Petal from a cut shell. Each sector has its own mirrored seam and tip.
vec3 lily(vec3 p){
 float r=length(p.xz);
 vec3 answer=vec3(length((p-vec3(0,.191,0.))*vec3(1.,.91,1.))-.143,.1,r);
 for(int j=0;j<3;j++){
  float k=float(j);
  float theta=tau/(10.-2.*k);
  float a=wmod(atan(p.x,p.z)+2.37*k,theta);
  float ra=cos(a)*r,w=sin(a)*r;
  float d=(ra-.054)/(.767-.222*k);
  float swing=sin(pi*pow(sat(d),.774));
  float wing=(.198-.039*k)*pow(max(.00001,swing),.646);
  float curv=.081+.16*k;
  float height=.058+.031*k+.072*d+curv*d*d+(.052+.018*k)*sq(w/(.19-.041*k));
  float m=abs(height-p.y)*(.68-.194*k)-.0063;
  float g=max(m,max(abs(w)-wing,max(-d,d-1.)*.324));
  if(g<answer.x)answer=vec3(g,k+1.,d);
 }
 return answer;
}
vec3 petalNormal(vec3 p){
 vec2 e=vec2(.00081,0.);
 return normalize(vec3(lily(p+e.xyy).x-lily(p-e.xyy).x,lily(p+e.yxy).x-lily(p-e.yxy).x,lily(p+e.yyx).x-lily(p-e.yyx).x));
}
vec3 bouquet(vec3 col,vec3 pos,float size,float seed){
 pos.y+=sin(time*2.+seed)*.013;
 // Roughened virtual image in the disturbed water at each float
 if(ray.y<-.012){
  vec2 water=(eye-eye.y*ray/ray.y).xz;
  vec2 v=(water-pos.xz)/size;
  float rippleLight=n2(vec2(2.48,49.8)*water+vec2(1.3,.83)*time);
  float rad=length((v-vec2(.0,.198))*vec2(1.2,1.01));
  float ring=exp(-sq((rad-.72-.086*cos(2.*time))*.82))*(.3+.25*sin(43.*rad-3.14*time));
  col=col*(1.-.65*exp(-2.6*rad*rad))+vec3(.432,.183,.081)*(.51+1.41*rippleLight)*exp(-1.57*rad*rad);
  col+=mix(moon,amber,rippleLight)*ring*soft(.57,.94,rippleLight)*.47;
 }
 vec3 p=(eye-pos)/size;
 vec3 d=ray;mat2 t=turn(.104*sin(seed*4.37+time*.841)+seed);
 p.xz=t*p.xz;d.xz=t*d.xz;
 float r=dot(p,d);
 float delta=.947-(dot(p,p)-r*r);
 if(delta<0.||-r-sqrt(delta)>dist/size)return col;
 float q=-r-sqrt(delta);
 float ending=min(dist/size,-r+sqrt(delta));
 float flicker=.932+.053*sin(time*6.122+seed)+.06*n2(vec2(seed,time*9.4));
 for(int l=0;l<147;l++){
  vec3 X=p+d*q;
  if(q>=ending||X.y<0.&&d.y<0.)break;
  vec3 a=lily(X);
  if(a.x< .00098){
   vec3 N=petalNormal(X);
   vec3 L=vec3(0.,.331,0.)-X;
   float shine=dot(N,-d);
   float thin=soft(.664,.994,a.z);
   float layer=abs(dot(N,normalize(L)));
   float b=h1(seed+4.);
   vec3 light=mix(vec3(1.36,.379,.146),vec3(1.2,.763,.354),b);
   float contour=length(X.xz)*138.+3.*n(X*13.)+.51*n(X*135.);
   float swirl=fbm(X*21.47);
   vec3 shell=.71+.24*cos(vec3(1.73,.12,4.46)+shine*5.67+swirl*6.3+contour*.053);
   float striae=.792+.132*sin(contour)+.183*swirl;
   float intensity=flicker*(.009+.214*layer)/(.069+.87*dot(L,L));
   vec3 refl=reflect(d,N);
   float gloss=ggx(N,-d,normalize(vec3(-.682,.41,-.527)),.256);
   vec3 c=light*intensity*(.23+.77*shell)*striae+shell*vec3(.192,.261,.346)*(.47+.64*sq(sat(N.y)));
   c+=.57*moon*gloss+.24*moon*fresnel(-d,N)+.617*amber*pow(sat(refl.y),47.);
   if(a.y<.5)c=light*flicker*2.54*(.77+.24*n(X*68.));
   c*=.22+.78*soft(.031,.147,X.y);
   c+=.22*light*exp(-2.94*length(L));
   col=c;dist=q*size;
   break;
  }
  q+=max(.00047,.781*a.x);
 }
 float g=length(cross(p-vec3(0.,.287,0.),d));
 return col+amber*.209*flicker*exp(-g*4.52);
}
// Pasted flowers on the bare twigs, carried slightly by the wind.
vec3 bough(vec3 background,vec2 q,float seed){
 mat2 M=turn(.43);
 q=M*q;
 vec3 c=background;
 float light=0.,mask=0.;
 for(int j=0;j<4;j++){
  float f=float(j);
  float side=j%2==0?-1.:1.;
  vec2 l=q;
  l.x-=f*.41-1.;
  if(j!=0)l=turn(side*(.44+f*.306))*l;
  l.y+=.056*sin(4.116*l.x+seed+f)+.07*l.x*l.x;
  float len=j==0?4.8:1.33+.72*h1(9.14*f+seed);
  float margin=soft(len+.03,len-.034,l.x)*(j==0?soft(-3.2,-2.9,l.x):soft(-.188,-.067,l.x));
  float outline=soft(.029/(1.+f)+.003,.017/(1.+f),abs(l.y))*margin;
  c=mix(c,vec3(.039,.014,.009)+.026*amber*soft(.0,.014,l.y),outline);
  for(int i=0;i<9;i++){
   float e=float(i),id=seed*12.3+f*8.37+e*8.47;
   vec3 salt=h3(id);
   float stepX=j==0?-.73+.347*e:(.05+e*.114)*len;
   vec2 offset=vec2(stepX,.086*(salt.y-.5));
   vec2 p=(l-offset)/(.044+.099*salt.x);
   if(length(p)>1.3)continue;
   float a=atan(p.y,p.x)*5.+id;
   float d=length(p);
   float edge=.873+.187*cos(a)-.054*cos(2.*a);
   float m=soft(edge+.026,edge-.018,d);
   float ridges=sin(43.*d-2.5*cos(a));
   vec3 vellum=mix(vec3(1.,.246,.284),vec3(1.,.741,.461),salt.z);
   vec3 lit=vellum*mix(.36,1.27,.31+.327*cos(a)+.23*d+.072*ridges)*(.67+.677*n2(q*225.));
   lit=mix(lit,amber*.52,soft(.184,.143,d));
   lit+=amber*soft(.049,.012,length(p-.211*vec2(cos(floor(a)*tau/7.+id),sin(floor(a)*tau/7.+id))));
   c=mix(c,lit,m);
  }
 }
 return c;
}
vec3 sceneLight(vec2 uv){
 float pace=soft(-.125,1.125,u);
 float n=pace*2.-1.;
 eye=scene==0?vec3(-2.9+5.84*pace,1.13+.23*sin(1.03*time),4.77-2.9*pace):
     scene==1?vec3(-2.34+3.68*pace,1.479+.21*pace,3.61):vec3(.4-1.63*pace,1.14+.725*pace,4.06-1.66*pace);
 vec3 at=scene==0?vec3(-3.73+9.264*pace,1.68-.52*pace,-10.):
       scene==1?vec3(1.28*n,2.44,-4.):vec3(.32-.57*pace,.23,0.);
 ray=aim(eye,at)*normalize(vec3(uv,scene==2?1.61:1.241));
 dist=63.;
 vec3 c=canal(eye,ray);
 if(scene==1){
  vec3 q=eye+ray*((.44-eye.z)/ray.z);
  vec2 dir=q.xy-vec2(.076,.819);
  dir.y+=.058*sin(.814*time+dir.x);
  vec2 cable=dir-vec2(1.,.61);
  c=mix(c,vec3(.011,.008,.007),soft(.011,.006,abs(cable.x))*soft(.36,.443,cable.y));
  c+=lantern(cable/.421,3.,.026,.566);
  c=bough(c,turn(.019*sin(2.071*time))*dir,1.7);
  c=bough(c,turn(-1.174)*(-dir-vec2(.226,-1.823)),3.116);
 }else{
  c=bouquet(c,vec3(.0,.0,.0),1.,3.72);
  c=bouquet(c,vec3(-1.517,.0,-1.371),.76,7.61);
  c=bouquet(c,vec3(1.69,.0,-2.05),.92,6.37);
  c=bouquet(c,vec3(.336,.0,-3.46),.49,2.19);
  if(scene==0){
   c=bouquet(c,vec3(-3.22,.0,-4.88),.63,2.13);
   c=bouquet(c,vec3(3.392,.0,-6.81),.76,5.19);
  }
 }
 return c+motes(eye,ray,vec3(0.,1.,.0),.59,.61,dist);
}

