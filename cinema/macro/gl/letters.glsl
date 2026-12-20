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

// The same washed celadon binding returns on the handkerchief in chs XXXIV and XCVII.
float nap(vec2 p){
 float h=.17*sin(p.x*293.)*sin(p.y*337.)+.21*sin(p.x*414.+.62*sin(p.y*261.));
 return .823+.232*h+.148*n(vec3(272.*p,.519))+.106*fbm(vec3(46.*p,13.));
}
float bend2(vec2 p){
 return .089*sq(p.x)+.056*sq(p.y)+.009*sin(8.32*p.y+.52*p.x);
}
float kEmb(vec2 p){
 vec2 a=p;
 float r=length(a);
 float k=atan(a.y,a.x);
 float phi=k-.052;
 float d=abs(r-(.043+.021*cos(5.*phi)));
 return soft(.009,.003,d)+.93*soft(.016,.011,r);
}
vec3 silkThread(vec2 p,vec2 extent,int index,float ink,float shrink,float lod){
 vec2 d=extent-abs(p);
 float dist=min(d.x,d.y);
 float crossThread=sin(348.*p.x+.62*sin(92.*p.y))*sin(191.*p.y+1.92*sin(213.*p.x));
 float tone=nap(p);
 vec3 linen=mix(vec3(.649,.664,.491),vec3(.87,.791,.648),fbm(vec3(p*3.1,19.)));
 linen*=tone*(.911+.076*crossThread);
 vec3 piping=vec3(.095,.243,.219)*(.747+.29*tone);
 vec3 cotton=mix(linen,piping,.518);
 float braid=soft(.044,.013,dist)+.86*soft(.008,.005,abs(dist-.057));
 float seed=.5+.5*cos((d.x<d.y?p.y:p.x)*257.);
 float stitch=soft(.005,.003,abs(dist-.092))*(.43+.57*seed);
 linen=mix(linen,cotton,sat(braid));
 linen=mix(linen,piping,sat(stitch+.51*soft(.0028,.0011,abs(dist-.122))));
 vec2 corner=d-vec2(.209);
 float flower=kEmb(corner);
 vec2 vine=turn(.526)*corner;
 float stem=soft(.004,.0017,abs(vine.y-.031*sin(46.*vine.x)))*soft(.164,.026,abs(vine.x));
 linen=mix(linen,piping,sat(flower+.86*stem));
 float fold=exp(-55.*abs(p.y-.37+.012*p.x))*soft(1.,.13,abs(p.x));
 linen*=1.-.06*fold;
 vec2 t=p*shrink;
 float print=imprint(index,t,lod);
 float blot=.043*fbm(vec3(199.*p,11.));
 float ghost=.0;
 if(index==9)ghost=imprint(7,vec2(-p.x+.036,p.y-.091)*shrink,2.7);
 vec3 inkTone=vec3(.0091,.017,.016)+blot*.812;
 return mix(linen,inkTone,sat(.074*ghost+print*ink));
}
float silkWaves(vec2 p,float t,float rise){
 float k=length(p-vec2(.74,-.853));
 float fold=.021*exp(-4.3*k)*sin(19.*p.y+6.161*p.x+.42*sin(18.*p.x));
 float bow=p.x+.058*sin(3.91*p.y);
 fold+=.041*exp(-36.*abs(bow+.73))-.017*exp(-31.*abs(bow+.792));
 fold+=.029*exp(-38.*abs(p.y-.37+.012*p.x))+.031*exp(-21.*abs(p.x-.418));
 float amp=.007+.064*ss(.634,1.096,max(abs(p.x),abs(p.y)));
 float flutter=.67*sin(12.39*p.x+6.774*p.y+t*1.67)+.41*cos(15.33*p.y+t*1.569);
 return .13+fold+amp*(.46+.49*flutter)+.008*fbm(vec3(p*21.,8.))+rise*.068*(p.x+.281);
}

vec2 vent;
float glow,warmth;
float eaves(vec2 p){
 vec2 g=turn(.293)*(p-vec2(.06*cos(time*.27),.04*sin(time*.39)));
 float tx=length(sin(vec2(g.x*5.42,g.y*3.67)));
 float slats=ss(.014,.27,abs(sin(3.81*g.x)))*ss(.074,.24,abs(sin(2.091*g.y)));
 float light=.62+.38*sat(slats+1.09*tx);
 vec2 bamboo=p+vec2(.16*cos(.573*time),.081*sin(.693*time));
 for(int j=0;j<12;j++){
  vec3 a=h3(34.19*float(j)+.844);
  vec2 q=turn(a.z*2.471+sin(time*.79)*.042)*(bamboo-(a.xy-.5)*vec2(6.03,4.23));
  float area=length(q*vec2(.45,2.49));
  light*=.71+.29*ss(.089,.324,area);
 }
 return light;
}
float fray(vec2 p){
 return .0109*sin(9.*p.y+4.6*p.x)+.00091*n(vec3(196.*p,5.));
}
float printProgress(vec2 p){
 // Across the four columns, from upper right down the page.
 float j=clamp(round(1.5-p.x/.369),.0,3.);
 float h=1.-(p.y+.944)/1.888;
 return (j+h)*.25;
}
float faceHeight(vec2 p){
 float rise=scene==3?.11*sin(3.8*time):.0;
 return silkWaves(p,time*.729,rise);
}
void handkerchief(){
 // A second, partially folded cloth is visible beneath the one with the last quatrain.
 float a=scene==0?.097:scene==3?.26:.173;
 vec3 under=plane(.076);
 vec2 b=turn(a)*(under.xy+vec2(.386,-.168));
 if(max(abs(b.x),abs(b.y))<1.242){
  float t=(.076-ro.z)/rd.z;
  if(t<nearZ){
   radiance=silkThread(b,vec2(1.242),10,scene<2?.0:.912,.487,1.47);
   radiance*=.514+.36*ss(-.095,.31,max(abs(under.x),abs(under.y))-1.244);
   nearZ=t;
  }
 }
 vec3 p=plane(.163);
 for(int j=0;j<4;j++)p=plane(faceHeight(p.xy));
 float t=(p.z-ro.z)/rd.z;
 float edge=1.243+fray(p.xy);
 if(max(abs(p.x),abs(p.y))>=edge || t>=nearZ)return;
 vec2 e=vec2(.0024,.0);
 float dx=faceHeight(p.xy+e.xy)-faceHeight(p.xy-e.xy);
 float dy=faceHeight(p.xy+e.yx)-faceHeight(p.xy-e.yx);
 vec3 N=normalize(vec3(-dx,-dy,.0048));
 float attenuation=.41+.68*sat(dot(N,L));
 float sheen=.136*ggx(N,-rd,L,.55)+.21*fresnel(-rd,N);
 float nib=.981-1.414*ss(.691,1.,u);
 float reveal=scene==0?.0:scene==1?ss(.682,.741,u)*ss(.346,.399,p.x)*ss(nib-.062,nib+.036,p.y+.051*sin(p.x*53.)):1.;
 int mark=scene==1?10:9;
 vec3 paper=silkThread(p.xy,vec2(edge),mark,reveal,.47,1.127);
 // Ink dries to charcoal; a droplet darkens the silk by capillarity.
 vec2 drip=p.xy-vec2(-.528,.19);
 float drift=scene==2?ss(.38,.714,u):scene==3?1.:.0;
 float r=length(drip)+.023*(fbm(p*31.)-.5);
 float damp=drift*soft(.164*sqrt(drift),.103*sqrt(drift)-.001,r);
 paper*=1.-damp*(.31+.141*exp(-74.*abs(r-.122*sqrt(drift))));
 radiance=paper*attenuation+vec3(.973,.793,.479)*sheen;
 nearZ=t;
}
vec2 cardExtent;
vec3 slip(vec2 p,int i){
 vec3 base=vellum(vec3(p,.073))*(i==5?vec3(1.12,.432,.614):i==6?vec3(.98,.897,.836):vec3(1.,1.071,1.206));
 float damp=fbm(vec3(p*6.,1.94));
 vec2 m=p/cardExtent;
 float corner=1.-max(abs(m.x),abs(m.y));
 float edge=bands(p,cardExtent-.094,.0021);
 float stroke=relief(edge,.0044)+.761*relief(edge+.022,.0029);
 if(i==5||i==6||i==2){
  vec2 petals=cardExtent-abs(p)-vec2(.14);
  float print=kEmb(petals);
  stroke+=.73*print;
  stroke+=.33*exp(-abs(atan(petals.y,petals.x)*.51+length(petals)*11.-1.)*8.);
 }
 base=mix(base,vec3(.364,.036,.011)*(.55+.58*damp),sat(stroke*.887));
 vec2 d=p;
 float extent=i==0?2.917:i==1?2.18:i==2?2.13:i==5?2.231:i==6?2.11:i==11?2.56:2.134;
 float ink=imprint(i,d/extent,1.14);
 if(i==3)ink*=ss(.029,.172,sat(u*1.291-printProgress(p.xy)*.792)+.073);
 base=mix(base,vec3(.008,.007,.005)+.033*n2(p*201.),sat(ink*1.13));
 return base;
}
void letter(int mark){
 cardExtent=(mark==5||mark==6)?vec2(.683,1.283):mark==0?vec2(1.637,1.134):mark==11?vec2(1.401,1.328):vec2(1.006,1.268);
 vec3 p=plane(.106);
 for(int j=0;j<3;j++)p=plane(.096+.061*bend2(p.xy)+.012*exp(-87.*abs(p.x-.012*p.y)));
 float t=(p.z-ro.z)/rd.z;
 float side=bands(p.xy,cardExtent,.0);
 if(side<.0&&t<nearZ){
  float ridge=exp(-151.*abs(p.x-.012*p.y));
  vec3 stain=slip(p.xy,mark);
  radiance=stain*(.891+.094*sign(p.x-.012*p.y)*ridge+.192*exp(-212.*abs(side)));
  nearZ=t;
 }else{
  radiance*=1.-.688*soft(.083,-.07,bands(p.xy-vec2(.053,-.053),cardExtent,.0));
 }
}

void bench(){
 float left=scene<=3?1.89:scene==5?2.279:scene==4?2.176:scene>8?1.392:1.861;
 vec3 q=vec3(left,-.274,.091);
 box(q,vec3(.296,.412,.087),5);
 box(q+vec3(.0,.0,.117),vec3(.274,.388,.053),7);
 vec3 s=vec3(-left,-.672,.113);
 box(s,vec3(.127,.147,.121),4);
 box(s+vec3(.0,.0,.151),vec3(.113,.132,.034),5);
 wand(s+vec3(-.084,.0,.182),s+vec3(.084,.0,.182),.052,.052,3);
 float penX=left-.479;
 if(scene<=3)penX=1.478;
 if(scene>8){penX=.911;q.x=1.252;}
 vec3 a=vec3(penX-.096,-1.211,.107);
 vec3 b=normalize(vec3(.152,1.,.0));
 if(scene==1){
  float k=ss(.602,.692,u);
  float inkY=.981-1.414*ss(.691,1.,u);
  vec2 tip=vec2(.563+.059*sin(time*19.3)+.019*cos(time*67.63),inkY+.041*sin(time*28.19));
  float altitude=faceHeight(tip)+.008+.023*pow(sat(sin(21.*time)),5.);
  a=mix(vec3(2.966,2.417,2.466),vec3(tip,altitude),k);
  b=normalize(vec3(.71+.084*cos(time*2.6),.86+.192*sin(time*3.264),1.314));
 }
 wand(a,a+.269*b,.002,.049,4);
 wand(a+.263*b,a+.361*b,.049,.04,2);
 wand(a+.279*b,a+.294*b,.052,.052,3);
 wand(a+.337*b,a+.377*b,.047,.047,3);
 wand(a+.377*b,a+2.534*b,.039,.041,1);
 wand(a+2.534*b,a+2.663*b,.045,.047,2);
}
vec3 sceneLight(vec2 uv){
 float k=ss(.0,1.,u);
 vec3 at=vec3(.21-.371*k,.19-.347*k,.137);
 float z=4.871-.23*u;
 float focal=1.54;
 if(scene==0){at.x=-.672+.761*k;z=5.28-.743*k;}
 if(scene==1){at.x=.79-.421*k;z=5.123-.87*k;}
 if(scene==2){at=vec3(.212-.443*k,.087-.326*k,.127);z=5.538-.792*k;}
 if(scene==3){at=vec3(-.121-.551*k,.346-.827*k,.134);z=4.48+.941*k;}
 if(scene==4){at.x=-.32-.216*k;z=4.926+.512*k;}
 if(scene==5){at.x=-.143-.072*k;z=4.27+.728*k;}
 if(scene==9){at.x=.721-.674*k;at.y=-.145+.313*k;z=5.618-.337*k;}
 if(scene==10){at.x=-.556+.752*k;at.y=.094-.172*k;z=5.293+.614*k;}
 ro=at+vec3(scene==3?.97-.771*k:-1.018+1.341*k,-1.971+.92*k,z);
 rd=aim(ro,at)*normalize(vec3(uv,focal));
 float angle=(scene%2==0?.133:-.094)+.042*u;
 ro.xy=turn(angle)*ro.xy;
 rd.xy=turn(angle)*rd.xy;
 L=normalize(vec3(-.617,.578,.636));
 nearZ=-ro.z/rd.z;
 vec3 pt=ro+rd*nearZ;
 radiance=timber(pt);
 if(scene==0||scene==3)radiance=linen(pt)*vec3(1.74,1.038,.704);
 if(scene<=3)handkerchief();
 else letter(scene==4?11:scene==5?0:scene-4);
 if(scene!=0&&scene!=3)bench();
 vec3 p=ro+rd*nearZ;
 float fire=scene==1?ss(.623,.712,u):scene==0?.0:scene==2?.911:scene==3?.46+.39*ss(.731,.815,u):scene==4?.77:scene==5?.817:.0;
 float local=soft(3.68,.24,length(p.xy-vec2(-1.431,.942)));
 float flicker=.862+.194*n(vec3(time*5.61,.2,.31))+.096*n(vec3(time*14.3,.0,4.2));
 vec3 night=scene==0||scene==1?vec3(.092,.143,.213):vec3(.173,.229,.273);
 if(scene>=6)night=vec3(.751,.839,.937);
 vec3 light=night+fire*vec3(1.461,.783,.364)*flicker*(.258+.792*local);
 float occlusion=eaves(p.xy);
 vec3 C=radiance*light*occlusion;
 C+=vec3(.218,.071,.029)*fire*sq(local)*.538;
 C+=motes(ro,rd,vec3(.28,.46,.72),.471,.217,nearZ);
 return C;
}

