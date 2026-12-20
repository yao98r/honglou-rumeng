// The sky is stitched with stones at the foot of Qinggeng Peak.
vec3 Sun,Goal;
float Lumen;
vec3 ember=vec3(1.,.268,.041);
float realm(vec3 p){
 vec3 w=p*vec3(1.12,.71,1.);
 float rid=abs(rough(w)-.53);
 return rid;
}
vec3 foam(vec3 p){
 float f=fbm(p);
 return vec3(f,n(p*2.7),n(p*5.41));
}
vec3 sky(vec3 ro,vec3 rd){
 vec3 base=mix(vec3(.004,.012,.029),vec3(.068,.16,.224),exp(-3.2*max(.0,rd.y)));
 vec3 q=rd+ro*.0024;
 q.xz=turn(-.013*time)*q.xz;
 vec3 cp=q*3.24+vec3(-5.6,-.019*time+.73,5.3);
 float s=fbm(cp);
 vec3 wind=vec3(.0132*time,-.0203*time,4.);
 float d=rough(cp*2.72+wind+2.35*s);
 float glow=clamp(dot(rd,Sun),0.,1.);
 float nx=q.y-q.x*.112+sin(q.x*4.+.67)*.034-.334-.113*(s-.5)-.089*(d-.5);
 float height=abs(nx);
 vec2 st=rd.xy/max(.45,-rd.z)+ro.xy*.0001;
 vec3 sparkle=(.34*stars(st*146.,.079)+.71*stars(st*58.+4.39,.052)+vec3(.22,.34,.4)*stars(st*211.,.21));
 base=base*(.32+.46*s)+sparkle*(1.4-ss(.23,.66,d));
 vec3 haze=vec3(.16,.256,.273)*pow(sat(.41+2.*(d-.5)+.88*(s-.5)),2.7);
 base+=haze*(.18+.79*glow*glow);
 vec3 horizon=mix(vec3(.024,.135,.188),vec3(.77,.46,.236),pow(glow,11.));
 base+=horizon*(.65+.98*s)*exp(-abs(q.y-.016)*8.);
 float weight=(.115+.246*pow(glow,7.))*ss(-.01,.24,rd.y);
 float cloud=(.33+.81*s+1.71*d);
 float streaks=fbm(vec3(q.x*73.,q.y*1.87-.126*time,q.z*3.4));
 float rays=pow(max(.0,streaks*1.07-.06),3.3);
 float slit=.015*(1.-.96*ss(0.,1.,u))+.0018;
 if(scene!=0)slit=.006;
 vec3 lit=vec3(1.,.43,.174)*.28*exp(-4.*height);
 lit+=vec3(1.,.42,.183)*exp(-12.*height)*(.26+1.23*d);
 lit+=vec3(1.,.729,.441)*exp(-27.*height)*(.71+.86*s);
 lit+=vec3(1.,.87,.527)*7.*exp(-height/slit)*1.24;
 lit+=vec3(1.,.543,.198)*rays*(2.-ss(.04,.34,height))*(1.-ss(.0,.08,nx));
 if(scene<4)base+=lit*weight*Lumen*(.79+.83*cloud)*ss(.16,.47,s+d*.22);
 else base+=.08*lit*weight;
 base+=vec3(1.3,.37,.09)*pow(glow,64.)*(.18+Lumen*.7)*ss(.17,.45,s);
 return base;
}
// Crags silhouetted through the parallax mist.
vec3 distances(vec3 ro,vec3 rd,vec3 c){
 for(int i=0;i<4;i++){
  float sz=1.-float(i)*.194;
  float z=105.*sz;
  vec3 p=ro+rd*((-z-ro.z)/min(-.214,rd.z));
  float x=p.x/(24.+32.*sz)+float(i)*19.732;
  float hills=pow(1.-abs(2.*n2(vec2(x*2.63,2.84))-1.),1.78);
  float m=.25*n2(vec2(x*7.1,4.67))+.14*n2(vec2(x*15.4,8.86))+.027*n2(vec2(x*92.6,5.12));
  float top=-.123+(.112*hills+.46*m)*(.72+.65*ss(.036,.65,abs(rd.x)))+(.58-float(i))*.075;
  float dist=(p.y/z)-top;
  float mask=soft(.0082,-.0052,dist);
  float fissure=n2(vec2(x*78.+p.y*.061,p.y*.492));
  vec3 body=vec3(.004,.013,.018)+vec3(.025,.044,.051)*(.28+.63*m+.29*hills)*(.37+.59*fissure);
  vec3 fog=vec3(.157,.203,.184)*sq(sz)*(.24+.69*rough(p*.105+time*.003));
  body+=vec3(.156,.104,.064)*exp(-abs(dist)*80.)*(.27+1.74*m)*Lumen;
  c=mix(c,body+fog,mask);
  c+=.067*vec3(.63,.93,1.)*exp(-abs(p.y*.11-.286*i+1.21))*(.15+fbm(p*vec3(.067,.46,.16)+time*.02));
 }
 return c;
}
// A procession of uncut stones and bright sparks at different distances.
vec3 flight(vec3 ro,vec3 rd,vec3 c,float limit){
 int count=scene==0?181:88;
 for(int j=0;j<count;j++){
  float f=float(j)+7.1;
  vec3 a=h3(f*7.587),b=h3(f*15.3+4.357);
  float ph=fract(b.z+time*(.058+.028*a.x));
  float dist=mix(28.,7.,pow(float(j)/float(count),1.4));
  float arc=mix(-1.01,1.02,a.z)*(.82+.24*ph);
  vec3 center=vec3(dist*(arc*.7+.034*sin(2.*time*a.y+f)),(-.305+ph*.926-.057*arc)*dist,-dist);
  center.y+=.16*sin(f*.14+time)*a.y;
  center.x+=arc*(2.71-2.12*ph);
  float R=(.023+.285*pow(b.y,5.4))*(.62+dist*.039);
  vec3 to=center-ro;
  float t=dot(rd,to);
  if(t<.02||t>limit)continue;
  vec3 from=rd*t-to;
  float q=dot(from,from)/(R*R);
  if(q>81.)continue;
  float light=(.71+.42*cos(f+time*2.2))*(1.-ss(.78,.98,ph))*(.3+.74*a.y);
  vec3 flame=mix(vec3(1.,.242,.031),vec3(1.,.87,.447),b.y);
  c+=flame*light*.21*exp(-.21*q);
  float cut=R*R*.79-dot(from,from);
  if(cut<=.0)continue;
  vec3 p=(from-rd*sqrt(cut))/R;
  p.xz=turn(f+time*1.22*a.x)*p.xz;
  float mass=n(p*2.+1.7*f);
  float edge=ss(.22,.74,q);
  vec3 body=vec3(.027,.031,.033)+vec3(.19,.113,.061)*ss(.37,.79,p.y+.48*mass);
  c=mix(c,body*(.4+.7*mass)+flame*light*(edge*1.3+.71*ss(.51,.64,mass)),soft(.76,.48,q+.144*mass));
 }
 return c;
}
// One stone kept its native shape. Its light breathes a little more slowly than the sky.
mat2 spin;
float phase;
vec3 localPt(vec3 p){
 p-=Goal;p.xz=spin*p.xz;p.xy=turn(-.115)*p.xy;p.yz=turn(.127)*p.yz;
 return p;
}
float geode(vec3 p){
 vec3 q=localPt(p);
 q/=vec3(1.19,.858,.934);q.x+=.22*q.y;q.z+=.08*q.x;
 vec3 r=abs(q);
 float d=max(max(r.x*.86+r.y*.51,r.z*.76+r.x*.51),r.y*.87+r.z*.41);
 d=max(d,max(abs(dot(q,normalize(vec3(1,-2.,.3))))*.98,max(r.x*.97,r.z*1.08)));
 d=max(d,max(dot(q,normalize(vec3(.74,.32,-.52)))*1.11,.819*length(q)));
 vec3 a=q*vec3(2.42,3.28,2.28)+2.;
 float base=n(a)*.261+.092*n(ortho*a*2.32)+.041*n(a*3.71)+.011*n(a*11.4);
 return (d-.948+base)*.636;
}
float detail(vec3 p){
 vec3 q=localPt(p);
 q.y*=1.83;
 return geode(p)+.0058*fbm(51.*q)+.0013*n(192.*q);
}
vec3 normalS(vec3 p){
 vec2 s=vec2(.0017,-.0017);
 return normalize(s.xyy*detail(p+s.xyy)+s.yyx*detail(p+s.yyx)+s.yxy*detail(p+s.yxy)+s.xxx*detail(p+s.xxx));
}
float fissure(vec3 q){
 q.y+=.083*rough(q*3.);
 float v=rough(q*1.92+vec3(6.21,7.4,.37));
 float v2=fbm(vec3(q.x*12.8,q.y*12.,q.z*11.9)+.113*v);
 return abs(.494-v-.057*(v2-.53));
}
vec3 basalt(vec3 p,vec3 rd,float dist){
 vec3 N=normalS(p);
 vec3 q=localPt(p);
 float cr=fissure(q);
 float f=fbm(q*9.543);
 float mica=rough(q*66.67);
 float grains=n(q*187.);
 float fl=pow(soft(.18,.85,mica),2.75);
 float glow=((.124+.71*phase)*(.59+.404*fbm(q*7.1+time*.034)));
 float seam=.38*exp(-27.*cr)+.76*exp(-104.*cr)+1.24*exp(-510.*cr);
 seam*=ss(.21,.45,f)*(.29+1.42*mica);
 float l=sat(dot(N,Sun)),r=ggx(N,-rd,Sun,.42);
 float refl=fresnel(-rd,N);
 vec3 V=reflect(rd,N);
 vec3 col=mix(vec3(.012,.018,.022),vec3(.124,.116,.093),f);
 col*=.37+mica*.47+grains*.23+fl*.84;
 vec3 L=normalize(vec3(-.35,.55,.47));
 vec3 lit=col*(vec3(.12,.25,.34)+sat(dot(N,L))*vec3(.59,.99,1.23)+2.6*l*vec3(1.12,.63,.34));
 lit+=vec3(.34,.47,.46)*(.078+.29*mica)*ggx(N,-rd,L,.33);
 lit+=vec3(1.46,.96,.57)*(.43*r+.15*pow(l,5.));
 lit+=vec3(.24,.28,.21)*ss(.13,.71,V.y)*(.078+.41*refl)*fl;
 lit+=vec3(.74,.38,.17)*max(.0,N.y+.57)*pow(sat(1.+dot(rd,N)),2.6)*(.21+.76*Lumen);
 lit+=mix(ember,vec3(1.,.542,.184),ss(.71,2.,seam))*glow*seam;
 return lit;
}
vec3 sceneLight(vec2 uv){
 float blend=soft(.0,1.,u);
 bool establishing=scene==0;
 bool pilgrim=scene==3;
 bool lonely=scene==2;
 phase=establishing?.66:scene==1?1.-.78*blend:lonely?.16+.19*sin(time*1.41):.31+.64*blend;
 Lumen=establishing?1.21-.51*blend:scene==1?.63-.41*blend:lonely?.043:scene==3?.23:.062;
 Goal=vec3(.0,lonely?.06:.41,.0);
 Goal.y+=.052*sin(.62*time);
 Sun=normalize(vec3(-.37,.36,-.824));
 spin=turn(.41+.043*time+.107*float(scene));
 vec3 ro=establishing?vec3(1.3+u*.47,.18+.388*u,8.34-3.11*blend):
  scene==1?vec3(-1.88+1.17*u,.71-.54*u,4.4-.49*u):
  lonely?vec3(-1.471+u*1.604,.13+.42*u,2.98+.53*u):
  pilgrim?vec3(.64+u*2.15,-.11+u*.91,4.16+.63*u):
  vec3(-3.+2.*u,.72+.43*u,6.12-1.6*blend);
 vec3 at=Goal+vec3(establishing?-1.41+.61*blend:scene==1?-.414+.558*u:lonely?.14:pilgrim?.38-.68*u:.42,
  establishing?2.11-1.21*blend:scene==1?.59-.68*blend:lonely?.036:pilgrim?-.061:.217,0.);
 float focal=establishing?1.13:scene==1?1.27:lonely?1.486:1.73;
 vec3 rd=aim(ro,at)*normalize(vec3(uv,focal));
 vec3 c=sky(ro,rd);
 c=distances(ro,rd,c);
 float t=144.;
 vec3 oc=ro-Goal;
 float dt=dot(oc,rd);
 float root=dt*dt-dot(oc,oc)+1.65;
 if(root>0.){
  float a=-dt-sqrt(root);
  float b=-dt+sqrt(root);
  for(int j=0;j<64;j++){
   vec3 p=ro+rd*a;
   float g=geode(p);
   if(g<.00081){c=basalt(p,rd,a);t=a;break;}
   a+=max(.0007,g*.91);
   if(a>b)break;
  }
 }
 if(scene<2)c=flight(ro,rd,c,t);
 c+=motes(ro,rd,Goal,1.14,1.,t);
 float dist=length(cross(rd,Goal-ro));
 c+=vec3(1.,.27,.058)*.063*exp(-dist*.91)*phase;
 return c;
}

