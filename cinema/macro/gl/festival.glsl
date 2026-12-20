// Painted, pleated silk, lacquered supports and horsehair tassels of a Suzhou lantern.
vec3 amber=vec3(1.,.365,.065),brass=vec3(.71,.425,.115),lacquer=vec3(.087,.014,.009);
float flicker(float i){return .932+.08*n(vec3(i,.56,time*3.2))+.069*n(vec3(time*11.,i,.71));}
float daybreak(){return scene==1?ss(.06,1.,u):0.;}
float moon(vec2 p,float r){
 float d=length(p);
 return (.568+1.23*rough(vec3(p*51.,7.))-.53*n(vec3(p*53.,.73))-.39*soft(.19,.49,fbm(vec3(p*17.,1.2))))*soft(r+.002,r-.001,d)+.117*exp(-5.*abs(r-d))+.083*exp(-18.*abs(r-d));
}
float frond(vec2 p,float blur,float seed){
 float a=0.;
 for(int i=0;i<6;i++){
  float k=float(i);vec2 v=p-vec2(.175*k-.5,.045*sq(k-3.2));
  float side=mod(k,2.)*2.-1.;
  v.x*=side;v.y+=.07*side;
  v=turn(-.57+.36*cos(.793*time+k+seed)+.3*side)*v;
  v.y+=.68*v.x*v.x;
  a=max(a,soft(.041+blur,.037-blur,abs(v.y)+.75*v.x*v.x));
 }
 return a;
}
vec3 distant(vec2 p,vec3 rd){
 float day=daybreak();
 vec2 d=rd.xy;
 vec2 arc=scene==2?vec2(-.076,.06):vec2(.138,.131);
 float cloud=fbm(vec3(4.32*d.x-time*.053,11.6*d.y,.63+time*.037));
 float moonlight=moon(d-arc,scene==2?.091:.046)*(.31+.66*ss(.13,.64,cloud));
 float clear=ss(.23,.84,cloud+.24*d.y);
 vec3 col=mix(vec3(.006,.016,.041),vec3(.041,.102,.15),clear)*(1.46-1.21*d.y);
 if(scene!=2)col+=day*vec3(.5,.327,.203)*(.66+clear)*exp(-11.*abs(d.y+.126));
 col+=vec3(1.37,1.217,1.02)*moonlight*(scene==2?.89:1.);
 col+=stars((d+vec2(.07,.05))*51.,.066)*ss(.1,.61,cloud)*.41;
 // Roofline with upswept ridges.
 for(int j=0;j<3;j++){
  float m=float(j);
  float x=abs(fract((d.x+m*.27)*1.96)-.5)*2.;
  float g=-.154-.052*m+.061*pow(x,4.1)-.035*cos(8.*d.x+6.*m)+.007*pow(x,29.);
  float k=soft(g+.008,g-.011,d.y);
  vec3 dark=vec3(.007,.012,.018)*vec3(1.33,1.32,1.3)*(1.+day*2.5);
  dark+=vec3(.021,.039,.053)*exp(-275.*abs(g-d.y));
  col=mix(col,dark,k);
 }
 if(scene==2){
  float leaves=frond((p-vec2(-.84,.433))*.875,.006,1.);
  leaves=max(leaves,frond(turn(-.84)*(p-vec2(.72,.445))*.974,.008,3.));
  leaves=max(leaves,frond(turn(-.25)*(p-vec2(.93,.32))*.958,.011,7.));
  col=mix(col,vec3(.003,.007,.009),leaves*.96);
 }
 return col;
}
vec3 city(vec2 p,vec3 rd){
 vec3 a=distant(p,rd);
 float day=daybreak();
 vec2 v=rd.xy;
 for(int i=0;i<6;i++){
  float m=float(i);float deep=(m+1.)/6.;
  float size=mix(.043,.126,deep);
  float x=(v.x+.004*sin(.24*time+m)+m*.152)/size;
  float xx=(floor(x)+.5)*size-m*.152;
  vec2 f=vec2(fract(x)-.5,(v.y+.18+.044*m+(.077+.375*abs(xx))*cos(1.7*m)-.42*xx*xx)/size);
  float seed=h1(floor(x)+170.*m+8.);
  float lamp=length(f*vec2(1.,1.16))/(.21+.08*seed);
  vec3 bulb=mix(vec3(.93,.045,.012),vec3(.79,.51,.16),seed*seed);
  float q=flicker(seed*67.+2.)*(.5+.24*sin(seed*4.2+time*1.2));
  vec3 glow=(.275*exp(-lamp*1.45)+.67*soft(1.2,.85,lamp)+.27*exp(-abs(lamp-.91)*13.))*bulb;
  if(seed>.08)a+=(1.-.949*day)*q*glow*(scene==2?.08:.76);
 }
 return a;
}
vec2 lamp(vec3 p){
 float y=abs(p.y);
 float r=length(p.xz);float phi=atan(p.x,p.z);
 float whorl=cos(32.*phi)*.5+.5;
 float dome=length(vec2(r,p.y*1.14))-.876+.008*pow(whorl,6.)+.0017*sin(205.*p.y);
 float body=max(dome,y-.685);
 vec2 res=vec2(body,1.);
 float endCap=max(y-.782,r-(.372+.038*ss(.732,.771,y)+.019*cos(80.*y)));
 if(endCap<body)res=vec2(endCap,2.);
 float band=length(vec2(r-.434,y-.66))-.032;
 if(band<res.x)res=vec2(band,2.);
 float rope=r-.012;
 if(p.y>.78&&rope<res.x)res=vec2(rope,3.);
 if(p.y<-.77){
  float k=-p.y-.778;
  float bell=length(vec2(r,k-.113))-.089;
  float q=length(p.xz+vec2(.14*k*k*sin(time*1.75-1.34*k),.083*k*sin(.98*time-k)));
  float tassel=max(k-1.11,q-(.022+.041*k+.012*sin(5.*phi+2.*k)));
  if(bell<res.x)res=vec2(bell,2.);
  if(tassel<res.x)res=vec2(tassel,4.);
 }
 return res;
}
vec3 norm(vec3 p){
 float e=.0017;vec2 h=vec2(e,0.);
 return normalize(vec3(lamp(p+h.xyy).x-lamp(p-h.xyy).x,lamp(p+h.yxy).x-lamp(p-h.yxy).x,lamp(p+h.yyx).x-lamp(p-h.yyx).x));
}
float foil(vec2 p){
 // Eight gilded petals, two accent rings, buds at the foot of the motif.
 float k=atan(p.y,p.x);float r=length(p);
 vec2 a=vec2(cos(mod(k+.392699,.785398)-.392699),sin(mod(k+.392699,.785398)-.392699))*r;
 a.x-=.113;a.x*=.62;
 float rim=abs(length(a)-.038);
 float band=abs(abs(p.y)-.472);
 float loop=abs(r-.208);
 float dotting=length(vec2(r-.232,.092*cos(8.*k)));
 float f=min(min(max(rim-.006,r-.187),abs(r-.036)-.008),min(loop-.005,dotting-.009));
 return max(soft(.0025,0.,f),max(soft(.019,.015,band),soft(.061,.056,band)*soft(.047,.052,band)));
}vec3 sceneLight(vec2 uv){
 float dawn=daybreak();
 float aimX=scene==1?-.31+.84*u:.32-.65*u;
 vec3 ro=vec3(.24*sin(u*2.),scene==1?-.029:-.41+.23*u,scene==1?3.74+1.52*u:4.25-.84*u);
 vec3 target=vec3(aimX,scene==1?-.3-.41*u:-.175,0.);
 vec3 rd=aim(ro,target)*normalize(vec3(uv,1.29));
 if(scene==2){
  rd=normalize(vec3(uv+vec2(.155-.288*u,.053-.141*u),1.29+.41*u));
  return city(uv,rd)+motes(ro,rd,target,.07,1.,30.);
 }
 vec3 sky=city(uv,rd);
 vec3 cam=ro;vec3 v=rd;
 float wave=.056*sin(time*1.56+.39)+.021*sin(time*2.05);
 cam.y-=1.8;cam.xy=turn(wave)*cam.xy;cam.y+=1.8;
 v.xy=turn(wave)*v.xy;
 float yaw=.2*sin(time*.91)+.064*time;
 cam.xz=turn(yaw)*cam.xz;v.xz=turn(yaw)*v.xz;
 float t=max(.12,-dot(cam,v)-1.68);
 float id=0.;
 for(int i=0;i<83;i++){
  vec3 p=cam+v*t;
  vec2 pack=lamp(p);
  if(pack.x<.0015){id=pack.y;break;}
  t+=max(.001,.75*pack.x);
  if(t>8.31)break;
 }
 vec3 p=cam+v*t;
 float litPower=(scene==1?1.-ss(.15,.69,u):1.)*flicker(81.);
 vec3 col=sky;
 float glow=length(cam-v*dot(cam,v));
 if(id>.1){
  vec3 N=norm(p);
  float phi=atan(p.x,p.z);
  float facing=sat(dot(-v,N));
  vec3 L=normalize(vec3(-.53,.78,.22));
  float s=ggx(N,-v,L,.39);
  float light=.37*sat(dot(N,L))+.037+.33*dawn;
  float reflectance=.23+.74*rough(63.*p);
  vec3 metal=brass*(.074+light*.28+s*1.33+fresnel(-v,N)*.119+litPower*.42)*reflectance;
  if(id<1.5){
   float strip=pow(sat(cos(phi*32.)*.5+.5),6.);
   vec2 surface=vec2(phi,p.y);
   float fiber=n2(surface*vec2(365.,91.))*.54+.46*n2(surface*vec2(113.,298.));
   float ply=.698+.063*sin(205.*p.y)+.228*fiber+.225*n2(surface*109.)-.232*strip;
   float thick=.85+.39*ss(.22,.86,facing);
   float lampIntensity=litPower*ply*thick*(.15+1.73*exp(-8.*sq(p.y+.058)))*soft(.681,.565,abs(p.y));
   vec3 base=vec3(.305,.022,.015)*light*ply;
   col=base+lampIntensity*mix(vec3(1.37,.048,.003),vec3(1.56,.53,.045),.58*sat((lampIntensity-.36)*.67));
   col+=vec3(.142,.086,.052)*s+.076*fresnel(-v,N)*amber;
   vec2 local=vec2((fract(phi/(tau/8.)+.5)-.5)*.61,p.y);
   float paint=foil(local);
   col=mix(col,metal*(.94+litPower*.61)+.074*lampIntensity*sunset,paint*.966);
   col*=1.-.093*strip;
  }else if(id<2.5){
   float fine=ss(.029,.04,abs(abs(p.y)-.728));
   col=mix(lacquer*(.73+light+s)+.034*litPower*sunset,metal,fine);
  }else if(id<3.5){
   col=vec3(.128,.044,.01)*(.73+.37*sin(144.*p.y-phi*3.));
  }else{
   col=vec3(.68,.037,.009)*(.38+.28*litPower+.3*light)*(.76+.29*sin(phi*24.+p.y*3.4))+.22*metal*ss(-1.06,-1.01,p.y);
  }
 }
 col+=litPower*vec3(.34,.074,.016)*exp(-2.08*glow);
 col+=litPower*vec3(.297,.038,.003)*exp(-8.*abs(glow-.857))*soft(.74,.49,(cam-v*dot(cam,v)).y);
 return col+motes(ro,rd,vec3(0.),.245,.95,t);
}
