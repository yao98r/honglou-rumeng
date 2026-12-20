// A plant on the west bank of the Spirit River. Entirely invented for the prologue.
// All coordinates are in the macro lens volume, with the main stem a little over a unit tall.
vec3 sunV,eye,ray,skyHue,sunHue;
float night,run,focusT,blur;
const float farT=80.;
float nearest;
vec3 RGB;
float breeze;
float wind(float k,float w){return sin(.94*time+1.6*k)*.76+.24*sin(2.314*time+w+3.51);}
vec3 lightBeam(vec3 rd){
 float a=dot(rd,sunV);
 float d=ss(.21,1.,a);
 vec2 df=rd.xy-sunV.xy;
 float low=pow(sat(1.-length(df)*.85),8.04);
 return sunHue*(.68*pow(d,6.)+1.47*low+3.8*pow(sat(a),499.));
}
vec3 grove(vec3 rd){
 float bend=.052*wind(3.7,2.12);
 vec2 loc=rd.xy+eye.xy*.024;
 vec3 p=vec3(loc,rd.z)+1.27;
 float b=fbm(vec3(p.x*7.8,p.y*9.9,p.z*3.13)+vec3(.0073*time,0.,0.));
 float f=fbm(p*vec3(21.,4.2,14.)+b*.67);
 vec3 shade=vec3(.003,.013,.011);
 vec3 mint=mix(vec3(.067,.157,.104),vec3(.021,.061,.084),night);
 vec3 c=mix(shade,mint,ss(.29,.81,b));
 c*=.52+1.62*f;
 vec3 haze=mix(vec3(.17,.263,.233),vec3(.028,.087,.112),night)*(.2+.6*ss(.35,.65,f));
 c+=haze*exp(-6.1*abs(rd.y-.064))*(.25+.61*b);
 c+=lightBeam(rd)*(.28+.57*f)*mix(vec3(1.),vec3(.24,.45,.62),night);
 // Distant light through willow and bamboo, outside the plane of focus.
 for(int j=0;j<66;j++){
  vec3 h=h3(float(j)*8.367+1.83);
  vec2 t=mix(vec2(-.67,-.36),vec2(.67,.465),h.xy);
  t+=vec2(bend*.21*sin(11.*h.y+time*.29)+.014*eye.x,.008*cos(time*.23+21.*h.z)+.004*eye.y);
  float den=.005+.069*h.z*h.z;
  float r=dot(loc-t,loc-t)/(den*den);
  if(r>6.)continue;
  vec3 light=mix(skyHue,sunHue,.42+.58*h1(3.64*float(j)));
  float sparkle=.52+.36*sin(87.*h.x+time*(.57+.69*h.z));
  c+=light*max(0.,sparkle)*(.46*soft(1.41,.42,r)+.13*exp(-1.5*r))*(.42+.71*b)*(.74-.37*night);
 }
 return c;
}
float riverWave(vec2 p,float tick){
 vec2 w=p*vec2(1.28,3.1);
 float T=tick*.864;
 float rip=.14*sin(5.46*w.y+T+1.57*sin(w.x*1.83-.61*T));
 rip+=.085*sin(7.38*w.x+8.3*w.y+1.53*T+.34*sin(w.y*5.1+T));
 rip+=.074*(n2(p*vec2(19.1,28.7)-T*.74)-.52);
 vec2 loc=p-vec2(.0,1.25);
 float r=length(loc);
 float dst=r-.592*max(.0,tick);
 rip+=.258*exp(-8.71*dst*dst)*sin(28.5*dst)*ss(0.,.31,tick);
 return rip;
}
vec3 river(vec3 ro,vec3 rd,vec3 mist){
 float t=(-.244-ro.y)/min(-.001,rd.y);
 if(t<=0.||t>56.||rd.y>-.01)return mist;
 vec3 p=ro+rd*t;
 float zf=ss(3.,29.,t);
 float tim=(scene==5?time-2.87:time);
 float f=riverWave(p.xz,tim);
 float a=f-riverWave(p.xz+vec2(.017,.0),tim);
 float b=f-riverWave(p.xz+vec2(.0,.017),tim);
 vec3 norm=normalize(vec3(a*1.71,1.,b*2.47));
 vec3 R=reflect(rd,norm);
 float m=pow(sat(dot(R,sunV)),34.);
 float shine=pow(sat(dot(R,sunV)),253.);
 float d=ss(.035,.29,-rd.y);
 float base=fbm(R*vec3(4.14,2.57,5.85));
 float glitter=pow(ss(.13,.45,sin(f+R.y*14.)*.5+.5),2.);
 float tint=fbm(p*vec3(.58,2.09,1.1));
 vec3 green=mix(vec3(.014,.07,.06),vec3(.004,.012,.022),night);
 vec3 water=mix(green,skyHue*(.064+.251*base),sat(.167+base+f*1.67));
 water+=sunHue*(.215*m+1.34*shine+.095*m*glitter);
 water+=.28*sunHue*pow(sat(dot(R,sunV)),6.)*tint*tint;
 water*=.64+1.2*f;
 return mix(water,mist,.123+.82*zf);
}
// A glistening stone ledge in the shaded foreground.
float bankDist(vec3 p){
 // Mossy granite banks. Water intersects the lower parts of each stone.
 vec3 q=p+vec3(.112,.359,.081);
 q.xz=turn(-.196)*q.xz;
 float a=(length(q/vec3(1.098,.398,.905))-1.)*.398;
 float b=(length((p+vec3(1.379,.29,.328))/vec3(.993,.437,.774))-1.)*.437;
 float c=(length((p-vec3(.813,-.316,.66))/vec3(.416,.237,.37))-1.)*.237;
 float e=(length((p-vec3(.561,-.307,-.914))/vec3(.751,.36,.962))-1.)*.36;
 float f=(length((p-vec3(-.63,-.281,.657))/vec3(.549,.227,.383))-1.)*.227;
 float d=min(min(a,b),min(c,min(e,f)));
 return d+.104*(fbm(p*vec3(2.367,2.62,2.571)+3.)-.44)+.041*(n(p*14.)-.49)+.013*(n(p*37.)-.48);
}
float earth(vec3 p){return bankDist(p)+.008*n(p*74.)+.002*n(p*173.);}
vec3 bankNorm(vec3 p){
 vec2 h=vec2(.002,-.002);
 return normalize(h.xyy*earth(p+h.xyy)+h.yyx*earth(p+h.yyx)+h.yxy*earth(p+h.yxy)+h.xxx*earth(p+h.xxx));
}
vec3 ledge(vec3 ro,vec3 rd,vec3 back){
 if(rd.y>-.025)return back;
 float t=max(.01,(.31-ro.y)/rd.y),endT=min(9.,(-.244-ro.y)/rd.y);
 if(t>=endT)return back;
 vec3 p;
 bool hit=false;
 for(int j=0;j<64;j++){
  p=ro+t*rd;
  float d=bankDist(p);
  if(d<.00069){hit=true;break;}
  t+=max(.00052,d*.83);
  if(t>endT)break;
 }
 if(!hit)return back;
 nearest=t;
 vec3 N=bankNorm(p);
 float slope=sat(dot(N,sunV));
 float wet=soft(-.131,-.233,p.y);
 float veg=ss(.341,.88,N.y);
 float moss=ss(.39,.748,.81*fbm(p*7.624)+.33*veg+.163*p.y);
 float point=rough(p*43.1);
 vec3 lichen=mix(vec3(.034,.068,.011),vec3(.157,.213,.051),ss(.32,.71,point));
 vec3 rock=mix(vec3(.023,.034,.035),vec3(.086,.091,.083),point);
 vec3 albedo=mix(rock,lichen,moss);
 float ao=ss(-.291,-.023,p.y);
 vec3 c=albedo*(.18+.3*ao+slope*.9);
 c+=sunHue*min(1.54,ggx(N,-rd,sunV,wet>.5?.199:.377))*(.083+.36*wet-.04*moss);
 c+=fresnel(-rd,N)*vec3(.057,.126,.119)*(.42+.72*wet);
 c*=mix(vec3(1.),vec3(.35,.56,.73),night);
 c*=1.-.56*exp(-7.81*dot(p.xz,p.xz));
 return mix(c,back,soft(-.221,-.245,p.y));
}
float capHit(vec3 ro,vec3 rd,vec3 a,vec3 b,float r){
 vec3 pa=ro-a,ba=b-a;
 float h=dot(ba,ba),b1=dot(ba,rd),b0=dot(ba,pa);
 float x=h-b1*b1;
 float y=h*dot(rd,pa)-b0*b1;
 float z=h*dot(pa,pa)-b0*b0-r*r*h;
 float disc=y*y-x*z;
 if(disc<0.)return farT;
 float t=(-y-sqrt(disc))/max(.000001,x);
 float k=b0+t*b1;
 if(k>0. && k<h)return t;
 vec3 v=(k<=0.)?pa:ro-b;
 float w=dot(rd,v);
 float q=w*w-dot(v,v)+r*r;
 return q>0.?-w-sqrt(q):farT;
}
void stem(vec3 a,vec3 b,float radius,vec3 c){
 float t=capHit(eye,ray,a,b,radius);
 if(t>0. && t<nearest){
  vec3 p=eye+ray*t;
  vec3 v=b-a;
  float k=sat(dot(p-a,v)/dot(v,v));
  vec3 N=normalize(p-(a+k*v));
  float fres=pow(1.-sat(-dot(ray,N)),2.);
  float shine=ggx(N,-ray,sunV,.31);
  RGB=c*(.48+sat(dot(sunV,N))*.51+fres*1.31)+.21*sunHue*shine;
  nearest=t;
 }
}
vec3 axis(float f){
 return vec3(.125*sin(6.24*f)-.11*f*f+.036*wind(.83*f,1.)*f*f,1.281*f,.071*sin(5.1*f+.64)-.054-.029*f);
}
vec3 vectorLeaf(float k,float angle,float span,float rise,float curved,vec3 start){
 vec3 side=vec3(cos(angle),.0,sin(angle));
 vec3 crossAxis=vec3(-side.z,0.,side.x);
 return start+span*k*side+vec3(0.,k*rise+sin(pi*k)*curved,0.)+(.041*k*sin(k*3.7+.84+angle)+.022*k*breeze)*crossAxis;
}
void leaf(vec3 start,float azimuth,float span,float height,float curve,float halfW,int j){
 vec3 side=vec3(cos(azimuth),0.,sin(azimuth));
 vec3 spanV=vec3(-side.z,.0,side.x);
 vec3 a=start;
 float bias=.26*sin(azimuth*3.43)+.31*side.x;
 for(int l=1;l<=13;l++){
  float u1=float(l)/13.;
  vec3 b=vectorLeaf(u1,azimuth,span,height,curve,start);
  float twist=bias+.29*sin(u1*5.83+azimuth+time*.353);
  vec3 across=spanV*cos(twist)+vec3(.0,sin(twist),.0);
  vec3 diff=b-a;
  vec3 plane=normalize(cross(across,diff));
  float t=dot(a-eye,plane)/dot(ray,plane);
  if(t>.0 && t<nearest){
   vec3 p=eye+t*ray;
   float k=dot(p-a,side)/max(.0001,dot(diff,side));
   if(k>=-.032&&k<1.033){
    vec3 d=p-a-diff*k;
    float y=sat(u1+(k-1.)/13.);
    float width=halfW*pow(max(.0001,sin(pi*y)),.83)*(.78+.3*y)+.0006;
    float x=dot(d,across)/width;
    if(abs(x)<=1.){
     if(dot(plane,ray)>.0)plane=-plane;
     vec3 N=normalize(plane+.25*x*across+.046*sin(x*18.+y*12.)*across);
     float ribs=pow(sat(.5+.5*cos(74.*(y-.089*abs(x))+.91*x)),4.);
     float shade=abs(dot(N,sunV));
     float sun=pow(max(0.,dot(sunV,normalize(N*.13-ray))),6.);
     float fine=n(vec3(x*28.7,y*64.1,float(j)));
     float mid=.8*exp(-abs(x*30.))+.39*ss(.87,1.,abs(x));
     vec3 c=mix(vec3(.006,.053,.025),vec3(.061,.174,.039),y);
     c*=.62+.41*fine+.23*ribs;
     c+=vec3(.053,.079,.017)*mid;
     c*=1.+.84*shade;
     c+=vec3(.064,.109,.021)*sun*shade*(.334+.911*y);
     c+=sunHue*ggx(N,-ray,sunV,.35)*.087;
     c+=vec3(.071,.128,.14)*pow(1.-sat(dot(N,-ray)),3.41);
     c+=sunHue*ss(.956,1.,abs(x))*shade*.23;
     c*=mix(vec3(1.),vec3(.37,.557,.861),night);
     RGB=c;nearest=t;
    }
   }
  }
  a=b;
 }
}
vec3 velvetDome(vec3 r){
 float x=fbm(r*vec3(2.17,1.21,2.43)+time*.015);
 return mix(.093*skyHue,.72*sunHue,ss(.45,.84,x))*ss(-.6,.132,r.y)+.13*vec3(.12,.26,.384)*(r.y+1.);
}
void pearl(vec3 centre,float r,float ratio,int style){
 vec3 shape=vec3(1.,1./ratio,1.);
 vec3 co=(eye-centre)*shape;
 vec3 dir=ray*shape;
 float work=dot(dir,dir),axisZ=dot(co,dir);
 float disc=axisZ*axisZ-work*(dot(co,co)-r*r);
 if(disc<=0.)return;
 float t=(-axisZ-sqrt(disc))/work;
 if(t<=0.||t>nearest)return;
 vec3 point=eye+ray*t;
 vec3 N=normalize((point-centre)*shape*shape);
 vec3 V=-ray;
 vec3 R=reflect(ray,N);
 float fres=fresnel(V,N);
 float face=sat(dot(N,V));
 float shine=sat(dot(N,sunV));
 float transmission=pow(max(.0,dot(normalize(-sunV-.121*V),refract(ray,N,1./1.44))),4.);
 float shade=sat(.247+.367*N.y+.24*shine+.3*face);
 vec3 Lights[3]=vec3[3](normalize(vec3(-.417,.479,.17)),normalize(vec3(-.92,.23,-.187)),normalize(vec3(.64,.37,-.32)));
 vec3 twinkle=vec3(0.);
 for(int k=0;k<3;k++){
  float lightness=pow(sat(dot(R,Lights[k])),k==1?53.:97.);
  twinkle+=mix(vec3(1.,.83,.581),vec3(.61,.834,1.),.5*float(k))*(k==0?3.84:.62)*lightness;
 }
 float depth=sqrt(disc)/r;
 vec3 c;
 if(style==1){
  float x=fbm(N*1.767+7.);
  vec3 softRed=mix(vec3(.781,.056,.013),vec3(.354,.0014,.008),ss(.2,.64,x));
  c=softRed*(.14+.71*shade+.4*transmission+1.46*pow(ss(.55,1.,-N.y),1.74));
  c+=vec3(.64,.037,.006)*pow(1.-face,2.46);
  c+=vec3(.42,.087,.02)*(1.-ss(.057,.26,depth));
  c+=vec3(.746,.044,.004)*pow(sat(dot(N,normalize(vec3(.48,-.61,.267)))),4.);
  c*=mix(vec3(1.),vec3(.559,.66,.772),night);
 }else{
  vec3 L=refract(ray,N,1./1.333);
  vec3 refl=velvetDome(R);
  vec3 reflected=velvetDome(L);
  c=mix(reflected*vec3(.63,.84,.73),refl,.14+.78*fres);
  c+=vec3(.482,.816,.926)*pow(sat(1.-face),2.17);
  c+=vec3(.688,.559,.231)*pow(sat(dot(N,normalize(vec3(.31,-.44,.13)))),8.);
  c+=vec3(.92,.97,.69)*pow(sat(dot(R,normalize(vec3(-.149,-.773,.51)))),4.5);
  c+=.17*RGB;
 }
 c+=twinkle*(1.04-.27*night)+.19*sunHue*pow(max(.0,dot(R,sunV)),7.);
 c+=.042*ggx(N,V,Lights[0],.189);
 c+=.097*sunHue*fres;
 RGB=c;nearest=t;
}
void tuft(){
 vec3 straw=vec3(.112,.178,.037)*mix(vec3(1.),vec3(.347,.62,.839),night);
 for(int i=0;i<22;i++){
  float a=float(i)/22.;
  stem(axis(a),axis(a+1./22.),.012-.005*a,straw);
 }
 stem(vec3(.0,-.11,.0),axis(.009),.018,straw);
 for(int j=0;j<12;j++){
  float k=float(j);vec3 rnd=h3(k*5.471+.243);
  leaf(vec3(.0,.043,.0),k*2.395,.17+.34*rnd.x,.037+.09*rnd.y,.081+rnd.z*.148,.029+.032*rnd.z,j);
 }
 for(int j=0;j<10;j++){
  float v=float(j);
  vec3 h=h3(float(j)*24.82+.516);
  float t=.068+.0792*v;
  float angle=pi*mod(v,2.)+.92*sin(v*2.614+.87)+.046*breeze;
  float l=(.57+.34*h.x)*(1.-.43*t);
  float lift=.17+.32*t+.42*(h.y-.55);
  float ar=.18+.128*h.z+.024*wind(v,1.12);
  float W=(.074+.039*h.z)*(1.-.23*t);
  vec3 a=axis(t);
  leaf(a,angle,l,lift,ar,W,j);
  if(j==3||j==6||j==1||j==8){
   vec3 bead=vectorLeaf(.78,angle,l,lift,ar,a)+vec3(.0,.021,.0);
   pearl(bead,.021+h.z*.014,.857,0);
  }
 }
 vec3 stemEnd=axis(1.);
 vec3 focus=stemEnd+vec3(.066,0.,0.);
 // Berries grow laterally from a branched, inclined stem.
 for(int i=0;i<7;i++){
  vec3 h=h3(71.4+float(i)*8.07);
  float a=2.448*float(i)+.18+.082*breeze;
  vec3 base=axis(.66+.055*float(i));
  vec3 radial=vec3(cos(a),0.,sin(a));
  vec3 pin=base+radial*(.226-.022*float(i))+vec3(-.032,.148+h.z*.078,.0);
  vec3 fruit=pin+radial*.045+vec3(0.,.014+.027*breeze*h.x,.0);
  float size=.046+.016*h.y;
  stem(base,pin,.0064,straw*1.61);
  stem(pin,fruit,.0048,straw*1.66);
  pearl(fruit+vec3(.005,.028,.0),size,1.094,1);
  if(i==4)focus=fruit;
 }
 float fall=ss(.32,.69,u);
 vec3 tip=stemEnd+vec3(.016,.125,.006);
 stem(stemEnd,tip+vec3(0.,.033,0.),.0058,straw);
 // A bead of sweet dew gathers overhead, drops, contacts the leaf and breaks into droplets.
 vec3 meeting=tip+vec3(.0,.059,.0);
 if(scene==3){
  float v=ss(.41,.63,u);
  float s=sat((u-.61)/.31);
  float lift=.418*(1.-v*v)+.087*(1.-ss(.02,.54,u));
  float r=mix(.026,.064,ss(0.,.37,u))*mix(1.,.52,ss(.606,.83,u));
  pearl(meeting+vec3(.0,lift+.013*cos(time*2.)-.025*ss(.604,.79,u),.0),r,1.21-.39*ss(.616,.73,u),0);
  if(u>.622){
   for(int j=0;j<17;j++){
    vec3 h=h3(8.28*float(j)+4.99);
    vec3 delta=(h-.5)*vec3(1.07,.0,1.02)*s;
    delta.y+=s*(.42+.551*h.y)-s*s*1.235;
    float mass=(1.-ss(.49,.91,s))*(.0046+.014*h.x);
    if(mass>.0006)pearl(meeting+delta,mass,1.23,0);
   }
  }
 }else{
  pearl(meeting,.057,.97,0);
 }
}
vec3 sceneLight(vec2 uv){
 night=scene>=4?1.:0.;
 skyHue=mix(vec3(.158,.394,.338),vec3(.146,.321,.439),night);
 sunHue=mix(vec3(1.,.641,.264),vec3(.242,.518,.812),night);
 sunV=normalize(vec3(-.47,.337,-.74));
 breeze=wind(.72,.47);
 float f=ss(0.,1.,u);
 vec3 at;
 float focal=1.196;
 if(scene==0){
  eye=vec3(-1.3+.59*u,.17+.13*f,2.736-1.19*f);
  at=vec3(-2.86+.61*u,.083,-1.695);
 }else if(scene==1){
  eye=vec3(-1.44+.64*u,1.007-.315*f,4.311-1.163*u);
  at=vec3(-.821+.58*f,.737,.05);focal=1.421;
 }else if(scene==2){
  eye=vec3(.72-1.136*u,.61+.32*u,2.96-.469*f);
  at=vec3(.243-.344*f,.796+.123*f,.0);focal=1.348;
 }else if(scene==3){
  eye=vec3(-.73+.676*u,1.624+.147*f,1.421-.13*u);
  at=axis(1.)+vec3(-.139+.18*u,.437-.328*ss(.338,.89,u),.03);focal=1.73;
 }else if(scene==4){
  eye=vec3(.49-.794*u,1.03+.27*u,1.636+.44*u);
  at=vec3(.045-.146*f,1.198-.119*f,.04);focal=1.66;
 }else{
  eye=vec3(.76+.361*u,.285+.314*f,3.062+.316*u);
  at=vec3(.06,.408-.593*ss(.0,.438,u),.915+.357*f);
  focal=1.38;
 }
 ray=aim(eye,at)*normalize(vec3(uv,focal));
 RGB=grove(ray);
 RGB=river(eye,ray,RGB);
 nearest=55.;
 if(scene!=0){
  RGB=ledge(eye,ray,RGB);
  tuft();
 }
 if(scene==5){
  float k=sat(time/2.87);
  if(time<2.87)pearl(vec3(.0,1.5-1.748*k*k,1.25),.044,1.6,0);
 }
 if(nearest<30.){
  RGB*=.87+.22*ss(.29,.81,ray.y+.53);
  RGB+=.125*lightBeam(ray);
 }
 RGB+=motes(eye,ray,vec3(0,.85,0.),1.113,.524,nearest);
 return RGB;
}

