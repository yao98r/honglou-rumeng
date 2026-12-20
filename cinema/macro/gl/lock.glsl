// A pair of inscriptions, each on its own face (Chapter VIII).
// Ru-yi shoulders, filigree and three drops are an original interpretation.
mat2 hinge,uptilt,spin;
vec3 center;
float drive;
const vec3 au=vec3(.992,.587,.173);
vec3 obj(vec3 v){
 v-=center;v.xy=spin*v.xy;v.yz=uptilt*v.yz;v.xz=hinge*v.xz;
 return v;
}
vec3 global(vec3 v){
 v.xz=transpose(hinge)*v.xz;v.yz=transpose(uptilt)*v.yz;v.xy=transpose(spin)*v.xy;
 return v;
}
float op(float a,float b,float k){
 float f=max(.0,k-abs(a-b))/k;
 return min(a,b)-k*.25*f*f;
}
float outline(vec2 p){
 p.x=abs(p.x);
 float b=length(p-vec2(0.,.037))-.537;
 float a=length(p-vec2(.65,.06))-.393;
 float c=length(p-vec2(.471,-.139))-.303;
 // Lobed shoulder and a descending central cusp.
 float ds=op(op(b,a,.118),c,.125);
 ds=op(ds,length(p-vec2(0.,-.378))-.189,.044);
 ds=op(ds,length(p-vec2(.388,.218))-.273,.062);
 return ds;
}
float chamfer(float a,float b,float r){
 vec2 p=vec2(a,b)+r;
 return min(0.,max(p.x,p.y))+length(max(p,vec2(0.)))-r;
}
float tube(vec2 p,float d){return length(p)-d;}
float ball(vec3 p,float w){return length(p)-w;}
float ring(vec3 p,float w,float r){return length(vec2(length(p.xy)-w,p.z))-r;}
float gem2(vec3 p,float a,float b){return length(vec3(p.xy,p.z*a/b))-a;}
vec2 combine(vec2 p,vec2 q){return p.x<q.x?p:q;}
vec2 piece(vec3 p){
 vec2 q=abs(p.xz);
 float d=outline(p.xy);
 // Near edge of the repoussé plate. 1 metal, 2 fillet, 3 nephrite, 4 nacre, 5 garnet, 6 silk.
 float z=q.y-.093+.026*sq(q.x)+.021*sq(p.y);
 vec2 hit=vec2(chamfer(d,z,.046),1.);
 hit=combine(hit,vec2(tube(vec2(d+.069,z+.003),.017),2.));
 hit=combine(hit,vec2(tube(vec2(d+.126,z-.001),.007),2.));
 hit=combine(hit,vec2(tube(vec2(length(p.xy)-.403,z-.002),.011),2.));
 // The two rosettes are mirrored on both faces, including their cabochon clasps.
 vec3 r=vec3(q.x-.689,p.y-.063,z);
 hit=combine(hit,vec2(tube(vec2(length(r.xy)-.111,r.z-.016),.023),2.));
 hit=combine(hit,vec2(ball(r-vec3(0,0,-.017),.114),3.));
 if(length(r.xy)<.347){
  float a=atan(r.y,r.x);
  vec2 xy=turn(-.785398*round(a*1.27324))*r.xy;
  hit=combine(hit,vec2(tube(vec2(length(xy-vec2(.176,0))-.056,z-.006),.014),2.));
  hit=combine(hit,vec2(length(vec3(xy-vec2(.176,0),z-.016))-.041,4.));
 }
 // Suspended bale and two independent loops at the upper edge.
 float l=ring(p-vec3(0.,.602,0.),.086,.032);
 l=min(l,ring(p.yzx-vec3(.742,0.,0.),.119,.027));
 hit=combine(hit,vec2(l,2.));
 vec3 hook=vec3(q.x,p.y,p.z);
 hit=combine(hit,vec2(tube(vec2(length(hook.yz-vec2(.508,0.))-.116,length(vec2(max(0.,q.x-.119),.0))),.009),2.));
 // Chased rod, threaded red silk, graduated beads.
 vec2 a=vec2(q.x-.339,p.y-.912);
 hit=combine(hit,vec2(length(vec2(length(vec2(a.y,p.z))-.043,max(0.,abs(a.x)-.336)))-.024,1.));
 vec2 t=vec2(q.x-.592,p.y-.932);
 float s=dot(t,vec2(.7526,.6585));
 float x=dot(t,vec2(-.6585,.7526));
 if(s>-.092){
  float h=.198*round(s/.198);
  vec3 bead=vec3(x,s-h,p.z-.010*cos(h*9.));
  hit=combine(hit,vec2(ball(bead,.082),mod(h/.198,3.)<.5?5.:4.));
  hit=combine(hit,vec2(length(vec2(x,p.z))-.023,6.));
  hit=combine(hit,vec2(ring(bead.xzy,.083,.008),2.));
 }
 return hit;
}
vec2 dropBody(vec3 p){
 float signum=sign(p.x);
 bool mid=abs(p.x)<.269;
 float k=mid?.0:signum;
 vec3 q=p-vec3(.548*k,mid?-.545:-.381,0.);
 // Small pendulum lags behind the rotating lock by a fraction of a second.
 float wave=(.052+.04*drive)*sin(time*3.121+k*.76-.38);
 q.xy=turn(wave)*q.xy;q.yz=turn(.068*cos(time*3.121-.38+k))*q.yz;
 vec2 hit=vec2(ring(q,.049,.015),2.);
 q.y*=mid?1.:1.21;
 hit=combine(hit,vec2(ring(q.yzx+vec3(.104,0.,0.),.078,.014),2.));
 hit=combine(hit,vec2(ball(q+vec3(0.,.183,0.),.035),1.));
 hit=combine(hit,vec2(ball(q+vec3(0.,.245,0.),.056),mid?5.:4.));
 hit=combine(hit,vec2(ball(q+vec3(0.,.314,0.),.032),2.));
 hit=combine(hit,vec2(ring(q.xzy+vec3(0.,0.,.346),.048,.019),2.));
 vec3 pear=q+vec3(0.,.444,0.);
 pear.xz*=.98+2.33*pear.y;
 hit=combine(hit,vec2(length(pear*vec3(1.,.62,1.))-.084,mid?4.:3.));
 return hit;
}
vec2 mapObj(vec3 p){
 vec2 res=piece(p);
 if(p.y<-.22)res=combine(res,dropBody(p));
 else res.x=min(res.x,max(.068,p.y+.22));
 return res;
}
float textAt(vec3 p){
 return imprint(p.z>.0?0:1,vec2(p.z>.0?p.x:-p.x,p.y)/.659,1.11);
}
float stroke(vec3 p){
 vec2 d=vec2(abs(p.x)-.689,p.y-.063);
 float curl=atan(d.y,d.x);
 float e=length(d)-.193-.053*cos(8.*curl);
 float shell=length(p.xy)-.392;
 float v=outline(p.xy);
 float braid=sin(atan(p.y,p.x)*60.+v*94.)*exp(-abs(v+.094)*67.);
 float engrave=.0059*textAt(p);
 engrave+=.0033*exp(-abs(shell-.038)*114.);
 engrave+=.0027*exp(-abs(e-.013)*183.);
 return engrave-.0017*braid-.00041*n(p*36.)-.00012*n(p*238.);
}
float distMicro(vec3 p){vec2 hit=mapObj(p);return hit.x+(hit.y<1.5?stroke(p):0.);}
vec3 grad(vec3 p){
 vec2 e=vec2(.00129,-.00129);
 return normalize(e.xyy*distMicro(p+e.xyy)+e.yyx*distMicro(p+e.yyx)+e.yxy*distMicro(p+e.yxy)+e.xxx*distMicro(p+e.xxx));
}

vec3 env(vec3 dir){
 vec3 R=normalize(dir);
 vec3 c=mix(vec3(.24,.041,.019),vec3(.069,.048,.043),ss(-.89,.38,R.y));
 float panel=(1.-ss(.063,.154,abs(R.x+.412)))*(1.-ss(.375,.672,abs(R.y-.311)))*ss(.17,.63,R.z);
 float rim=(1.-ss(.044,.101,abs(R.x-.477)))*ss(.04,.51,-R.z);
 float band=(1.-ss(.04,.17,abs(R.y-.632)))*ss(.03,.52,R.z);
 float box1=soft(.71,.211,length(R.xy-vec2(-.235,.183)))*ss(.19,.41,R.z);
 c+=vec3(1.22,1.14,.94)*(3.43*panel+4.18*rim+.93*band+.518*box1);
 c+=vec3(.44,.57,.63)*smoothstep(.106,.725,R.y);
 c+=vec3(.894,.26,.083)*exp(-abs(R.x-.429*R.z)*6.)*.54;
 c+=vec3(.61,.11,.023)*exp(-abs(R.y+.37)*13.);
 return c;
}
vec3 silkBg(vec3 r){
 vec2 q=r.xy+.021*vec2(cos(time*.215),sin(time*.31));
 float a=fbm(r*vec3(8.,4.,9.)+vec3(.024*time,0.,2.));
 float f=cos(21.*q.x+3.2*q.y+3.9*a);
 vec3 c=mix(vec3(.012,.002,.004),vec3(.548,.019,.013),(.096+.76*a)*sq(.5+.5*f));
 c+=vec3(.071,.014,.012)*smoothstep(.07,.89,a);
 c=mix(c,vec3(.012,.033,.042),.84*ss(.012,.24,q.x));
 for(int i=0;i<27;i++){
  vec3 h=h3(float(i)*21.423+.567);
  vec2 d=(h.xy-.5)*vec2(1.14,.752)+vec2(.013*sin(time*.39+4.*h.z),.010*cos(time*.27+5.*h.z));
  float m=length(q-d)/(.006+.057*h.z);
  vec3 bulb=mix(vec3(.76,.417,.095),vec3(.53,.74,.706),ss(.41,.8,h.x));
  c+=bulb*(.18*soft(1.24,.72,m)+.09*exp(-22.*sq(m-.92))+.241*exp(-sq(m)))*(.25+.67*h.z);
 }
 return c;
}
float ao(vec3 p,vec3 normal){
 float occ=0.,weight=.63;
 for(int i=1;i<=5;i++){
  float d=float(i*i)*.006+.003;
  occ+=weight*sat(1.-mapObj(p+normal*d).x/d);
  weight*=.68;
 }
 return max(.16,1.-occ*.721);
}
vec3 shade(vec3 p,float id,vec3 V){
 vec3 norm=grad(p),N=global(norm);
 float f=sat(dot(N,V)),rim=fresnel(V,N),occ=ao(p,norm);
 vec3 R=reflect(-V,N),a=env(R);
 vec3 l=normalize(vec3(-.54,.612,.49)),b=normalize(vec3(.623,.19,-.693));
 float shine=ggx(N,V,l,.163)*.651+ggx(N,V,b,.154)*1.21;
 float roughness=n(p*54.);
 float scratch=fbm(p*vec3(93.,19.,59.));
 vec3 c;
 if(id<2.5){
  vec3 gold=mix(vec3(1.052,.487,.105),vec3(.971,.64,.232),scratch);
  float edge=-outline(p.xy);
  float antique=(exp(-sq((edge-.073)*23.))+.79*exp(-abs(edge-.119)*63.));
  float glint=ggx(N,V,l,.334)*.37+.68*ggx(N,V,b,.23);
  c=gold*(.263+.707*a+.243*glint+.196*shine+.173*sat(N.y));
  if(id<1.5){
   float backHit=ss(-.88,-.51,abs(norm.z)-1.);
   c*=1.-.441*antique;
   c*=.72+.24*scratch+.123*roughness;
   // Cloud-wire counter-spirals and concentric rings nested in the shoulders.
   vec2 q=vec2(abs(p.x)-.454,abs(p.y-.043)-.304);
   float d=length(q);
   float ripple=abs(sin(atan(q.y,q.x)*1.5+d*56.))*(d+.003);
   float filigree=exp(-88.*ripple)*soft(.128,.051,d);
   c+=gold*filigree*.37;
   float groove=exp(-abs(length(p.xy)-.367)*144.);
   c*=1.-.69*groove;
   c=mix(c,vec3(.038,.013,.004)*(.653+scratch),ss(.122,.641,textAt(p))*backHit);
  }else{
   c+=gold*shine*.339;
  }
  c+=.38*rim*vec3(.71,.52,.329);
 }else if(id<3.5){
  vec3 jade=mix(vec3(.0021,.025,.022),vec3(.036,.223,.093),fbm(p*24.));
  c=jade*(.764+sat(dot(l,N))+.771*sq(1.-f))+.114*a*(.24+rim*3.91)+.509*shine;
 }else if(id<4.5){
  c=vec3(.891,.751,.563)*(.143+sat(dot(l,N))*.67+sq(1.-f)*.43);
  c+=vec3(.29,.37,.456)*sq(1.-f)+a*(.167+.341*rim)+.21*shine;
  c+=.046*cos(f*14.681+vec3(.6,2.17,4.81));
 }else{
  c=vec3(.321,.008,.003)*(.11+.86*sq(sat(dot(l,N)))+sq(1.-f)*2.6)+.079*a+vec3(.49,.245,.131)*shine;
 }
 return c*occ;
}
vec3 sceneLight(vec2 uv){
 float s=ss(.0,1.,u);
 float start=ss(.126,.413,u);
 drive=sin(start*pi);
 float stepAngle=scene==0?mix(1.181,-.186,ss(.0,.637,u))+.114*s:.143-pi*start-.29*s;
 float bend=.046*sin(time*3.121)+.051*sin(time*1.63);
 hinge=turn(stepAngle+.032*sin(time*1.56));
 uptilt=turn(.087+.062*sin(time*1.63+.35));
 spin=turn(bend+.067*drive);
 center=vec3(.067*sin(time*3.121)+.083*cos(time*1.63),.023*cos(time*3.121),.0);
 vec3 ro=vec3(.24-.34*s,.157-.21*u,scene==0?4.89-.81*s:3.39+1.29*s);
 vec3 at=center+vec3(scene==0?.21*(1.-s):-.102+.22*s,scene==0?.182-.227*s:-.081+.056*s,0.);
 vec3 rd=aim(ro,at)*normalize(vec3(uv,scene==0?1.618+.109*s:1.84-.226*s));
 vec3 c=silkBg(rd);
 vec3 o=obj(ro),v=obj(center+rd);
 float lim=10.;
 vec3 m=1./(v+vec3(1.e-8)),t=-o*m,h=abs(m)*vec3(3.42,3.46,.256);
 vec3 low=t-h,high=t+h;
 float first=max(low.x,max(low.y,low.z)),last=min(high.x,min(high.y,high.z));
 if(last>=first){
  for(int i=0;i<104;i++){
   vec3 p=o+v*first;
   vec2 dst=mapObj(p);
   if(dst.x<.00073){
    lim=first;
    c=shade(p,dst.y,-rd);
    break;
   }
   first+=max(.00061,dst.x*.787);
   if(first>last)break;
  }
 }
 c+=motes(ro,rd,center,.64,.343,lim);
 return c;
}

