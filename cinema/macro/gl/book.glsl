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
void props(){
 // Brush at the edge of the desk, with a brass ferrule and dry ink.
 vec3 a=vec3(1.187,-1.203,.089);
 vec3 b=normalize(vec3(.312,1.,.0));
 wand(a,b*.259+a,.002,.058,4);
 wand(a+.259*b,a+.42*b,.058,.05,2);
 wand(a+.272*b,a+.296*b,.061,.061,3);
 wand(a+.396*b,a+.448*b,.054,.054,3);
 wand(a+.447*b,a+2.56*b,.052,.047,1);
 wand(a+2.5*b,a+2.719*b,.051,.05,2);
 wand(a+2.58*b,a+2.611*b,.055,.055,3);
 vec3 i=vec3(2.043,-.475,.0);
 box(i+vec3(0.,0.,.068),vec3(.329,.476,.068),5);
 box(i+vec3(0.,0.,.134),vec3(.31,.461,.043),7);
 // Abraded cinnabar stone seal.
 box(vec3(-1.516,.84,.216),vec3(.211,.213,.218),4);
 box(vec3(-1.516,.84,.431),vec3(.187,.193,.061),5);
 vec3 s=vec3(-1.516,.84,.491);
 wand(s-vec3(.122,0.,0.),s+vec3(.122,0.,0.),.087,.087,3);
}
void codex(){
 box(vec3(0.,0.,.006),vec3(.914,1.281,.016),0);
 box(vec3(.004,.0,.094),vec3(.89,1.244,.079),1);
 box(vec3(0.,0.,.182),vec3(.916,1.273,.012),2);
 box(vec3(-.488,.264,.195),vec3(.213,.689,.003),3);
 float p=.798;
 wand(vec3(p,-1.301,.202),vec3(p,1.302,.202),.0081,.0081,0);
 for(int j=0;j<4;j++){
  float k=(float(j)-1.5)*.683;
  wand(vec3(p,k,.199),vec3(.93,k,.199),.009,.009,0);
  wand(vec3(.921,k,-.02),vec3(.921,k,.206),.011,.011,0);
 }
 wand(vec3(p,1.28,.0),vec3(p,1.28,.209),.012,.012,0);
 wand(vec3(p,-1.28,.0),vec3(p,-1.28,.209),.012,.012,0);
}
void paper(){
 vec3 p=plane(.127);
 vec2 q=p.xy;
 float arc=exp(-11.1*abs(q.x-.972));
 float w=sin(q.x*4.17-.63)+.43*cos(q.y*3.571+.12*time);
 float warp=.028*w+.076*arc;
 p=plane(.127+warp);
 q=p.xy;
 float rim=bands(q,vec2(1.036,1.355),.007);
 if(rim>0.)return;
 nearZ=(p.z-ro.z)/rd.z;
 vec3 c=vellum(p);
 c*=.918+.081*ss(.0,1.,w);
 float m=maskAt(q,2);
 float T=ss(.0,.93,u);
 float reveal=ss(.0,.07,T*1.18-(.743-q.x)*.476-.14*(.73-q.y)-.068*fbm(p*12.317));
 m*=.64+.36*reveal;
 float edge=bands(q,vec2(.893,1.111),.0031);
 c=mix(c,vec3(.13,.046,.018),.72*sat(.69*relief(edge,.0024)+relief(edge-.019,.0041)));
 for(int j=0;j<3;j++){
  c=mix(c,vec3(.294,.119,.038),.31*relief(q.x-.444*float(j-1),.0014)*(1.-ss(1.062,1.116,abs(q.y))));
 }
 float bleed=n(p*127.)*.03;
 c=mix(c,vec3(.011,.009,.006)+bleed,sat(1.11*m));
 // A tiny square seal, separated from the verse.
 vec2 mark=q-vec2(-.846,-1.021);
 float chip=tile(mark/vec2(.093,-.093)+.5,3);
 float wax=1.-ss(.0,.0016,bands(mark,vec2(.049),.001));
 c=mix(c,vec3(.318,.004,.002),max(0.,wax-.998*chip)*(.69+.41*n(p*96.)));
 c*=1.-.38*arc;
 radiance=c*vec3(.927,.991,1.136);
}
vec3 sceneLight(vec2 uv){
 float k=ss(.0,1.,u);
 vec3 at=vec3(.0,.0,.15);
 float focus;
 if(scene==0){
  ro=vec3(-.844+1.11*k,-1.2+.714*u,3.616+.717*u);
  at=vec3(.29-.42*u,.046-.087*u,.154);
  focus=1.244;
 }else if(scene==1){
  ro=vec3(-1.54+1.464*k,-1.51+.61*u,4.277+.643*k);
  at=vec3(-.422+.366*k,.157-.13*k,.16);
  focus=1.523;
 }else{
  ro=vec3(.589-.667*u,-.562-.271*u,4.817-.111*u);
  at=vec3(-.16+.174*k,.0,.142);
  focus=1.648;
 }
 rd=aim(ro,at)*normalize(vec3(uv,focus));
 L=normalize(vec3(-.51,.76,.58));
 float rot=scene==0?-.024+.036*u:scene==1?.214-.056*u:.103-.063*u;
 pivot=turn(-rot);
 rd.xy=pivot*rd.xy;ro.xy=pivot*ro.xy;
 nearZ=-ro.z/rd.z;
 vec3 xyz=ro+rd*nearZ;
 if(scene==0){
  for(int k0=0;k0<3;k0++)xyz=plane(crag(xyz));
  vec3 halo=memorial(xyz)*haze(xyz);
  halo+=motes(ro,rd,vec3(.0,.0,1.),.94,.166,nearZ);
  return halo;
 }
 float block=bands(xyz.xy+vec2(-.212,.172),vec2(.926,1.353),.021);
 float drop=1.-ss(-.113,.103,block);
 float pen=abs(xyz.x-1.569-.309*xyz.y);
 float brushShade=(1.-ss(.021,.174,pen))*ss(-1.414,-1.,xyz.y);
 radiance=timber(xyz)*(1.-.81*drop)*(1.-.81*brushShade);
 props();
 if(scene==1)codex();
 else {
  box(vec3(.012,.0,.03),vec3(1.081,1.384,.032),2);
  box(vec3(.0,.0,.084),vec3(1.041,1.362,.02),1);
  paper();
 }
 vec3 p=ro+rd*nearZ;
 float beam=ss(-.94,.613,-p.x+.641*p.y+.52*time*.118);
 vec3 finalC=radiance*(.448+.657*beam)*haze(p);
 finalC+=vec3(.044,.021,.008)*beam*exp(-sq(.81*(p.y-1.387)));
 finalC+=motes(ro,rd,vec3(0.,.443,.76),.487,.247,nearZ);
 return finalC;
}

