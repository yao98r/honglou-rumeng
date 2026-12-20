// The stone, now the size of a fan ornament. A restrained, invented cut, based on I & VIII.
// Light is refracted through a milky, amber-rose matrix. All strokes come from the original text.
uniform sampler2D engraving;
mat2 around,tilt,roll;
vec3 centre;
vec3 localOf(vec3 p){
 p-=centre;
 p.xy=roll*p.xy;p.yz=tilt*p.yz;p.xz=around*p.xz;
 return p;
}
vec3 outward(vec3 p){
 p.xz=transpose(around)*p.xz;
 p.yz=transpose(tilt)*p.yz;
 p.xy=transpose(roll)*p.xy;
 return p;
}
float jade(vec3 q){
 q.x*=1.0+.091*q.y;q.y+=.033*q.x;
 vec3 g=q/vec3(.768,.989,.413);
 float d=(length(g)-1.)*.439;
 float border=fbm(q*vec3(2.96,3.07,4.14));
 float roughen=.029*ss(.16,.465,abs(q.x)+abs(q.y)*.35);
 return d+(border-.52)*(.002+roughen)+.000084*n(q*49.);
}
float ink(vec3 q){
 if(scene>=3)return imprint(q.z>=0.?2:3,vec2(q.z>=0.?q.x:-q.x,q.y)*.795,1.05);
 vec2 t=(q.xy+vec2(.002,-.014))*vec2(1.082,-.904)+.5;
 if(scene==0 || q.z<.0 || max(abs(t.x-.5),abs(t.y-.5))>.5)return .0;
 return textureLod(engraving,t,.69).r;
}
float micro(vec3 q){
 float cut=ink(q)*.008;
 float f=n(q*54.)*.000031+n(q*153.)*.000014;
 return jade(q)+cut+f;
}
vec3 grad(vec3 p){
 vec2 e=vec2(.00129,-.00129);
 return normalize(e.xyy*micro(p+e.xyy)+e.yyx*micro(p+e.yyx)+e.yxy*micro(p+e.yxy)+e.xxx*micro(p+e.xxx));
}
vec3 velvet(vec3 rd){
 float w=fbm(rd*vec3(11.,4.,4.)+vec3(time*.018,7.,.71));
 vec3 c=mix(vec3(.0047,.008,.010),vec3(.034,.066,.067),ss(.15,.9,w));
 float glow=pow(sat(dot(rd,normalize(vec3(-.48,.216,-1.)))),8.8);
 c+=vec3(.153,.061,.024)*glow*(.35+.73*w);
 float satiny=ss(.45,.92,fbm(rd*vec3(18.,7.,5.)+.3*w+time*.023));
 c+=satiny*vec3(.118,.033,.022);
 return c;
}
vec3 outside(vec3 rd){
 vec3 c=velvet(rd);
 for(int k=0;k<33;k++){
  vec3 h=h3(float(k)*19.76+7.);
  vec2 p=(h.xy-.5)*vec2(1.05,.716);
  p.x+=.053*sin(.28*time+7.*h.y);p.y+=.031*sin(.243*time+9.*h.x);
  float m=length(rd.xy-p)/(.0042+.054*h.z);
  vec3 tint=mix(vec3(.13,.45,.57),vec3(1.,.561,.184),h1(float(k)+.83));
  float streak=exp(-m*m*.63);
  c+=.51*tint*pow(h.z,3.1)*(.34*soft(1.31,.73,m)+.13*exp(-sq(m-.85)*52.)+.68*streak);
 }
 return c;
}
vec3 inner(vec3 q){
 vec3 pale=vec3(.987,.403,.239);
 vec3 dark=vec3(.143,.0091,.0062);
 vec3 green=vec3(.156,.546,.479);
 float x=rough((q+1.56)*vec3(2.61,3.27,3.2));
 float y=fbm(q*vec3(3.7,9.33,4.11)+1.26*x);
 float zone=.403+.24*q.y-.23*q.x+.77*(x-.48)+.48*(y-.473);
 vec3 color=mix(dark,pale,ss(.19,.91,zone));
 color=mix(color,vec3(.728,.78,.66),ss(.68,.9,zone));
 color=mix(color,green,.8*(1.-ss(.19,.48,y-.19*q.x)));
 float vein=abs(.6-x-.11*fbm(q*34.+x));
 color+=vec3(.41,.235,.163)*exp(-134.*vein)*(.183+.62*y);
 return color;
}
vec3 traceGem(vec3 p,vec3 ray,float distance){
 vec3 nor=grad(p);
 vec3 N=outward(nor);
 vec3 V=-ray;
 float facing=sat(dot(V,N));
 float rim=fresnel(V,N);
 vec3 lens=normalize(refract(ray,N,1./1.57)); 
 vec3 R=reflect(ray,N);
 vec3 d=localOf(centre+lens);
 vec3 focus=normalize(vec3(-.79,.463,-.64));
 vec3 sun=normalize(vec3(.71,.74,.57));
 vec3 front=normalize(vec3(-.49,.27,.67));
 float thin=pow(1.-facing,1.61);
 float key=sat(dot(N,focus)),sky=sat(N.y*.5+.5);
 float tr=sat(dot(focus,-lens));
 float surf=fbm(p*vec3(5.13,4.81,6.31));
 vec3 light=inner(p)*.29;
 // A short, heterogeneous subsurface ray.
 float density=0.;float path=0.;
 vec3 a=p;
 for(int i=0;i<13;i++){
  a+=d*.066;
  float sd=jade(a);
  if(sd>.009)break;
  float f=fbm(a*vec3(9.27,6.93,8.31));
  float weight=.059*(.32+1.34*f);
  light+=inner(a)*weight*exp(-density*1.89);
  density+=weight;
  path+=.066;
 }
 vec3 shell=inner(p+(.01+.04*surf)*d);
 float sunward=.22+sat(dot(N,sun))*.47;
 vec3 color=light*(.269+.32*surf+.41*sunward)+shell*(.057+.071*max(0.,dot(N,front)));
 color+=vec3(1.21,.381,.121)*thin*tr*(.071+.963*surf);
 color+=vec3(.329,.181,.069)*ss(.55,.79,surf)*tr;
 // Internal caustic and reflected rectangular key light.
 color+=light*vec3(.67,.49,.19)*exp(-30.*sq(surf-.696))*exp(-.45*density);
 vec2 grid=R.xy-vec2(-.62,.315);
 float panel=(1.-ss(.116,.232,abs(grid.x)))*(1.-ss(.326,.46,abs(grid.y)))*ss(.11,.51,R.z);
 float strip=(1.-ss(.017,.052,abs(R.x+.097)))*ss(.45,.74,R.y)*ss(.0,.33,R.z);
 color+=vec3(.922,.862,.71)*(.43+.91*rim)*(panel+strip*.42);
 color+=.42*velvet(R)+vec3(.58,.341,.13)*(.37+rim)*key;
 color+=vec3(1.,.78,.51)*(.27*ggx(N,V,focus,.143)+.054*ggx(N,V,sun,.209));
 color+=vec3(.539,.684,.767)*(.052*ggx(N,V,front,.157));
 float echo=dot(R,normalize(vec3(-.73,-.13,-.55)));
 vec3 s1=normalize(vec3(.09,-.72,.612));
 float t=clamp(dot(N,s1),0.,1.);
 float geo=length((p.xy+vec2(.01,.016))/vec2(.764,.995));
 float glow=abs(geo-.88-.023*(surf-.5));
 color+=vec3(.96,.272,.042)*exp(-glow*27.)*(.064+.62*max(.0,t-.42)+.14*surf);
 color+=vec3(.92,.63,.293)*exp(-abs(geo-.952)*28.)*(.096+.46*pow(max(.0,-N.y),2.44));
 color+=vec3(.31,.73,.628)*pow(ss(.495,1.,p.x/.735),2.4)*ss(-1.,.143,p.y);
 color+=vec3(.85,.52,.202)*(.433*t*t+.149*ss(.22,.7,t))*ss(.29,.83,geo);
 color+=vec3(.6,.37,.082)*exp(-118.*abs(geo-.724))*.25;
 color+=vec3(.76,.54,.274)*pow(max(echo,.0),19.3);
 float marks=ink(p);
 vec3 carved=mix(vec3(.078,.021,.009),vec3(.034,.008,.004),surf);
 carved+=vec3(.084,.021,.005)*pow(sat(dot(N,front)),2.);
 color=mix(color,carved,smoothstep(.13,.67,marks)*.961);
 color+=vec3(.7,.38,.111)*smoothstep(.02,.2,marks)*(1.-ss(.27,.762,marks))*sat(dot(N,front));
 // internal glow along the rounded edge
 color+=vec3(.048,.017,.007)*pow(sat(1.-facing),1.44)+vec3(.081,.152,.141)*smoothstep(.61,.95,rim);
 return color;
}
vec3 sceneLight(vec2 uv){
 bool front=scene>=2;
 float k=ss(0.,1.,u);
 float angle=front?mix(.367,-.114,k):scene==1?mix(1.69,.446,k):mix(-.616,.244,k);
 if(scene==3)angle=.263-.469*u+pi*soft(.09,.273,u)-pi*soft(.397,.638,u);
 if(scene==4)angle=.24-.481*u;
 around=turn(angle);tilt=turn(.117-.082*u+.057*sin(time*.83));roll=turn(.066*cos(.67*time)+.016);
 centre=vec3(.024*sin(time*.65),.031*cos(time*.91),.067*sin(time*.59));
 vec3 ro=vec3(.072*(k-.5),.157-.186*u,4.03-.38*k);
 vec3 at=centre+vec3(front?-.272+.27*k:scene==1?.27-.524*k:-.43+.42*k,.033,0.);
 vec3 rd=aim(ro,at)*normalize(vec3(uv,front?1.353+.176*k:1.247+.217*k));
 vec3 c=outside(rd);
 float nearest=90.;
 vec3 oc=ro-centre;
 float dt=dot(oc,rd);
 float root=dt*dt-dot(oc,oc)+1.27;
 if(root>0.){
  float a=-dt-sqrt(root);
  float b=-dt+sqrt(root);
  for(int i=0;i<73;i++){
   vec3 p=localOf(ro+rd*a);
   float g=jade(p);
   if(g<.00073){nearest=a;c=traceGem(p,rd,a);break;}
   a+=max(.00063,g*.90);
   if(a>b)break;
  }
 }
 c+=motes(ro,rd,centre,1.25,.59,nearest);
 return c;
}

