// ch. 40: open gauze, paired warp yarn, staggered flower and butterfly repeat.
// Coordinates are curtain widths. World up is y. The cloth moves between the eye and the paper lattice.
const vec3 peach=vec3(.97,.299,.287),ivory=vec3(1.,.754,.392);
vec3 fabric(int a){
 if(a==0)return vec3(.321,.612,.751);
 if(a==1)return vec3(.734,.533,.147);
 if(a==2)return vec3(.079,.327,.227);
 return peach;
}
float seg(vec2 p,vec2 a,vec2 b){vec2 d=b-a;return length((p-a)-d*sat(dot(p-a,d)/dot(d,d)));}
vec2 bough(vec2 q,float blur){
 float stem=0.,leaves=0.;
 for(int j=0;j<11;j++){
  float k=float(j)-3.;
  vec3 f=h3(k*18.231+14.7);
  float scale=2.+1.8*f.z;
  float a=.26*(f.y-.46)+.032*sin(time*1.1+f.x*tau);
  vec2 p=turn(a)*(q+vec2(.51*k+.27*f.x-.8,f.y));
  float t=p.y*scale+.56*f.x;
  float w=.024+.028*f.y;
  float joint=abs(fract(t)-.5);
  w+=.009*soft(.052,.023,joint);
  stem=max(stem,soft(w+blur,w-blur,abs(p.x))*(.41+.57*f.z));
  if(abs(p.x)>.79)continue;
  vec2 d=vec2(0.,(floor(t)+.5-.56*f.x)/scale);
  float seed=k*39.+floor(t)*7.31;
  for(int i=0;i<2;i++){
   vec3 r=h3(seed+71.*float(i));
   vec2 tip=d+vec2((r.x>.48?1.:-1.)*(.023+.427*r.y),.18*(r.z-.28));
   tip+=vec2(.008,.021)*sin(3.*r.x+1.1*time+sin(.41*time)*k);
   float br=soft(blur+.004,-blur,seg(p,d,tip));
   leaves=max(leaves,.51*br);
   for(int m=0;m<4;m++){
    vec3 h=h3(111.83*float(m)+.7+seed+31.*float(i));
    float angle=(float(m)-1.2)*.527+.34*r.z-.16+.08*cos(2.*time+3.*h.z);
    vec2 v=p-mix(tip,d,.27*h.y);
    v.x*=tip.x>d.x?1.:-1.;
    v=turn(angle)*v;
    float l=.108+h.x*.236;
    float t=v.x/l;
    float profile=.024*max(0.,sin(pi*sat(t)))*(1.26-.64*t);
    float sd=max(max(-v.x,v.x-l),abs(v.y+.264*l*t*t)-profile);
    leaves=max(leaves,soft(blur,-blur,sd)*(.51+.43*r.y));
   }
  }
 }
 return vec2(stem,leaves);
}
float fret(vec2 p){
 // open lattice of square rings with an inset border
 vec2 q=abs(fract((p+.07)/.56)-.5)*.56;
 float rib=min(q.x,q.y)-.019;
 float ring=max(q.x,q.y);
 float squares=min(abs(ring-.207)-.0072,abs(ring-.092)-.0107);
 float links=max(min(q.x,q.y)-.008,max(.08-ring,ring-.21));
 return min(rib,min(squares,links));
}
vec3 court(vec2 q,out float diff){
 float d=fret(q);
 vec2 pair=bough(q*.892+vec2(-.341,.239),.018);
 float canopy=max(pair.x,pair.y);
 float light=clamp(.46+.47*n2(q*2.3)+.32*n2(q*11.978)-.18*n2(q*26.4),.15,1.);
 diff=light*(1.-.71*canopy)*ss(-.029,.029,d);
 vec3 wash=mix(vec3(.086,.202,.112),vec3(.698,.807,.555),light);
 float z=exp(-3.36*sq(q.x+.61)-1.27*sq(q.y-.32));
 wash+=z*vec3(.98,.941,.81);
 wash*=1.-pair.x*.81;
 wash=mix(wash,vec3(.031,.107,.052),pair.y*.902);
 vec3 wood=vec3(.119,.056,.027)*(.31+.39*n2(q*vec2(44,12))+.29*n2(q*vec2(15,128)));
 wood+=vec3(.21,.095,.04)*z;
 return mix(wood,wash,ss(-.014,.014,d))+.071*z;
}
float flower(vec2 p,float r){
 float phi=atan(p.x,p.y);
 float k=length(p)/r;
 float outline=.79+.12*cos(5.*phi)+.073*cos(10.*phi);
 return soft(outline+.047,outline-.055,k)*(.53+.42*ss(.3,.75,k)+.12*cos(25.*phi+2.84*k))+.29*soft(.23,.16,k);
}
float wing(vec2 p){
 vec2 l=turn(.81)*(p-vec2(.138,.134));
 vec2 r=turn(-.61)*(p-vec2(.108,-.063));
 l*=vec2(10.6,5.57);r*=vec2(10.8,8.8);
 float fringe=length(l)+.071*sin(l.y*15.+l.x*2.);
 float sd=min(fringe,length(r)+.05*sin(14.*r.y));
 float a=atan(p.x,p.y);
 float v=soft(1.08,.961,sd)*(.24+.54*ss(.44,.79,sd)+.54*pow(abs(sin(12.*a+2.21*length(p))),13.));
 v-=.43*soft(.052,.014,length(p-vec2(.192,.162)));
 v=max(v,soft(.017,.008,seg(p,vec2(0,-.127),vec2(0.,.112))));
 return max(v,.74*soft(.011,.003,seg(p,vec2(0.,.101),vec2(.058,.189))));
}
float sprig(vec2 p){
 p=turn(.32)*p;
 float a=p.x-.06*sin(7.*p.y);
 float d=abs(a)+.11*pow(p.y,2.);
 float c=.71*soft(.010,.004,d)*soft(.342,.256,abs(p.y));
 for(int i=0;i<4;i++){
  float s=i%2==0?-1.:1.;
  float h=-.25+.137*float(i);
  vec2 b=vec2(.06*sin(7.*h),h),tip=b+vec2(s*.157,.079);
  vec2 q=turn(-.66*s)*(p-(b+tip)*.5);
  float leaf=soft(1.24,.97,length(q*vec2(11.8,33.)));
  c=max(c,leaf*.63);
  c=max(c,soft(.008,.005,seg(p,b,tip))*.886);
 }
 c=max(c,flower(p-vec2(.05,.246),.112));
 c=max(c,flower(p-vec2(-.22,-.153),.057));
 return max(c,flower(p-vec2(.173,.024),.087));
}
float motif(vec2 p){
 vec2 a=p+vec2(.25*floor(p.y),0.);
 vec2 id=floor(a),q=fract(a)-.5;
 q=turn(.69*sin(dot(id,vec2(6.1,2.09))+.21))*q;
 return mod(id.x+id.y,2.)<1.?wing(vec2(abs(q.x),q.y)):sprig(q);
}
float curve(vec2 p,float k){
 float flow=.044*sin(time*1.1-4.6*p.y+1.3*k)+.026*sin(time*.82+2.93*p.y-2.34*k);
 return p.x+flow+.025*cos(time+1.93*p.x+1.21*p.y)+.019*sin(5.*p.y+4.7*k);
}
float displacement(vec2 p,float k){
 float x=curve(p,k);
 return .095*sin(9.*x+1.38*k)+.042*sin(19.93*x+.53*k+1.9*p.y)+.009*cos(38.88*x+1.72*k+5.3*p.y)+.051*sin(.981*time+1.43*p.y-3.51*p.x);
}vec3 sceneLight(vec2 uv){
 float travel=smoothstep(.0,1.,u);
 vec3 eye=vec3((scene==1?.71:-.56)*(travel-.58),.054+.17*travel,scene==1?3.9-1.89*travel:2.42+.63*travel);
 vec3 at=vec3(scene==1?mix(-.26,.69,travel):.17-.448*travel,.085-.26*travel,0.);
 vec3 ray=aim(eye,at)*normalize(vec3(uv,1.78));
 float b=(-.313-eye.z)/ray.z;
 float local;
 vec3 c=court(eye.xy+ray.xy*b,local);
 vec2 shadowPlane=eye.xy+ray.xy*(eye.z/-ray.z);
 float pool=sat(1.27-.59*length((shadowPlane-vec2(-.25+.26*u,.33))*vec2(.83,1.65)));
 float shafts=.31+.685*exp(-1.93*sq(.78*shadowPlane.y-shadowPlane.x-.614+.54*u));
 float spill=.068+.11*pool+.82*shafts;
 c*=.64+.34*pool;
 for(int i=0;i<4;i++){
  if(scene!=1&&i>0)break;
  float j=float(i);
  float base=scene==1?.037+.127*j:.136;
  float t=(base-eye.z)/ray.z;
  for(int u=0;u<4;u++){
   vec3 x=eye+t*ray;
   float g=x.z-(base+displacement(x.xy,j));
   t-=g/ray.z;
  }
  vec3 x=eye+t*ray;
  float xx=curve(x.xy,j);
  float taper=.044*cos(2.*x.y+.89*time+2.6*j)+.036*sin(1.5*time+1.81*x.y);
  float edge=scene==1?abs(xx-.588*(j-1.44)+taper)-.351:xx-.487-.52*(1.-travel)+.185*x.y+taper;
  float mask=soft(.0015,-.0015,edge);
  float basis=displacement(x.xy,j);
  vec2 slope=vec2(displacement(x.xy+vec2(.0025,0),j)-basis,displacement(x.xy+vec2(0,.0025),j)-basis)*400.;
  vec3 N=normalize(vec3(-slope,1.));
  float d=abs(dot(N,ray));
  vec2 s=vec2(xx*1.02-.028*cos(9.*xx+1.38*j),x.y+.02*sin(time*.76+xx*4.));
  float deco=motif(s*2.73+vec2(.61*j,1.5*j));
  float welt=soft(.004,.001,abs(edge+.019))+soft(.003,.001,abs(edge+.027))+.45*soft(.027,.025,abs(edge));
  vec2 rep=s*vec2(212.,244.);
  vec2 w=sin(tau*rep+.71*sin(rep.yx*tau*.5));
  float threads=.126*w.x+.123*w.y+.016*n2(267.*s);
  vec3 tint=fabric(scene==1?i:(scene==2?2:3));
  vec3 L=normalize(vec3(-.67,.61,.39));
  float scatter=.41+.382*sat(dot(N,L))+.277*local;
  float spec=.47*sq(1.-abs(dot(normalize(vec3(slope.xy,.31)),L)))+.19*sq(sat(dot(N,normalize(vec3(-.38,.26,.76)))));
  vec3 fabricLight=tint*((.109+.39*scatter+.817*spec)*(.42+.683*local));
  fabricLight+=.262*ivory*pow(sat(1.-d),1.8)+.32*ivory*spec;
  vec3 yarn=mix(tint*.72+ivory*.19,ivory*1.32,ss(.24,.75,deco+.685*welt));
  float original=scene==1?.69:.51;
  float opacity=original+.56*deco+.33*welt+.33*(1.-d)+threads*.67;
  vec3 filled=mix(fabricLight,yarn*(.16+1.42*spec+.29*local),sat(.83*deco+.52*welt));
  vec3 transmit=c*mix(vec3(.949),tint,.45);
  c=mix(c,mix(transmit,filled*vec3(1.14,.94,.925),sat(opacity))*mix(.91,1.13,d),mask);
 }
 c*=vec3(.81,.87,.91)*(.463+.51*pool)*(.398+.93*spill);
 c+=vec3(.172,.098,.067)*pow(shafts,5.)*pool*pool;
 c+=motes(eye,ray,at,.92,.44,b);
 return c;
}
