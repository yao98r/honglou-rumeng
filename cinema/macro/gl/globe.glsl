// A candle seen through a hand lantern, ch. XLV. Glass segments, wood,
// chasing, wick, singlet reflections, beads and rain reconstructed for this view.
const vec3 flame=vec3(1.,.332,.076),honey=vec3(1.,.613,.205),winter=vec3(.458,.776,1.);
float f,lit,beat;
vec3 lightAt;
mat2 swivel,roll;
float segment(vec2 x,vec2 a,vec2 b,float w0,float w1,float blur){
 vec2 r=b-a;float t=sat(dot(x-a,r)/dot(r,r));
 float d=length(x-a-r*t)-mix(w0,w1,t);
 return soft(blur,-blur,d);
}
float leaves(vec2 p,float seed,float width){
 float o=seed*.663;
 float t=.091*sin(1.16*time+o)+.064*sin(time*1.471+o*.512);
 p.x+=.129*t*sq(1.12+p.y);
 vec2 base=vec2(.0,-2.14),tip=vec2(.112,1.92);
 float mask=segment(p,base,tip,.037,.014,width);
 for(int k=0;k<8;k++){
  float h=float(k);
  float wave=(.8+.31*sin(time*1.13+h))*t;
  float s=k%2==1?1.:-1.;
  vec2 node=mix(base,tip,(h+.16)*.137);
  mask=max(mask,segment(p,node-vec2(.031,.02),node+vec2(.033,.018),.013,.009,width));
  vec2 joint=node+vec2(.37*s+wave,.28+wave*s);
  vec2 far=joint+vec2(.513*s,.14+.151*cos(3.*h+o)+wave);
  mask=max(mask,segment(p,node,joint,.016,.008,width));
  mask=max(mask,segment(p,joint,far,.009,.004,width));
  for(int j=0;j<7;j++){
   vec3 r=h3(h*4.341+float(j)*17.73+seed);
   vec2 root=mix(joint,far,float(j)*.16);
   float angle=(.82+.32*r.x)*s+1.07*(r.y-.5)+t*.43+.323*sin(o+time*1.713)*r.z;
   vec2 uv=turn(-angle)*(p-root);
   float lengthLeaf=.261+r.y*.412;
   float b=-uv.y/lengthLeaf;
   float e=soft(1.02,.89,b)*ss(-.031,.127,b);
   float leaf=abs(uv.x-s*.091*b*(1.-b))-.043*sin(pi*sat(b))*(.67+.57*r.x);
   mask=max(mask,e*soft(width,-width,leaf));
  }
 }
 return mask;
}

float mod1(float a,float b){return mod(a+.5*b,b)-.5*b;}
float lined(float x,float a){return soft(a+.0011,a-.0012,abs(x));}
vec3 fromWorld(vec3 x){x.xy=roll*x.xy;x.xz=swivel*x.xz;return x;}
vec3 toWorld(vec3 x){x.xz=transpose(swivel)*x.xz;x.xy=transpose(roll)*x.xy;return x;}
// rain crossing the optical path at four depths. 180 degree virtual shutter.
float sheets(vec2 pos,float near){
 float sum=0.;
 for(int i=0;i<4;i++){
  float j=float(i);
  float sc=(1.11+.34*j)*near;
  vec2 r=turn(-.201-.016*sin(j+time*.81))*pos*vec2(87.,8.8)*sc;
  r.y+=time*(23.1+2.7*j+sin(j*33.));
  vec3 H=h3(dot(floor(r),vec2(9.119,33.43))+j*2.16);
  if(H.z>.279)continue;
  vec2 p=fract(r)-.23-.54*H.xy;
  float q=exp(-p.x*p.x*66.)*soft(.42,.04,abs(p.y));
  sum+=q*(.14+.34*H.z)*(.47+.41*H.y);
 }
 return .64*sum;
}
vec3 vista(vec2 p,float door){
 float h=sin(.86*time+.63);
 vec2 m=p-vec2(.13*h,1.26);
 vec3 color=vec3(.177,.354,.459)*(.56+.29*h+.47*fbm(vec3(m*.86,time*.05)));
 vec2 q=turn(.052)*p;
 vec2 inside=abs(q);
 float wood=max(soft(.09,.024,abs(mod1(q.x,.874))),soft(.113,.061,abs(mod1(q.y-.21,2.47))));
 float bars=soft(.051,.002,abs(mod1(q.x,.219)));
 float screen=soft(.018,.0,abs(mod1(q.y-.12,.82)));
 vec2 d=abs(mod(p*vec2(.226,.594)+.5,1.)-.5)*vec2(3.5,1.6);
 float a=length(d-vec2(.7,.344));
 float lantern=soft(.21,.108,a)+.27*exp(-2.4*a);
 color=mix(color,flame*.218,ss(.11,2.8,abs(q.x))*lantern);
 color=mix(color*(.65-.59*wood)*(.88-.47*bars-.13*screen),.023*vec3(.28,.1,.07),door*wood);
 return color*.51;
}
vec3 beyond(vec3 dir,vec3 eye){
 vec3 view=toWorld(dir);
 vec2 pos=view.xy*5.23+toWorld(eye).xy;
 float a=scene==0?1.:0.;
 if(scene==1)pos+=vec2(time*.54,.162*sin(beat));
 vec3 col=vista(pos,a);
 float face=1.-ss(.105,.81,length(dir.xy));
 float r=sheets(dir.xy+.42,1.);
 return col*(.58+.36*face)+r*vec3(.18,.245,.263);
}
vec3 backdrop(vec3 rd,vec3 ro,vec2 uv){
 vec3 c=beyond(rd,ro);
 vec2 p=toWorld(rd).xy*4.17+toWorld(ro).xy*.69;
 p.x+=scene==0?.052*time:scene==2?.018*time:.27*time;
 float veil=leaves(turn(.31)*(p-vec2(-1.43,.18)),3.25,.044);
 float reed=leaves(turn(-.11)*(p-vec2(.93,.17)),1.77,.023);
 float rail=soft(.069,.028,abs(mod1(p.x-1.52,3.26)));
 c*=1.-.83*sat(.81*veil+.97*reed+.96*rail);
 for(int j=0;j<11;j++){
  vec3 h=h3(float(j)*84.611+6.12);
  float rad=.019+.056*h.z;
  vec2 b=(h.xy-.5)*vec2(2.6,1.1);
  b.x=mod1(b.x-.28*toWorld(ro).x-(scene==1?.21*time:0.),2.1);
  b.y+=.083*sin(beat)*float(scene==1);
  float d=length(uv-b);
  c+=(.052+.41*h.x)*(.23*exp(-8.*d)+soft(rad+.01,rad-.01,d))*mix(flame,honey,h.z);
 }
 c+=sheets(uv,1.23)*vec3(.15,.28,.33);
 return c;
}
float ell(vec2 d,vec2 r){return (length(d/r)-1.)*min(r.x,r.y);}
vec2 plus(vec2 old,float d,float k){return old.x<d?old:vec2(d,k);}
vec2 shape(vec3 p){
 float r=length(p.xz);
 float a=atan(p.x,p.z),y=abs(p.y);
 float groove=cos(28.*a);
 vec2 info=vec2(max(r-.331-.007*groove,abs(y-.768)-.061),2.);
 vec2 xy=vec2(r,y);
 info=plus(info,length(xy-vec2(.346,.736))-.023,1.);
 info=plus(info,length(xy-vec2(.305,.844))-.029,1.);
 info=plus(info,length(xy-vec2(.221,.86))-.043,1.);
 info=plus(info,ell(xy-vec2(.105,.894),vec2(.117,.061)),2.);
 info=plus(info,length(xy-vec2(.083,.942))-.016,1.);
 info=plus(info,ell(xy-vec2(.0,.963),vec2(.067,.071)),3.);
 if(p.y>.82){
  info=plus(info,length(vec2(length(vec2(p.x,p.y-1.099))-.132,p.z))-.018,1.);
  info=plus(info,r-.018,4.);
 }else if(p.y<-.914){
  info=plus(info,max(r-.013, -p.y-1.176),4.);
  info=plus(info,length(xy-vec2(0.,1.117))-.051,3.);
  info=plus(info,length(xy-vec2(.041,1.177))-.012,1.);
  float sv=1.37+.084*sin(49.*a+2.*time);
  info=plus(info,max(max(1.163+p.y,-p.y-sv),r+.26*p.y+.256-.006*cos(53.*a)),5.);
 }
 return info;
}
vec3 rimNormal(vec3 p){
 vec2 e=vec2(.0002,0.);
 return normalize(vec3(shape(p+e.xyy).x-shape(p-e.xyy).x,shape(p+e.yxy).x-shape(p-e.yxy).x,shape(p+e.yyx).x-shape(p-e.yyx).x));
}
vec3 brass(vec3 norm,vec3 v,vec3 p){
 float a=ggx(norm,v,normalize(vec3(.13,.63,.58)),.274);
 float b=ggx(norm,v,normalize(vec3(-.66,.11,.43)),.313);
 float q=ggx(norm,v,normalize(vec3(.477,-.18,.342)),.35);
 vec3 ref=reflect(-v,norm);
 vec3 glow=vec3(1.73,1.12,.426)*(.029+.19*sat(normalize(lightAt-p).y*norm.y)+.096*abs(norm.y)+.074*n(31.*p));
 vec3 outputColor=glow*(.118+.117*lit+.536*lit/(.082+dot(p,p)));
 return outputColor*(.36+.34*n(p*157.)+.27*rough(p*22.))+honey*min(3.1,a+.24*b+.31*q)*(.166+.29*lit)+.132*abs(ref.y)*winter;
}
vec3 flameBack(vec3 p,vec3 v,vec3 outer){
 // march only inside the single central wax cylinder
 float d=(-p.z/v.z);vec3 local=p+v*d;
 vec3 up=normalize(vec3(sin(f*3.11)*.09,.99,.03));
 float g=dot(local-lightAt,up);
 float dx=length(cross(local-lightAt,up));
 float dl=length(local-lightAt);
 vec3 color=outer;
 vec3 a=local-vec3(0.,-.1,0.);
 float h=ss(-.08,.03,a.y);
 float rr=.126+.0021*n2(a.xy*41.);
 float y=-.104+.017*sin(28.*a.x+11.)+.021*sq(sat(a.x/rr));
 if(length(a.xz)<rr&&local.y<y){
  float w=a.x/rr;
  vec3 N=vec3(w,0.,sqrt(sat(1.-w*w)));
  float heat=exp(-sq((a.y-.07)*4.7));
  float glow=.14+.34*lit;
  float gloss=ggx(N,-v,normalize(vec3(.67,.386,.64)),.28);
  float drip=lined(abs(w+.49+.086*cos(6.*a.y))-.127,.067)*ss(-.28,-.17,a.y);
  color=glow*vec3(.748,.417,.198)*(.31+.64*N.z+.03*n(a*134.)+.32*drip)
       +(heat*vec3(1.896,.68,.132)*lit+.13*gloss);
  if(local.y<-.602)color=brass(N,-v,local)*.67;
 }
 if(abs(a.x+.009*sin(a.y*28.))<.0103&&local.y>=y-.005&&local.y<-.009)color=vec3(.02,.006,.002);
 float flameHeight=.163+.02*f;
 float jet=sat(1.-sq((g-.025)/flameHeight));
 float width=.051*pow(jet,.74)*soft(.171,-.073,g);
 float tip=soft(width+.012,width-.004,dx)*ss(-.11,-.065,g)*soft(.206,.157,g);
 float blueEdge=exp(-sq((g+.068)/.028))*soft(.044,.012,dx);
 color+=lit*(.81*flame*exp(-7.93*dl)+.294*honey*exp(-25.*dl));
 color=mix(color,vec3(.47,.653,1.)*1.5,lit*.42*blueEdge);
 color+=lit*tip*(flame*6.177+vec3(1.48,1.22,.477)*exp(-sq(dx*34.)));
 return color;
}
vec4 lattice(vec3 q,vec3 v){
 vec3 N=normalize(q);
 float a=atan(N.x,N.z),h=asin(N.y),dev=abs(h);
 float l=cos(h),s=mod1(a,tau/8.);
 vec2 p=vec2(l*s,h);
 float rib=abs(s)*l;
 float band=abs(dev-.779);
 float A=atan(p.x,p.y);
 float r=length(p);
 float petal=r-.261+.044*cos(6.*A+.47);
 float inner=abs(petal)-.019;
 float sub=abs(abs(mod1(a,tau/8.))-.341)*l;
 float diagon=abs(abs(mod1(a*1.008+h,tau/8.))-.23);
 float dec=abs(dev-1.03-.051*sin(a*24.));
 float f1=lined(min(rib,band),.014);
 float chase=max(lined(abs(rib-.043),.0044)*ss(.346,.616,dev),lined(dec,.008));
 float motif=max(lined(petal,.009),lined(inner,.0043));
 vec2 d=vec2(p.x,abs(h)-.592);
 vec2 g=abs(turn(pi*.25)*d);
 motif=max(motif, lined(max(g.x,g.y)-.099, .011));
 motif=max(motif,lined(abs(band)-.042,.005));
 float crown=lined(diagon,.007)*ss(.884,.947,dev);
 float bead=max(lined(length(d),.035),lined(length(vec2(rib,h)),.054));
 float enamel=lined(band,.029)*(.61+.347*cos(64.*a));
 vec3 metal=brass(normalize(N+vec3(sin(151.*rib)*.336,.44*cos(211.*h),.12)),-v,q);
 vec3 ink=vec3(.027,.011,.008);
 vec3 bronze=mix(metal,ink,.61*f1)+enamel*vec3(.01,.218,.166);
 vec3 mica=vec3(.023,.23,.21)*(.47+1.1*lit)*(.72+.48*sin(a*73.1))+.39*metal;
 return vec4(mix(bronze,mica,bead),sat(max(max(f1,chase),max(motif,crown))+.96*bead+.71*enamel));
}
vec3 globe(vec3 p,vec3 d,vec3 back){
 vec3 N=normalize(p);
 float angle=atan(p.x,p.z);
 float ripple=rough(p*38.);
 vec3 sampleN=normalize(N+.027*vec3(n(p*39.)-.5,n(p*31.)-.5,0.));
 float cosA=sat(-dot(N,d));
 vec3 bounce=reflect(d,sampleN);
 vec3 transmit=refract(d,sampleN,.973);
 float run=-2.*dot(p,transmit);
 vec3 rear=p+transmit*run;
 vec4 old=lattice(rear,-transmit);
 vec3 through=mix(.173*back+.073*flame*lit,beyond(transmit,p),.63);
 through=mix(through,old.rgb*.236,old.a*.747);
 vec3 c=flameBack(p,transmit,through);
 vec4 edge=lattice(p,d);
 float rim=fresnel(-d,sampleN);
 float petal=.61+.18*cos(16.*angle+3.*p.y);
 vec3 tint=mix(vec3(.77,.965,.966),vec3(1.,.742,.48),petal);
 vec3 ref=.112*winter+.33*winter*ss(.14,.38,bounce.y);
 ref+=winter*soft(.055,.026,abs(bounce.y-.454))*(.29+.71*ss(.11,.42,abs(bounce.x)));
 ref+=pow(sat(dot(bounce,normalize(vec3(-.7,.47,.157)))),23.)*vec3(1.21,1.39,1.43);
 ref+=pow(sat(dot(bounce,normalize(vec3(.81,.29,.75)))),125.)*2.26*honey;
 ref+=pow(sat(dot(bounce,normalize(vec3(-.42,-.22,-.6)))),43.)*1.22*flame;
 c=c*tint*(.814+.263*ripple)+.032*flame*lit;
 c=mix(c,ref,.037+.946*rim)+.119*ref;
 c+=.18*honey*lit*(.1+.37*smoothstep(.53,.8,-p.y));
 if(scene>0){
  vec2 uv=vec2(angle*27.,asin(N.y)*15.13);
  uv.y+=.836*time;
  vec3 seed=h3(dot(floor(uv),vec2(3.28,5.78)));
  vec2 dr=(fract(uv)-.223-seed.xy*.554)*vec2(1.,1.45);
  float rho=length(dr);
  float amount=ss(.79,1.,seed.z);
  c*=1.-.34*soft(.146,.058,rho)*amount;
  c+=winter*soft(.11,.045,length(dr-vec2(-.023,-.072)))*amount;
 }
 return mix(c,edge.rgb,edge.a);
}
vec3 sceneLight(vec2 uv){
 float walk=float(scene==1);
 float stepTime=time*5.14;
 float arc=.092*sin(stepTime)+.024*sin(.5*stepTime);
 beat=stepTime;
 float k=soft(-.08,1.08,u);
 float tilt=walk*arc+.028*sin(time);
 roll=turn(tilt);
 swivel=turn(scene==0?.213+.48*k:.27+.284*sin(time*2.21)+.052*cos(beat));
 f=.912+.162*n2(vec2(time*7.,.3))+.081*n2(vec2(1.4,time*13.))+.075*sin(time*12.35);
 lit=f*(scene==0?ss(.141,.214,u):scene==2?0.:.97);
 lightAt=vec3(.016*cos(time*2.7),.064+.021*f,0.);
 vec3 origin=vec3(scene==0?-.94+1.359*k:1.11-.313*k, .17-.276*k,scene==0?4.71-1.34*k:3.84+2.15*k);
 vec3 aimAt=vec3(scene==0?.45-.51*k:.069+1.11*k,0.,0.);
 aimAt.xy+=walk*vec2(arc*1.023,.05*cos(beat*2.));
 if(scene==2){origin=vec3(.142-.118*k,0.,3.4);aimAt=vec3(.611-.951*k,.111*k,0.);}
 vec3 ro=fromWorld(origin),rd=fromWorld(aim(origin,aimAt)*normalize(vec3(uv,1.713)));
 vec3 c=backdrop(rd,ro,uv);
 if(scene==2)return c*(.722+.36*cos(1.28*u))+sheets(uv*.73,1.08)*winter*.314;
 float R=.801;
 float b=dot(rd,ro);
 float delta=b*b-dot(ro,ro)+R*R;
 float hit=18.;
 if(delta>=0.){
  hit=-b-sqrt(delta);
  vec3 q=ro+rd*hit;
  c=globe(q,rd,c);
 }
 float t=length(ro)-1.64;
 for(int i=0;i<46;i++){
  vec3 p=ro+rd*t;
  if(t>=hit||t>length(ro)+1.31)break;
  vec2 h=shape(p);
  if(h.x<.00086){
   hit=t;vec3 normal=rimNormal(p);
   c=brass(normal,-rd,p);
   if(h.y>1.5&&h.y<2.5)c=vec3(.157,.021, .011)*(.153+.34*abs(normal.x)+.32*n(p*67.))+.24*c;
   if(h.y>2.5&&h.y<3.5)c=vec3(.013,.213,.16)*(.4+sat(normal.x+.6))+.22*c;
   if(h.y>3.5)c=vec3(.282,.028,.009)*(.56+.39*cos(atan(p.z,p.x)*53.)+.18*sat(normal.z))+.077*c;
   break;
  }
  t+=max(.00043,.864*h.x);
 }
 vec3 q=ro-lightAt;
 float prox=length(cross(q,rd));
 c+=lit*(.172*exp(-2.47*prox)+.108*exp(-10.*abs(prox-.752)))*flame;
 if(scene==1)c+=sheets(uv,1.37)*(winter*.131+.18*flame*exp(-2.4*prox));
 return c;
}

