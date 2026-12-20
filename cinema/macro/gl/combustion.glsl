// Firelight, lifted cinders, paulownia grill and the curling, burnt margin of a paper window.
vec2 twist2(vec2 p, float seed){
 vec3 q=vec3(p,seed);
 return vec2(fbm(q),fbm(q+19.863))-.5;
}
vec3 smoke(vec3 p){
 vec3 q=p*1.4; q.y-=.383*time;
 float a=fbm(q*.83);
 float b=fbm(q*1.721+a*2.4);
 return vec3(.168,.125,.117)*b+vec3(.054,.033,.031)*a;
}
float charred(vec2 p){
 vec3 q=vec3(p,8.31);
 float seed=rough(q*1.67);
 return (1.54*seed+rough(q*5.77)*.56+rough(q*17.8)*.11-1.07);
}
float shape(vec2 p,float k){
 return abs(fract(p.x/k-.5)-.5)*k;
}
vec3 lattice(vec2 p,int layer){
 // rail and mortise at three depths
 float unit=layer==0?.63:layer==1?.46:.915;
 float half0=.5*unit;
 vec2 local=abs((fract(p/unit)-.5)*unit);
 vec2 bright=abs((fract((p+half0)/unit)-.5)*unit);
 vec2 edge=half0-local;
 float member=min(edge.x,edge.y)-.026;
 if(layer==0){
  float lap=max(local.x,local.y)-unit*.227;
  float arm=max(min(local.x,local.y)-.012,-lap);
  member=min(member,min(abs(lap)-.016,arm));
 }else{
  member=min(member,abs(local.x-local.y)-.013);
 }
 float sill=abs(p.y+.876)-.087;
 float post=abs(p.x+.814)-.064;
 float crossrail=abs(p.x-.93)-.064;
 float bar=min(min(sill,post),crossrail);
 vec2 wood=vec2(min(bar,member),bar);
 return vec3(wood,step(edge.x,edge.y));
}
vec3 blazes(vec3 ro,vec3 rd,float plane,float wind,float strength,float direct){
 // Integrate the emissive layer from front to back. Randomized steps avoid visible depth bands.
 vec3 c=vec3(0.);
 float trans=1.;
 float k=randf(gl_FragCoord.xy+vec2(fid*3,27.));
 float ds=.934/42.;
 for(int j=0;j<42;j++){
  float r=plane+.018-(41.8-float(j)-k)*ds;
  vec3 p=ro+r*rd;
  vec3 q=vec3(p.x+.063*p.y+wind*.24,p.y-time*.736,p.z+.057*time);
  float buoy=fbm(q*vec3(3.02,1.5,1.92)+vec3(0.,-.2*time,0.));
  float flame=n(6.46*q*vec3(1.18,.71,1.12)+vec3(3.3*buoy,-time*1.37,buoy))*.31+.62*buoy+.07*n(q*24.+3.1*buoy);
  float depth=abs(p.z-.16-.237*sin(4.*p.x+time*.38)-.104*buoy);
  float mask=max(.0,1.2-abs(p.x*.39));
  float heat=flame-.45+.29*mask-.224*(p.y+1.16)-.77*depth;
  heat+=(strength-.604)*.389;
  float intensity=ss(-.054,.371,heat)*soft(1.05,.76,depth);
  if(intensity<.0009)continue;
  vec3 emission=vec3(1.963,.096,.002)+vec3(1.786,.661,.016)*ss(.37,.83,intensity)+vec3(.47,1.56,.731)*ss(.764,1.,intensity);
  float alpha=1.-exp(-intensity*ds*6.);
  c+=emission*alpha*trans*direct;
  trans*=1.-alpha;
  if(trans<.03)break;
 }
 return vec3(c);
}
vec3 lifting(vec3 ro,vec3 rd,float gloss){
 vec3 light=vec3(0.);
 for(int j=0;j<5;j++){
  float z=float(j)*.28+.182;
  float T=(ro.z-z)/-rd.z;
  vec2 p=(ro+rd*T).xy;
  vec2 v=vec2(.12+z*.12,.64+z*.47);
  vec2 cell=p*vec2(4.4,3.05)-time*v*2.-vec2(.0,z*.41);
  vec2 id=floor(cell);
  vec3 h=h3(93.87*id.x+103.418*id.y+9.237*z);
  vec2 uv=fract(cell)-.15-.67*h.xy-.133*vec2(sin(13.*h.z+time*4.),cos(time*2.+h.y*14.6));
  uv=turn(.215+.104*sin(time*5.+h.x*8.))*uv;
  float r=length(uv*vec2(4.55,1.55));
  float size=.016+.032*h.z;
  float a=soft(size*1.8,size*.23,r)+.086*exp(-7.*r);
  float phase=ss(.42,1.,h.z)*sq(sin(.83*time+h.x*71.));
  light+=vec3(2.13,.513,.052)*a*gloss*phase;
 }
 return light;
}
vec3 sceneLight(vec2 uv){
 bool ruins=scene==1;
 vec3 ro=ruins?vec3(-.633+.632*u,.2-.42*u,2.82+1.63*u):vec3(.443-.714*u,-.24+.425*u,3.54-.58*u);
 vec3 target=ruins?vec3(.41-.463*u,-.37,0.):vec3(.17-.289*u,-.334+.76*u,0.);
 vec3 rd=aim(ro,target)*normalize(vec3(uv,1.32));
 float plane=ro.z/(-rd.z);
 vec2 p=(ro+rd*plane).xy;
 float ember=ruins?.074*(1.-u):.17+.83*ss(.03,.924,u);
 float erosion=charred(p);
 float height=p.y+.124*sin(2.*p.x)+.46*p.x;
 float edge=height-erosion*.915+(ruins?-.74:1.25-2.61*u);
 float flick=.85+.18*n(vec3(time*3.18,3.,11.))+.07*n(vec3(time*11.34,1.,2.));
 vec3 c=smoke(vec3(p*1.225,6.23));
 vec3 cloud=smoke(vec3(p*2.,12.27));
 vec2 farPt=(ro+rd*plane*1.51).xy;
 vec3 deep=lattice(turn(-.43)*farPt*1.39+vec2(.44,.116),1);
 c*=mix(vec3(.315,.281,.25),vec3(.7,.972,1.14),float(ruins));
 c+=vec3(1.33,.242,.021)*sq(flick)*ember*(.33+cloud.x*3.)*soft(.654,-1.28,p.y);
 c*=.62+.38*ss(-.034,.072,deep.x);
 vec3 paper=vec3(.462,.314,.178)*(.291+.346*rough(vec3(52.*p,.47)))*mix(.56,1.,ss(.0,.14,edge))*(.68+.45*flick);
 paper+=ember*vec3(.63,.126,.012)*flick;
 if(ruins)paper*=vec3(.182,.247,.37);
 c=mix(c,paper,ss(.016,.15,edge));
 c+=vec3(1.067,.114,.002)*flick*exp(-31.*abs(edge))*(ruins?.032:1.);
 vec3 t=lattice(p,0);
 float gap=t.x;
 if(ruins){
  float split=ss(-.064,.058,.375*sin(3.*p.y)-erosion+p.x-.141);
  gap=max(gap,.16*(1.-split)-.076+height*.033);
 }
 vec2 g=t.z>.5||t.y<0.?p.xy:p.yx;
 float grain=rough(vec3(g*vec2(83.,6.17),4.11));
 float light=ss(.0,.014,-gap)*(.26+.58*grain);
 vec3 wood=mix(vec3(.021,.012,.009),vec3(.094,.028,.007),light);
 if(!ruins)wood+=vec3(.619,.117,.008)*flick*soft(.7,-1.48,height)*(.362+grain*1.17)*ember;
 else wood=wood*vec3(.55,1.13,1.71)*grain+vec3(.043,.052,.079)*cloud+vec3(.126,.023,.002)*soft(.23,-1.,p.y);
 wood+=vec3(1.77,.413,.074)*(1.-ss(.0,.004,abs(gap+.003)))*flick*ember;
 wood*=1.-.668*soft(.07,-.11,edge);
 c=mix(c,wood,soft(.003,-.001,gap));
 float soot=fbm(vec3(3.19*p.x+time*.075,2.3*p.y-time*.84,4.58+time*.16)+cloud*1.94);
 c=mix(c,vec3(.011,.012,.014),ss(.22,.78,soot)*ss(.1,.71,p.y)*ember*.876);
 vec3 fire=vec3(0.);
 if(!ruins)fire=blazes(ro,rd,plane,.117*sin(time*2.58),ember,1.07);
 float veil=1.-ss(.25,1.67,fire.r);
 c=c*(veil*.84+.16)+fire;
 c+=lifting(ro,rd,ruins?.53:1.06)*(.31+ember*.735);
 c+=vec3(.184,.038,.007)*ember*soft(.96,-1.06,p.y);
 return c+cloud*(ruins?.25:.03);
}
