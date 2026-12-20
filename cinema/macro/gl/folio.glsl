// In the studio of mourning red. Indigo thread-bound book, bronze seal, ink and bamboo.
uniform sampler2D paperType;
vec3 ro,rd,L;
float nearZ;
vec3 radiance;
mat2 pivot;
vec3 centre;
float angle;
float tile(vec2 raw,int mode){
 if(any(greaterThan(abs(raw-.5),vec2(.499))))return 0.;
 vec2 size=vec2(float(mode%2),float(mode/2));
 return textureLod(paperType,(size+raw)*.5,1.12).r;
}
float maskAt(vec2 q,int mode){
 vec2 ext=mode==0?vec2(2.024,2.024):mode==2?vec2(1.719,1.964):vec2(1.);
 vec2 uv=q/vec2(ext.x,-ext.y)+.5;
 return tile(uv,mode);
}
float bands(vec2 p,vec2 span,float thick){
 vec2 d=abs(p)-span;
 return min(max(d.x,d.y),0.)+length(max(d,0.))-thick;
}
float relief(float x,float w){return soft(w+.001,w-.001,abs(x));}
vec3 plane(float z){return ro+rd*((z-ro.z)/rd.z);}
float dust(vec3 q){return fbm(91.*q)+.26*n(236.*q);}
float haze(vec3 p){
 vec2 gp=p.xy+vec2(.081*time+.05,.19*sin(time*.81));
 float ink=.5+.5*sin((gp.x+.63*gp.y)*3.7+.27);
 float f=n(vec3(gp.x*1.36,gp.y*1.18,.11*time));
 return mix(.734,1.13,soft(.13,.73,f+.27*ink));
}
float etched(vec2 p){
 float v=maskAt(p,0);
 float reveal=ss(.05,.52,u+.083*fbm(vec3(p*9.36,1.9))-.152*(.47-p.x));
 return v*reveal;
}
float crag(vec3 p){
 float g=pow(sat(1.13-abs(p.x/.946)),3.);
 return (.165-.082*g)*fbm(p*vec3(6.47,2.23,2.48))+.185*fbm(p*vec3(1.87,.93,2.4))+.014*fbm(p*92.)+.0029*n(p*184.);
}
float incise(vec3 p){return .072*etched(p.xy)-crag(p);}
vec3 memorial(vec3 p){
 float k=etched(p.xy);
 vec2 t=vec2(.0023,.0);
 float first=incise(p);
 vec3 norm=normalize(vec3(incise(p+t.xyy)-incise(p-t.xyy),incise(p+t.yxy)-incise(p-t.yxy),.0071));
 float s=.18+.79*max(0.,dot(norm,L));
 float glint=.14*ggx(norm,-rd,L,.476);
 float x=rough(p*2.61);
 float fleck=rough(p*vec3(37.,64.,23.))+.27*n(p*163.);
 float rift=abs(.479-fbm(p*3.83+2.14*.43*x)-.076*fbm(p*21.3));
 vec3 coal=mix(vec3(.014,.028,.031),vec3(.127,.161,.162),ss(.26,.91,fleck*x*2.17));
 vec3 surface=coal*s+glint*vec3(.29,.355,.364);
 vec3 stone=surface*vec3(.473,.706,.729);
 stone+=exp(-184.*rift)*vec3(.123,.084,.037)*ss(.41,.69,x);
 vec3 gold=mix(vec3(.739,.296,.043),vec3(1.22,.916,.431),ss(.37,1.,fleck));
 float strength=.64+.284*s+.23*ss(.28,.71,x);
 return mix(stone,gold*strength+.133*glint,sat(1.24*k))+.0148*glint;
}
vec3 timber(vec3 p){
 float f=fbm(p*vec3(.211,4.69,1.82));
 float r=fbm(vec3(1.,p.y*36.+f*1.91,p.x*1.41));
 float lines=.5+.5*sin((p.y*16.43+r*.117+f*1.31+.417*n2(p.xy*2.4))*34.);
 float gap=soft(.036,.017,abs(fract(p.y*.55-.17)-.497));
 vec3 c=mix(vec3(.027,.006,.003),vec3(.144,.035,.009),ss(.27,.73,f*.62+r*.33+lines*.093));
 return c*(.342+.193*lines+.461*r)*(1.-.51*gap);
}
vec3 linen(vec3 p){
 vec2 xy=turn(.051)*p.xy;
 vec2 s=sin(xy*606.);
 float cloth=s.x*s.y*.053+n(p*139.)*.19+n(p*67.)*.14+.147;
 vec3 c=mix(vec3(.0061,.015,.029),vec3(.019,.053,.081),ss(.17,.91,cloth+fbm(p*5.37)*.366));
 return c;
}
vec3 vellum(vec3 p){
 vec2 xy=p.xy;float r=fbm(p*vec3(71.,18.,2.));
 float f=dust(p);
 float speck=n(p*526.);
 return vec3(.774,.577,.32)*(.55+.15*f+.26*r+.124*speck);
}
void box(vec3 c,vec3 w,int obj){
 vec3 m=(c-ro)/rd;
 vec3 v=w/abs(rd);
 vec3 a=m-v,b=m+v;
 float t=max(max(a.x,a.y),a.z);
 if(t<.0||min(b.x,min(b.y,b.z))<t||t>nearZ)return;
 nearZ=t;
 vec3 p=ro+rd*t;
 vec3 q=p-c;
 vec3 N=-sign(rd)*step(a.zxy,a.xyz)*step(a.yzx,a.xyz);
 float occl=.38+.66*max(0.,dot(N,L));
 vec3 C=vec3(.071,.062,.048);
 if(obj==0)C=linen(q);
 else if(obj==1)C=vellum(q)*(.66+.18*sin(q.z*1356.)+.18*n(p*51.));
 else if(obj==7){
  float bowl=length(q.xy/vec2(.22,.34));
  float rim=exp(-sq(bowl-.917)*189.);
  C=mix(vec3(.004,.006,.007),vec3(.034,.054,.058),ss(.606,.957,bowl));
  C+=vec3(.134,.093,.051)*rim+.037*ggx(N,-rd,L,.378);
 }else if(obj==2){
  C=linen(p);
  float groove=abs(q.x-.706);
  C*=1.-.26*exp(-groove*65.);
  C+=vec3(.86,.604,.328)*(.33+.25*n(p*39.))*exp(-160.*abs(groove-.017))*.14;
  float edge=max(abs(q.x)-w.x,abs(q.y)-w.y);
  C+=exp(142.*edge)*vec3(.083,.031,.019);
  C+=.029*ggx(N,-rd,L,.59);
 }else if(obj==3){
  C=vellum(p);
  vec2 coord=q.xy/vec2(1.055,-1.127)+.5;
  float writing=tile(coord,1);
  float outer=bands(q.xy,vec2(.187,.659),.0015);
  float frame=relief(outer,.0034)+.8*relief(outer+.017,.0017);
  C=mix(C,vec3(.279,.094,.03),sat(.94*frame));
  C=mix(C,vec3(.009,.007,.005),ss(.124,.71,writing));
 }else if(obj==4){
  C=vec3(.324,.063,.025)*(.39+.43*dust(q));
  C+=sunset*min(ggx(N,-rd,L,.314),1.)*.12;
 }else if(obj==5){
  C=vec3(.25,.114,.034)*(.23+.58*n(q*118.));
 }else if(obj==6){
  C=vec3(.219,.097,.049);
 }
 radiance=C*occl;
}
void wand(vec3 a,vec3 b,float r1,float r2,int obj){
 vec3 direction=normalize(b-a);
 vec3 delta=ro-a;
 vec3 z=rd-dot(rd,direction)*direction;
 vec3 x=delta-dot(delta,direction)*direction;
 float len=length(b-a);
 float slope=(r2-r1)/len;
 float rr=r1+dot(delta,direction)*slope;
 float variation=dot(rd,direction)*slope;
 float d0=dot(z,z)-variation*variation;
 float d1=dot(z,x)-rr*variation;
 float d2=dot(x,x)-rr*rr;
 float D=d1*d1-d0*d2;
 if(D<0.)return;
 float t=(-d1-sqrt(D))/d0;
 if(t<0.||t>nearZ)return;
 vec3 p=ro+t*rd;
 float u0=dot(direction,p-a);
 if(u0<0.||u0>len)return;
 vec3 norm=normalize(p-(a+direction*u0))-.034*direction;
 float s=.143+.78*sat(dot(norm,L)),g=ggx(norm,-rd,L,.26);
 vec3 c=vec3(.147,.067,.024);
 if(obj==0)c=vec3(.86,.663,.397)*(.504+.36*n(p*163.));
 if(obj==1)c=vec3(.273,.083,.017)*(.73+.16*sin(dot(norm,vec3(.7,.42,.7))*128.));
 if(obj==2)c=vec3(.016,.009,.006);
 if(obj==3)c=vec3(.836,.462,.124);
 if(obj==4)c=mix(vec3(.034,.018,.006),vec3(.339,.208,.071),ss(.029,.217,u0))*(.46+.54*n(p*136.));
 if(obj==5)c=vec3(.031,.043,.037)*(.62+.43*n(p*39.));
 radiance=c*s+.31*sunset*g*(obj==3?.67:.21);
 nearZ=t;
}

// Right-bound double leaves. A quadratic curl casts a moving soft shadow over both pages.
float med(vec2 p,vec2 a,vec2 b,float wa,float wb){
 vec2 d=b-a;
 float t=sat(dot(p-a,d)/dot(d,d));
 return soft(1.,-.6,(length(p-mix(a,b,t))-mix(wa,wb,t))/.0036);
}
float stroke(vec2 p,vec2 a,vec2 b,float w){return med(p,a,b,w,w);}
float fate;
float wind;
float chain(vec2 p,float signum){
 float x=p.x+signum*.456;float y=p.y+.81;
 float stem=x+.039*sin(4.617*y+.644*signum)+.052*signum*y+.017*sin(12.*y+11.*signum);
 float ink=soft(.0,-.006,abs(stem)-(.069-.037*y))*soft(1.656,1.42,y)*ss(-.007,.011,y);
 ink*=.437+.61*n2(vec2(187.*stem,6.*y));
 for(int i=0;i<8;i++){
  float k=float(i);
  float Y=.621+.119*k;
  float X=-.039*sin(4.617*Y+.644*signum)-.052*signum*Y-.017*sin(12.*Y+11.*signum);
  vec2 o=vec2(X-.456*signum,Y-.81);
  float j=signum*(mod(k,2.)==.0?1.:-1.);
  vec2 a=o+vec2(.183*j,.158+.13*h1(k+signum));
  vec2 b=a+vec2(.076*j,.063+.11*h1(k*43.));
  vec2 c=a+vec2(.119*j,.021+.08*h1(k*29.));
  ink=max(ink,med(p,o,a,.024,.0087));
  ink=max(ink,med(p,a,b,.011,.0017));
  ink=max(ink,med(p,a,c,.008,.0012));
 }
 return ink;
}
float ship(vec2 p){
 p=turn(.067)*p;
 float deck=soft(.018,.013,abs(p.y+.089+.15*p.x*p.x))*soft(.587,.452,abs(p.x));
 deck=max(deck,soft(.0,-.007,bands(p-vec2(.0,-.072),vec2(.394,.042),.008)));
 deck=max(deck,stroke(p,vec2(-.53,-.044),vec2(-.39,-.117),.024));
 deck=max(deck,stroke(p,vec2(.361,-.126),vec2(.529,-.039),.025));
 deck=max(deck,stroke(p,vec2(-.128,.0),vec2(-.137,.881),.013));
 deck=max(deck,stroke(p,vec2(.246,.0),vec2(.256,.646),.009));
 deck=max(deck,stroke(p,vec2(-.124,.767),vec2(.465,-.052),.003));
 deck=max(deck,stroke(p,vec2(-.134,.747),vec2(-.475,-.036),.003));
 vec2 a=p+vec2(.115,-.411);
 a.x-=.041*cos(a.y*5.);
 float d=bands(a,vec2(.24-.149*a.y,.336),.002);
 float sail=soft(.002,-.004,d)*(.281+.41*relief(d,.013)+.344*relief(fract(a.y*9.61)-.5,.04));
 a=p+vec2(-.248,-.298);
 a.x-=.034*cos(a.y*6.6);
 d=bands(a,vec2(.096-.147*a.y,.216),.002);
 sail+=soft(.002,-.004,d)*(.29+.29*relief(d,.012)+.35*relief(fract(a.y*15.61)-.5,.056));
 return sat(sail+deck);
}
float reed(vec2 p,float seed){
 float stem=.273*sin(seed+p.y*3.91)*(.832-seed*.063);
 float v=relief(p.x-stem,.006)*soft(.38,.0,p.y);
 vec2 f=turn(.73*sin(seed*61.14))*(p-vec2(.273*sin(seed)*(.832-seed*.063),.0));
 float r=length(f*vec2(.811,1.56));
 float a=atan(f.y,f.x);
 float edge=.16+.029*sin(6.*a)+.017*cos(11.*a);
 float leaf=soft(edge+.002,edge-.004,r)*(.436+.284*sin(a*7.31)+.069*sin(a*21.));
 return max(leaf,v);
}
vec3 illustration(vec2 pt,int story,vec3 base){
 vec2 p=pt+vec2(.005,.003)*(n(vec3(93.*pt,1.))-.5);
 vec2 q=p*vec2(3.21,5.07);
 float f=fbm(vec3(q,13.4));
 float grit=n2(p*143.);
 float wash=fbm(vec3(p*vec2(13.,39.),.52))-.5;
 float m=soft(.67,.138,abs(p.y-.324+.263*(f-.5)+.083*sin(5.72*p.x))+.097*wash);
 vec3 c=mix(base,vec3(.148,.099,.049),.47*sat(m)*f);
 float sky=soft(.241,.091,length(p-vec2(.339,.512)));
 if(story!=4&&story!=5&&story!=6)c=mix(c,vec3(.613,.098,.019),.66*sky*ss(.158,.39,f));
 vec3 black=vec3(.027,.019,.012);
 if(story==4){
  float cloud=fbm(vec3(p*vec2(3.62,7.19),.41));
  float g=fbm(vec3(p*vec2(6.,14.16)+3.*cloud,.172));
  float moon=soft(.296,.287,length(p-vec2(-.194,.12)));
  float h=sat((cloud-.217)*2.14-.23*moon+.476*(g-.483));
  c=mix(c,black,sat(pow(h,.81)+.128*wash+.082*grit));
  c+=vec3(.336,.313,.243)*moon*soft(.732,.346,g)*.7;
 }else if(story==5){
  float snow=soft(-.632,-.663,p.y+.03*sin(3.837*p.x)+wash*.094);
  float pine=max(chain(p,1.),chain(p,-1.));
  c=mix(c,black,pine*(.812+.163*grit));
  float x=p.x-.025;
  float band=length(vec2(x,p.y-.371)*vec2(.892,1.831))-.442;
  float drape=soft(.031,.023,abs(band));
  float thread=relief(abs(band)-.018,.004);
  c=mix(c,vec3(.101,.279,.197)*(.74+.321*grit),drape*.924);
  c+=thread*vec3(.36,.253,.079);
  c=mix(c,vec3(.94,.851,.69),snow*.63);
  vec2 pin=turn(-.137)*(p+vec2(.104,.63));
  float rod=med(pin,vec2(-.43,.0),vec2(.491,.0),.017,.003);
  vec2 peony=pin+vec2(.413,.0);
  float petals=soft(.124,.116,length(peony)+.032*cos(6.*atan(peony.x,peony.y)));
  c=mix(c,vec3(.873,.401,.083)*(.739+.292*grit),max(petals,rod)*(1.-.87*snow));
 }else if(story==6){
  float sea=ss(.199,.911,-p.y+wash*.241-.09*sin(p.x*4.87));
  c=mix(c,vec3(.048,.183,.171),sea*(.681+.25*sin(64.*p.y+wash*4.52)));
  c=mix(c,black,ship(p+vec2(.086,.243))*(.787+.186*grit));
  float k=dot(abs(p-vec2(.426,.696)),vec2(1.,.687));
  float line=stroke(p,vec2(.423,.69),vec2(.639,.27),.002);
  c=mix(c,vec3(.353,.034,.016),max(line,soft(.108,.101,k)));
 }else if(story==12){
  float mud=ss(.214,.751,-p.y+wash*.121);
  c=mix(c,vec3(.134,.064,.029),mud*(.611+.208*sin(44.*p.y+wash*8.)));
  for(int j=0;j<5;j++){
   float seed=float(j);
   vec2 a=p-vec2(.217*seed-.527,-.26+.142*cos(4.18*seed));
   c=mix(c,black,sat(reed(a,seed+.721))*.829);
  }
  c=mix(c,black,med(p,vec2(.94,.82),vec2(-.551,.383),.021,.004));
  for(int j=0;j<34;j++){
   vec3 h=h3(float(j)*11.931);
   vec2 mid=vec2(h.x-.46,.437+.312*h.x+.25*(h.y-.5));
   float d=length(p-mid)+.009*cos(5.*atan(p.y-mid.y,p.x-mid.x));
   c=mix(c,vec3(.745,.299,.025),soft(.034,.029,d));
  }
 }else if(story==15){
  vec2 a=turn(-.31)*p;
  float b=abs(a.y);
  float bow=a.x-.183+.232*cos(b*5.43)+.112*cos(b*7.33);
  float str=relief(a.x-.371,.0021);
  float wood=soft(.032,.026,abs(bow))*soft(.813,.794,b);
  c=mix(c,black,.66*max(wood,str*soft(.79,.76,b)));
  c=mix(c,black,stroke(a,vec2(-.082,.041),vec2(-.309,-.16),.0056));
  vec2 fruit=a-vec2(-.36,-.293);
  float citrus=length(fruit*vec2(1.376,1.0))+.027*sin(fruit.y*22.);
  c=mix(c,vec3(.914,.393,.016)*(.492+.41*grit),soft(.254,.244,citrus));
 }else{
  float water=ss(.171,.787,-p.y+.21*wash);
  float peak=ss(.196,.697,p.y+.491*(f-.52));
  c=mix(c,vec3(.023,.097,.118),water*(.55+.31*sin(71.*p.y+wash*8.13)));
  c=mix(c,vec3(.161,.242,.182),.74*peak);
  c=mix(c,black,ship((p+vec2(.183,.263))*1.31)*.46);
 }
 float fade=soft(.833,.623,abs(p.x))*soft(1.121,.7,abs(p.y));
 return mix(base,c,sat(fade*1.34));
}

const float D=1.964;
const float T=1.311;
const float F=.186;
vec3 pageOrigin=vec3(0.,0.,F+.027);
float delta,width;
int story,prior;
bool covers;
vec3 paperAt(vec2 xy,int mark,bool paint){
 vec3 q=vec3(xy,.13);
 vec3 color=vellum(q)*vec3(.98,1.049,1.144);
 float m=maskAt(xy,2);
 float a=bands(xy,vec2(.854,1.142),.005);
 float frame=relief(a,.004)+.984*relief(a+.021,.0027);
 float weather=fbm(q*vec3(4.,2.719,2.22));
 color*=.769+.331*weather;
 color=mix(color,vec3(.211,.056,.019),.759*frame);
 if(paint){
  color=illustration(xy,mark,color);
 }else{
  float stroke=imprint(mark,xy/(mark==4?1.509:mark==5||mark==14?1.828:2.186),1.19);
  float fleck=n(q*238.);
  float lig=0.;
  float space=mark==4?.351:mark==5||mark==14?.382:.382;
  for(int i=-1;i<=1;i++)lig+=relief(xy.x-float(i)*space,.00185)*soft(1.111,1.104,abs(xy.y));
  color=mix(color,vec3(.386,.099,.019),sat(.297*lig));
  color=mix(color,vec3(.0082,.0061,.005)+.041*fleck,sat(stroke*1.137));
  vec2 v=xy-vec2(-.747,-1.013);
  float seal=soft(.002,-.001,bands(v,vec2(.068),.002));
  float stamp=tile(v/vec2(.124,-.124)+.5,3);
  color=mix(color,vec3(.347,.004,.003),max(0.,seal-.86*stamp)*(.669+.37*fleck));
 }
 return color;
}
vec3 coverAt(vec2 p){
 vec3 cloth=linen(vec3(p,0.));
 if(scene==2)cloth*=vec3(3.82,.672,.394);
 if(scene==8)cloth*=vec3(1.46,1.12,1.);
 vec2 q=p+vec2(.551,scene==8?-.451:-.234);
 float tab=scene==8?.592:.892;
 float strip=bands(q,vec2(.169,tab),.006);
 float groove=bands(q,vec2(.152,tab-.03),.003);
 if(strip<.0){
  cloth=vellum(vec3(q,.21));
  float frame=relief(groove,.0041)+.82*relief(groove+.022,.003);
  float stain=n2(p*239.);
  float k;
  if(scene==8){
   vec2 pivot=q/vec2(1.061,-1.061)+.5;
   k=tile(pivot,1);
  }else{
   k=imprint(scene==0?7:8,q/1.692,1.14);
  }
  cloth=mix(cloth,vec3(.341,.073,.008),sat(frame));
  cloth=mix(cloth,vec3(.008,.005,.003)*(.96+.37*stain),sat(k*1.2));
 }
 float seam=p.x-.827;
 float h=abs(fract((p.y-.073)/.531)-.5);
 float stitches=relief(seam,.007)*soft(1.11,1.065,abs(p.y))+.91*ss(.826,.843,p.x)*relief(h,.0141);
 cloth+=vec3(.683,.531,.287)*stitches;
 return cloth*(1.-.34*relief(seam-.058,.009));
}
vec2 a,b;
vec3 shadowTone(float val){return mix(vec3(.849,.711,.582),vec3(.101,.117,.162),val);}
void flatPage(float side){
 // Fixed leaves change height very slightly near the stitched spine.
 if(side>.0&&covers)return;
 vec3 x=plane(F);
 float X=side*x.x;
 float curl=.043;
 for(int i=0;i<3;i++){
  x=plane(F-.011+curl*(1.-exp(-max(0.,X)*4.))*soft(1.71,.097,X));
  X=side*x.x;
 }
 if(X<.0||X>D||abs(x.y)>T)return;
 float t=(x.z-ro.z)/rd.z;
 if(t>nearZ)return;
 vec2 xy=x.xy+vec2(-side*D*.5,0.);
 vec3 ink=paperAt(xy,side>.0?prior:story,side>.0);
 float edge=exp(-11.*abs(X));
 float contact=1.-.649*edge;
 float light=ss(-.673,.565,.573*x.y-.416*x.x+.263+.134*sin(time*.41));
 float penumbra=0.;
 if(delta<3.11){
  vec3 outLight=L;
  float shade=side*(a.x-a.y*outLight.x/outLight.z);
  float dx=D*shade;
  float dy=x.y+X*a.y*L.y/max(.017,shade*L.z);
  float feather=.021+.51*max(a.y,.0);
  penumbra=soft(dx+feather,dx-feather,X)*soft(T+.246,T-.043,abs(dy));
  penumbra*=ss(.0,.1,shade);
 }
 float silver=clamp(.114+.291*light,.04,.36);
 radiance=ink*contact*(vec3(.47,.491,.506)+silver)*mix(vec3(1.),vec3(.221,.263,.292),penumbra);
 nearZ=t;
}
void leaf(){
 // The page is a ruled surface with a changing camber. Solve its quadratic intersection.
 vec3 v=ro-pageOrigin;
 float x=dot(v.xz,a),z=dot(v.xz,b);
 float dx=dot(rd.xz,a),dz=dot(rd.xz,b);
 float A=width*dx*dx;
 float B=dz-width*dx*(D-2.*x);
 float C=z-width*x*(D-x);
 float det=B*B-4.*A*C;
 if(det<.0)return;
 float m=-.5*(B+(B<.0?-1.:1.)*sqrt(det));
 vec2 ts=abs(A)<1.e-7?vec2(-C/B,99.):vec2(m/A,C/m);
 for(int i=0;i<2;i++){
  float t=ts[i];
  if(t<.052||t>nearZ)continue;
  vec3 p=v+rd*t;
  float s=dot(p.xz,a);
  if(s<.0||s>D||abs(p.y)>T)continue;
  vec2 tang=a+width*(D-2.*s)*b;
  vec3 normal=normalize(vec3(-tang.y,0.,tang.x));
  bool right=dot(normal,rd)<.0;
  vec2 uv=vec2((right?1.:-1.)*(s-.5*D),p.y);
  vec3 ink;
  if(right)ink=paperAt(uv,story,true);
  else if(covers)ink=coverAt(uv);
  else ink=paperAt(uv,prior,false);
  if(!right)normal=-normal;
  float ambient=.293;
  float light=.867*sat(dot(normal,L));
  float facing=dot(-rd,normal);
  float gloss=ggx(normal,-rd,L,.52)*.052;
  float sheen=ss(.261,.961,1.-facing)*.071;
  float edge=soft(.026,.0,min(T-abs(p.y),D-s));
  radiance=ink*(ambient+light)*(.523+.474*ss(.0,.17,s))+.19*edge*ink+gloss+sheen;
  if(scene==8&&right)radiance*=.87;
  nearZ=t;
 }
}
void props2(){
 vec3 a=vec3(2.081,-1.273,.075);
 vec3 d=normalize(vec3(.328,1.,.0));
 wand(a,a+.231*d,.002,.059,4);
 wand(a+.231*d,a+.439*d,.061,.046,2);
 wand(a+.269*d,a+.289*d,.061,.058,3);
 wand(a+.393*d,a+.468*d,.062,.061,3);
 wand(a+.466*d,a+2.83*d,.056,.048,1);
 wand(a+2.827*d,a+2.914*d,.052,.049,2);
 box(vec3(-2.39,.504,.19),vec3(.219,.216,.193),4);
 box(vec3(-2.39,.504,.39),vec3(.182,.174,.061),5);
 vec3 f=vec3(-2.39,.504,.463);
 wand(f-vec3(.129,.0,.0),f+vec3(.129,.0,.0),.082,.082,3);
}
vec3 sceneLight(vec2 uv){
 float k=ss(0.,1.,u);
 bool osmanthus=scene==2&&u<.368;
 story=osmanthus?12:scene<=1?4:scene<=3?5:scene<=5?6:scene==6?12:14;
 prior=scene==4?15:scene==2?12:story;
 covers=scene==0||(scene==2&&!osmanthus)||scene==8;
 bool opened=scene%2==1||scene==6||osmanthus;
 float phase=opened?1.:scene==8?1.-ss(.163,.779,u):scene==4?ss(.424,.563,u):scene==2?ss(.431,.57,u):ss(.746,.936,u);
 delta=phase*pi+(covers?.085*phase:0.);
 a=vec2(-cos(delta),sin(delta));
 b=vec2(a.y,-a.x);
 width=.272*sin(delta)+.029*cos(delta);
 // Delay the revelation of the verso for the closing shot.
 vec3 at=vec3(-.884+.653*phase,.076,.169);
 if(opened)at=vec3(-.421-.418*k,.041-.097*k,.177);
 if(scene==4)at=vec3(.167-.332*k,.057,.16);
 if(scene==2)at=vec3(osmanthus?.562-.47*k:-.933+1.414*phase,.057,.16);
 if(scene==0)at.x=-.987+.442*k+.326*phase;
 if(scene==8)at=vec3(-.243-.718*k,.057,.16);
 ro=at+vec3(-.813+1.096*k,-1.11+.695*k,opened?4.96-.534*k:5.143+.177*k);
 rd=aim(ro,at)*normalize(vec3(uv,opened?1.56+.069*u:1.571));
 L=normalize(vec3(-.63,.638,.793));
 float angle=.126-.099*k;
 ro.xy=turn(-angle)*ro.xy;rd.xy=turn(-angle)*rd.xy;
 nearZ=-ro.z/rd.z;
 vec3 p=ro+rd*nearZ;
 vec2 d=p.xy+vec2((covers?D*.5:.0)-.161,.116);
 radiance=timber(p)*(.417+.526*ss(.087,.342,bands(d,vec2(covers?.986:1.952,1.333),.01)));
 if(covers)radiance*=1.-.68*ss(.611,.997,phase)*soft(.284,-.06,bands(p.xy-vec2(1.084,-.064),vec2(.991,1.315),.008));
 float base=covers?-D*.5:0.;
 float extent=covers?D*.5:D;
 box(vec3(base,.0,.017),vec3(extent+.035,1.352,.017),0);
 box(vec3(base,.0,.09),vec3(extent-.007,1.305,.068),1);
 props2();
 flatPage(-1.);flatPage(1.);
 leaf();
 vec3 x=ro+rd*nearZ;
 vec3 rgb=radiance*(.723+.309*ss(-1.491,.427,x.y-.38*x.x+.32))*haze(x);
 rgb+=motes(ro,rd,vec3(.46,.14,.62),.59,.377,nearZ);
 if(scene==2)rgb*=.054+.946*ss(.001,.02,abs(u-.368));
 if(scene==8)rgb*=1.-.956*ss(.847,1.,u);
 return rgb;
}

