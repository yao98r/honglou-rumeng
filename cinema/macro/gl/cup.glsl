// Little lidded bowl. Same painting and proportions on the cloister and at the side gate.
// The lid and the way it is tucked away are an interpretation of episodes 41 and 42.
const vec3 qing=vec3(.023,.092,.218),amber=vec3(.896,.402,.043),oxblood=vec3(.571,.027,.013),leaves=vec3(.057,.24,.087),milk=vec3(.802,.874,.885);
const float rim=1.137;
float arc(float y){
 float x=sat((y-.11)/1.03);
 return .383+.375*x+.24*sqrt(x+.004)-.112*sin(x*pi);
}
float capsule(vec2 p,vec2 a,vec2 b){
 vec2 d=b-a;
 return length(p-a-d*sat(dot(p-a,d)/dot(d,d)));
}
float lathe(vec2 p){
 float r=p.x,y=p.y;
 float base=max(abs(y-.172)-.052,r-.418);
 float foot=capsule(p,vec2(.36,.024),vec2(.366,.128))-.024;
 float z=clamp(y,.128,rim-.014);
 float side=length(vec2((r-arc(z)+.023)*.777,y-z))-.0189-.013*soft(.49,.18,y);
 return min(min(foot,base),side);
}
float lid(vec2 p){
 float r=p.x,y=p.y;
 float x=min(.949,r);
 float top=rim+.183-.233*x*x;
 float plate=length(vec2(r-x,y-top))-.025;
 float btn=capsule(p,vec2(.169,rim+.19),vec2(.192,rim+.288))-.023;
 float knob=capsule(p,vec2(.172,rim+.281),vec2(.201,rim+.291))-.021;
 float detail=length(p-vec2(.259,rim+.174))-.019;
 return min(min(plate,detail),min(btn,knob));
}
vec2 nearHit(vec3 p){
 vec2 q=vec2(length(p.xz),p.y);
 float r=lathe(q);
 float f=scene==0?lid(vec2(length(p.xz-vec2(-2.017,.361)),p.y+1.084)):lid(q);
 return r<f?vec2(r,1):vec2(f,2);
}
vec3 mappedNormal(vec3 p){
 vec2 e=vec2(.00061,0.);
 vec3 d=vec3(
  nearHit(p+e.xyy).x-nearHit(p-e.xyy).x,
  nearHit(p+e.yxy).x-nearHit(p-e.yxy).x,
  nearHit(p+e.yyx).x-nearHit(p-e.yyx).x
 );
 return normalize(d);
}
float taper(vec2 q,vec2 a,vec2 b,float x,float y){
 vec2 d=b-a;
 float t=sat(dot(q-a,d)/dot(d,d));
 return soft(mix(x,y,t)+.0016,mix(x,y,t)-.0016,length(q-a-d*t));
}
vec3 marigold(vec3 c,vec2 q,float r,vec3 stain){
 q/=r;
 float a=atan(q.x,q.y);
 float rho=length(q);
 float petals=.822+.163*cos(6.*a)+.055*sin(12.*a);
 float dx=rho-petals;
 c=mix(c,qing,soft(.05,.004,dx));
 vec3 p=mix(stain*.57,stain*1.67+.09,soft(.24,.78,rho));
 p=mix(p,qing,soft(.043,.001,abs(sin(a*3.+.37*rho)))*ss(.23,.42,rho));
 c=mix(c,p,soft(-.002,-.071,dx));
 c=mix(c,qing,soft(.26,.19,rho));
 c=mix(c,amber*.68,soft(.192,.16,rho));
 c=mix(c,vec3(.97,.696,.29),soft(.03,.0,abs(rho-.31))*ss(.92,.999,cos(a*13.)));
 return c;
}
vec3 fork(vec3 c,vec2 q,vec2 a,float angle,float scale){
 q=turn(angle)*(q-a)/scale;
 float t=sat(q.x/.21);
 float w=pow(max(.0,sin(pi*t)),.82);
 float off=q.y+.063*sq(t)-.022*t;
 float sd=abs(off)-.039*w;
 if(t<=0.||t>=1.)return c;
 c=mix(c,qing,soft(.003,.001,sd));
 c=mix(c,leaves*(.413+.74*t+.25*ss(.005,.012,off)),soft(.0,-.005,sd));
 return mix(c,qing,.869*soft(.003,.001,abs(off)));
}
vec3 winged(vec3 c,vec2 q){
 q=turn(-.449)*(q-vec2(.731,.584))/.872;
 q.x=abs(q.x);
 if(max(abs(q.x),abs(q.y))>.38)return c;
 vec2 p=turn(.89)*(q-vec2(.119,.116));
 vec2 o=turn(-.72)*(q-vec2(.115,-.064));
 p*=vec2(12.7,6.11);o*=vec2(12.3,10.6);
 float a=length(p)+.081*sin(p.y*14.+2.2*p.x),b=length(o)+.054*sin(14.*o.y);
 float sd=min(a,b);
 float beta=atan(q.x,q.y);
 c=mix(c,qing,soft(1.133,1.036,sd));
 vec3 paint=mix(vec3(.383,.038,.079),vec3(.156,.046,.173),soft(.23,.71,sd));
 paint=mix(paint,qing,.83*ss(.69,.742,sd)+.36*ss(.88,.979,cos(13.*beta-7.*length(q))));
 c=mix(c,paint,soft(1.,.931,sd));
 c=mix(c,amber*.62,soft(.067,.002,length(p-vec2(.32,.11))));
 c=mix(c,milk,.86*soft(.066,.012,abs(sd-.86))*ss(.51,.831,cos(21.*beta)));
 c=mix(c,qing,taper(q,vec2(0.,-.112),vec2(0.,.094),.008,.019));
 c=mix(c,qing,taper(q,vec2(.006,.099),vec2(.041,.171),.006,.003));
 return mix(c,qing,soft(.012,.008,length(q-vec2(.041,.17))));
}
vec3 garden(vec2 p){
 float x=p.x,y=p.y;
 float rimLines=min(min(abs(y-.082)-.004,abs(y-.152)-.004),min(abs(y-1.086)-.006,abs(y-1.05)-.002));
 vec3 c=mix(milk,qing,soft(.003,.0,rimLines));
 if(y>1.02||y<.229)return c;
 // Compressed rockery, two flowers and wings in each half of the cup.
 vec2 xy=vec2(p.x/pi*2.62,p.y);
 xy.x=mod(xy.x+1.432,2.62)-1.10;
 xy+=.005*(vec2(n2(xy*55.),n2(xy*47.+91.))-.5);
 vec2 v=turn(.43)*(xy-vec2(-.29,.454))*vec2(5.3,6.05);
 float e=length(v)+.317*n2(v*5.);
 c=mix(c,qing,soft(1.21,1.17,e));
 c=mix(c,mix(vec3(.119,.148,.183),vec3(.164,.303,.286),smoothstep(-.79,.269,v.y)),soft(1.15,1.097,e));
 c=mix(c,qing,soft(.013,.003,capsule(xy,vec2(-.436,.31),vec2(.377,.361))));
 for(int j=0;j<3;j++){
  float k=float(j);vec3 seed=h3(k+7.);
  vec2 a=vec2(.032+k*.074,.321+.016*k),b=vec2(.172-.256*k,.803-.092*k);
  vec2 mid=(a+b)*.5+vec2(.149-.107*k,-.062+.027*k);
  float br=max(taper(xy,a,mid,.012,.006),taper(xy,mid,b,.006,.004));
  c=mix(c,qing,br);
  c=fork(c,xy,mid,.72+.71*k,.821);
  c=fork(c,xy,mix(a,mid,.35),-.927+1.91*k,.769);
  c=marigold(c,xy-b,.143-.018*k,j==1?amber:oxblood);
 }
 c=fork(c,xy,vec2(-.453,.383),-2.247,1.);
 c=fork(c,xy,vec2(-.504,.422),-2.873,1.);
 c=marigold(c,xy-vec2(-.633,.646),.08,amber);
 c=winged(c,xy);
 return c;
}vec3 pavilion(vec3 dir,vec3 origin,float blur){
 float t=(origin.z+3.)/max(.011,-dir.z);
 vec3 q=origin+dir*min(15.,t);
 vec2 l=q.xy;
 float rail=abs(fract(.232+l.x*.411)-.5);
 float slim=abs(fract(.382+l.x*1.643)-.5);
 float across=abs(fract(l.y*2.0171)-.5);
 float window=ss(.053-blur*.33,.071+blur*.35,rail)*ss(.047-blur,.05+blur,slim)*ss(.033-blur,.07+blur,across)*ss(.887-blur,1.32+blur,l.y);
 window*=.681+.311*ss(.035,.67,n2(l*.812+time*.036));
 vec3 wood=vec3(.116,.038,.014)*(.44+.372*cos(q.x*5.163));
 vec3 green=mix(vec3(.056,.18,.146),vec3(.517,.641,.476),n2(l*1.7));
 float spot=exp(-.71*sq(l.x+1.71)-.23*sq(l.y-1.88));
 vec3 col=mix(wood,(green+vec3(.491,.269,.071)*spot)*(.32+spot),window);
 for(int i=0;i<16;i++){
  vec3 h=h3(float(i)*3.191+.19);
  vec2 at=h.xy*vec2(8.,3.)+vec2(-4.,.86);
  float radius=blur*(.34+.51*h.z)+.02;
  float d=length(l-at)/radius;
  col+=vec3(1.21,.568,.19)*(.124+.121*cos(57.*h.z))*soft(1.,.69,d);
 }
 return col+.071*spot;
}
vec3 gloss(vec3 N,vec3 V,vec3 p){
 vec3 R=reflect(-V,N);
 float top=.15*ss(.73,.94,R.y)+.022;
 float f=.024+.971*fresnel(V,N);
 vec3 w=normalize(vec3(-.881,.568,.266));
 float key=ggx(N,V,w,.154)*2.88;
 float fill=ggx(N,V,normalize(vec3(.81,.671,-.19)),.236);
 float stripe=sq(sat(dot(R,normalize(vec3(-.64,.24,.68)))));
 float strip=pow(stripe,14.)*(.442+ss(.712,.856,cos(R.x*172.)))*.36;
 float bl=pow(sat(dot(R,normalize(vec3(.471,.779,-.27)))),14.)*.44;
 vec3 alb=vec3(1.,.927,.796);
 float gleam=ss(.57,.819,R.z)*ss(-.683,-.364,R.y)*soft(.646,.316,R.y);
 vec3 softbox=vec3(1.,.921,.754)*gleam*(soft(.14,.102,abs(R.x+.49))+.71*soft(.098,.082,abs(R.x+.231)));
 float horizon=soft(.19,.024,abs(R.y-.21))*.1;
 return .279*softbox+horizon*.352+alb*f*(top+.61*key+.327*fill+1.86*strip+bl)+pavilion(R,p,.075)*(.19+.81*ss(-.231,.471,p.y))*f*.381;
}
vec3 painted(vec3 p,vec3 view,int id){
 vec3 N=mappedNormal(p);
 vec3 v=normalize(view);
 vec3 L=normalize(vec3(-.737,.64,.268));
 vec3 lpos=p;
 if(id==2&&scene==0)lpos+=vec3(2.017,1.084,-.361);
 float phi=atan(lpos.x,lpos.z),r=length(lpos.xz);
 vec3 dye=milk;
 if(id==1){
   if(dot(N.xz,p.xz)>0.)dye=garden(vec2(phi,p.y));
   else dye=mix(dye,qing,soft(.006,.002,abs(p.y-1.049)));
 } else {
   float path=min(abs(r-.802)-.006,abs(r-.762)-.004);
   path=min(path,abs(r-.319)-.009);
   path=min(path,abs(lpos.y-1.408)-.009);
   dye=mix(dye,qing,soft(.002,.0,path));
   if(r>.32&&r<.74){
    vec2 hp=vec2(fract((phi+pi)/tau*8.)-.5,(r-.535)*2.08);
    dye=marigold(dye,hp,.31,cos(phi*4.)<.0?amber:oxblood);
    dye=fork(dye,hp,vec2(.198,-.22),-.911,1.531);
    dye=fork(dye,hp,vec2(-.23,-.151),1.69,1.);
   }
 }
 float ao=id==2?1.:.614+.386*ss(.0,.562,p.y);
 float inside=soft(.04,-.36,dot(N.xz,lpos.xz));
 vec3 diffuse=mix(vec3(.107,.082,.036),vec3(.256,.358,.348),sat(N.y*.56+.52));
 diffuse+=vec3(1.,.896,.764)*sat(dot(N,L))*.853;
 diffuse+=vec3(.39,.199,.056)*sq(sat(dot(N,normalize(vec3(.711,.421,-.46)))));
 if(id==1)diffuse*=mix(1.,.46+.32*ss(.67,1.13,p.y),inside);
 vec3 glazed=dye*diffuse*ao;
 glazed+=gloss(N,v,p)*ao;
 return glazed*(.986+.029*n(p*94.));
}
vec3 floorLight(vec3 p,vec3 rd){
 vec2 x=turn(.331)*p.xz;
 float z=n2(vec2(x.x*2.,x.y*11.))+.243*n2(vec2(.8*x.x,x.y*6.));
 float grain=n2(vec2(13.*x.x,91.*x.y+3.6*z));
 float fine=sin(x.y*147.+18.*z+.37*grain);
 float bands=sin(x.y*65.+5.*z);
 vec3 c=vec3(.11,.031,.012)*(.652+.301*z+.282*grain+.08*fine+.13*bands);
 if(scene==2){
  float woven=sin(552.*x.x)*cos(558.*x.y);
  c=mix(vec3(.531,.162,.087),vec3(.616,.236,.131),grain)*(.67+.07*woven+.244*cos(6.1*x.y+2.017*z));
  float lozenge=length(abs(fract(turn(.7854)*x*1.17)-.5));
  c=mix(c,vec3(.676,.424,.19),.48*soft(.023,.009,abs(lozenge-.372)));
 }
 float radius=length(p.xz);
 float penumbra=length((p.xz-vec2(.736,-.348))*vec2(.596,.886));
 c*=.381+.619*ss(.438,1.15,penumbra);
 c*=ss(.316,.717,radius);
 if(scene==0)c*=ss(.717,1.027,length(p.xz-vec2(-2.017,.361)));
 float beam=.313+.64*ss(-.46,.741,sin(x.y*2.16+.93*x.x+1.66));
 c*=beam;
 c+=pavilion(reflect(rd,vec3(0,1,0)),p,.335)*(.023+.24*pow(sat(1.+rd.y),4.))*ss(.33,.82,radius);
 return c;
}
vec3 sceneLight(vec2 uv){
 float z=ss(0.,1.,u);
 vec3 eye=mix(vec3(-1.06,2.7,4.71),vec3(1.121,1.75,3.75),z);
 vec3 target=mix(vec3(-.641,.476,.162),vec3(-.12,.677,.311),z);
 if(scene==1){
  eye=mix(vec3(2.91,1.21,3.17),vec3(.141,2.37,4.62),z);
  target=mix(vec3(-.419,.801,.291),vec3(.236,.761,0.),z);
 }
 if(scene==2){
  eye=mix(vec3(-1.74,6.131,2.086),vec3(.13,2.69,3.57),z);
  target=mix(vec3(.11,.58,0.),vec3(-.214,.871,.076),z);
 }
 vec3 rd=aim(eye,target)*normalize(vec3(uv,scene==2?1.87:1.746));
 float T=rd.y<-.0001?-eye.y/rd.y:88.;
 vec3 c=pavilion(rd,eye,.249)*.433;
 if(T<16.)c=mix(floorLight(eye+T*rd,rd),c,ss(8.,15.,T));
 float dist=max(0.,length(eye-vec3(0,.781,0))-(scene==0?3.1:1.443));
 float end=min(T,length(eye)+2.);
 for(int i=0;i<96;i++){
  if(dist>end)break;
  vec3 p=eye+rd*dist;
  vec2 h=nearHit(p);
  if(h.x<.00081){
   c=painted(p,-rd,int(h.y));T=dist;break;
  }
  dist+=max(.00057,.83*h.x);
 }
 if(scene==0&&rd.y<-.001){
  float s=(.611-eye.y)/rd.y;
  vec3 p=eye+s*rd;
  float r=length(p.xz);
  if(s<T&&r<arc(.611)-.021){
   vec3 normal=normalize(vec3(.0014*sin(58.*p.x+time),1.,.0017*sin(91.*p.z+1.2*time)));
   vec3 w=reflect(rd,normal);
   c=vec3(.493,.196,.038)*(.287+.69*sat(dot(p.xz,vec2(.93,-.61))))+gloss(normal,-rd,p)*.313;
   c+=vec3(.518,.313,.096)*soft(.016,.001,abs(r-arc(.611)+.054));
   T=s;
  }
 }
 c+=vec3(.069,.051,.027)*exp(-1.746*sq(uv.x+.64)-1.9*sq(uv.y-.47));
 return c+motes(eye,rd,target,.713,.52,T);
}
