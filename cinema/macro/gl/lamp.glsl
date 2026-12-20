
// Three cuts of the same chamber. A flame, its extinction, and moonlight on the wall.
float pulse;
vec3 wick;
float factor;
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
float shadow(vec2 p){
 vec2 offset=vec2(time*.016,.094*sin(time*.436));
 float a=leaves(turn(-.174)*(p-vec2(-1.13,.341)+offset),.533,.025);
 float b=leaves(turn(.371)*(p-vec2(1.39,.097)+offset*.72),1.347,.061);
 return sat(.952*a+.91*b);
}
vec3 wall(vec3 p){
 float weather=fbm(p*vec3(3.73,1.91,5.));
 float grit=n(p*229.);
 float fres=fbm(p*vec3(53.,79.,69.));
 vec3 coat=vec3(.133,.213,.292)*(.369+.414*weather+.217*fres+.156*grit);
 vec2 mid=p.xy-vec2(.247-.41*u,.271+.183*u);
 float moon=soft(1.117,.924,length(mid));
 coat*=.236+1.789*moon;
 float sliver=exp(-abs(length(mid)-.984)*33.);
 coat+=vec3(.041,.062,.051)*sliver;
 float shade=shadow(p.xy);
 coat*=1.-.915*shade;
 vec2 frame=abs(p.xy)-vec2(2.78,1.84);
 if(max(frame.x,frame.y)>.0)coat=vec3(.029,.013,.01)*(.729+.27*grit);
 // Out-of-focus branch in the foreground.
 float bamboo=leaves(turn(.457)*(p.xy+vec2(1.834+.137*u,.196)),3.47,.096);
 return mix(coat,vec3(.006,.013,.017),bamboo*.88);
}
float ellipse(vec3 p,vec3 s){return (length(p/s)-1.)*min(s.x,min(s.y,s.z));}
float dish(vec3 p,float r,float t){return length(vec2(length(p.xz)-r,p.y))-t;}
float cylinder(vec3 p,float h,float r){
 vec2 d=vec2(length(p.xz)-r,abs(p.y)-h);
 return min(max(d.x,d.y),0.)+length(max(d,vec2(.0)));
}
vec2 geom(vec3 p){
 vec3 q=p-wick;
 vec2 hit=vec2(cylinder(q+vec3(.0,.47,.0),.436,.153),1.);
 float radius=length(q.xz);
 float wax=hit.x;
 if(q.y>-.62&&radius<.253){
  float top=cylinder(q+vec3(.0,.26,.0),.232,.158);
  top=max(top,-ellipse(q-vec3(.0,-.009,.0),vec3(.131,.061,.131)));
  for(int i=0;i<7;i++){
   float th=float(i)*2.3995+.218;
   vec3 h=h3(1.083*float(i)+3.813);
   vec3 offset=q+vec3(-.143*sin(th),.17-.063*h.y,-.143*cos(th));
   float k=.074+.075*h.x;
   float d=ellipse(offset,vec3(.033,k,.029));
   top=min(top,d);
  }
  wax=min(wax,top);
  wax=max(wax,-ellipse(q-vec3(.0,.001,.0),vec3(.114,.056,.114)));
  hit=vec2(wax,1.);
 }
 vec3 tip=q;
 tip.x+=.031*ss(.016,.093,q.y);
 float wickD=cylinder(tip-vec3(0.,.029,0.),.096,.0109);
 if(wickD<hit.x)hit=vec2(wickD,3.);
 float metal=cylinder(q+vec3(.0,.924,.0),.083,.212);
 metal=min(metal,dish(q+vec3(.0,.864,.0),.207,.021));
 metal=min(metal,dish(q+vec3(.0,.944,.0),.191,.044));
 metal=min(metal,dish(q+vec3(.0,.974,.0),.423,.026));
 metal=min(metal,cylinder(q+vec3(.0,1.027,.0),.035,.451));
 metal=min(metal,cylinder(q+vec3(.0,1.34,.0),.306,.091));
 metal=min(metal,ellipse(q+vec3(.0,1.247,.0),vec3(.174,.181,.174)));
 metal=min(metal,dish(q+vec3(.0,1.37,.0),.103,.026));
 if(metal<hit.x)hit=vec2(metal,2.);
 return hit;
}
vec3 outerNormal(vec3 p){
 vec2 e=vec2(.001,-.001);
 return normalize(e.xyy*geom(p+e.xyy).x+e.yyx*geom(p+e.yyx).x+e.yxy*geom(p+e.yxy).x+e.xxx*geom(p+e.xxx).x);
}
vec3 shade(vec3 p,float id,vec3 V){
 vec3 q=p-wick;
 vec3 N=outerNormal(p);
 vec3 back=normalize(vec3(.41,.27,-1.61)),light=normalize(vec3(-.2,.781,.593));
 vec3 toFlame=vec3(-.031,.207,.048)-q;
 vec3 F=normalize(toFlame);
 float rim=pow(1.-sat(dot(N,V)),2.);
 float softGlow=1./(.067+dot(toFlame,toFlame));
 float hue=fbm(p*17.);
 float f=factor*pulse;
 float fill=sat(dot(back,N))+.083;
 vec3 c;
 if(id<1.5){
  vec3 pigment=scene==3?vec3(.284,.012,.007):vec3(.58,.438,.267);
  vec3 diffuse=pigment*(.109+.042*hue)*vec3(.44,.728,1.)*(.61+fill);
  c=diffuse+pigment*f*(.352+.12*sat(dot(N,light))+.094*hue)*vec3(1.,.647,.292);
  c+=f*vec3(.997,.339,.076)*(scene==3?.24:.68)*softGlow*(.069+.064*sat(dot(N,F)));
  c+=rim*vec3(.34,.536,.642)*.313*fill;
  c+=vec3(1.,.727,.414)*f*.051*ggx(N,V,F,.36);
 }else if(id<2.5){
  vec3 R=reflect(-V,N);
  float wear=.78*fbm(q*5.)+.22*fbm(q*41.);
  vec3 metal=mix(vec3(.046,.059,.031),vec3(.368,.183,.037),ss(.198,.684,wear));
  float pour=pow(sat(dot(R,F)),16.)*6.81;
  float bright=exp(-13.*abs(R.x-.094));
  c=metal*((.061+.22*fill)+f*(.176+pour+.67*bright+.436*max(.0,N.y)));
  c+=vec3(.317,.536,.711)*rim*.137+vec3(.018,.039,.058)*ggx(N,V,back,.24);
  c+=f*vec3(.917,.64,.336)*ggx(N,V,F,.246)*.283;
 }else{
  c=vec3(.014,.006,.005)+vec3(1.716,.32,.019)*ss(.058,.13,q.y)*max(f,soft(.33,.197,u));
 }
 return c;
}

vec3 baseLight(vec3 rd){
 float fog=fbm(rd*vec3(8.,5.,2.)+.1);
 vec3 c=mix(vec3(.0024,.0046,.0097),vec3(.023,.047,.084),fog);
 vec2 p=rd.xy*4.269;
 // Receding mullions and the reflection of a dim moon beyond the paper.
 float moon=soft(.411,.286,length(p-vec2(scene==3?.893:.841,scene==3?.318:.399)));
 vec2 frame=abs(fract(p*vec2(1.534,1.08)+vec2(.157,.016))-.5);
 float bar=ss(.027,.137,frame.x)*ss(.014,.092,frame.y);
 c+=vec3(.126,.193,.244)*moon;
 c*=.147+.821*bar;
 c+=factor*vec3(.073,.026,.011)*fog;
 if(scene==3)c+=vec3(.156,.013,.006)*(.6+.42*cos(8.*p.x+fog*4.));
 return c;
}
vec3 flare(vec3 ro,vec3 rd,float endT,vec3 c){
 vec3 q=ro-wick;
 float reach=-q.z/rd.z;
 vec3 p=q+rd*reach;
 float f=factor*pulse;
 float fade=scene==1?ss(.161,.239,u):.0;
 float bend=sin(.451+time*7.221)*.013;
 bend+=.039*sin(time*3.149)+.018*sin(time*5.011);
 bend+=.271*fade*soft(.324,.213,u);
 float x=p.x+.026-bend*ss(.054,.51,p.y);
 float lengthY=(p.y-.046)/(.353+.055*pulse);
 float heat=soft(1.28,.0,abs(lengthY-.427)*1.6);
 float base=soft(1.18,.004,length(vec2(x,p.y-.208)));
 float shine=f*(.079*base+.227*pow(base,6.));
 vec3 gloss=vec3(1.47,.458,.106)*shine;
 if(abs(x)>.39&&fade<.01)return c+gloss;
 float life=ss(.0,.13,factor);
 if(scene==1&&p.y>.056&&fade>.049){
  float t=ss(.181,.217,u);
  float y=p.y-.072;
  float b=.173*sin(3.9*y-time*.943)+.09*cos(6.43*y-time*1.264);
  float w=p.x+.017-y*(.24+b)+.042*sin(14.*y-2.71*time)*ss(.05,.4,y);
  float curl=fbm(vec3(8.*p.x,5.27*y-2.31*time,4.21));
  float width=.012+.137*y;
  float haze=exp(-sq((w+.277*(curl-.533)*ss(.036,.327,y))/width));
  haze*=ss(.048,.14,y)*soft(1.243,.28,y)*t*soft(.881,.271,u)*ss(.23,.58,curl);
  c=mix(c,vec3(.236,.301,.348),sat(haze*.568));
 }
 if(factor<.001)return c;
 float h=lengthY/max(.063,sqrt(life));
 float radius=.068*pow(sat(.53+.59*sin(pi*(h+.213))),1.257)*ss(-.007,.129,h);
 radius+=.004*sin(21.*h+time*9.)*heat;
 radius=max(.0,radius*(1.-.67*ss(.201,.997,h)));
 float zz=max(.0,reach-endT);
 float r=length(vec2(x,zz));
 float m=soft(radius+.009,radius-.004,r)*ss(.014,.101,h)*soft(1.029,.967,h);
 vec3 blue=vec3(.036,.276,1.27);
 vec3 top=mix(vec3(1.68,.363,.021),vec3(9.73,4.412,.763),soft(.067,.0,r)*soft(.98,.59,h));
 vec3 palette=mix(blue,top,ss(.067,.193,h));
 c=mix(c,palette,m*sat(f*1.8));
 c+=vec3(1.31,.428,.028)*f*exp(-34.*r)*heat*.571;
 return c+gloss;
}
vec3 sceneLight(vec2 uv){
 float k=ss(.0,1.,u);
 if(scene==2){
  vec3 ro=vec3(-.846+.611*k,-.11+.22*u,4.274-.62*u);
  vec3 dir=aim(ro,vec3(.136*k,.062,.0))*normalize(vec3(uv,1.721));
  vec3 p=ro-dir*ro.z/dir.z;
  return wall(p)+motes(ro,dir,vec3(.0,.0,.62),.713,.283,6.);
 }
 pulse=.861+.217*n(vec3(13.,time*4.35,5.))+.117*n(vec3(14.,time*11.,6.));
 wick=vec3(.0,.271,.0);
 factor=scene==1?soft(.188,.148,u):1.;
 vec3 camera=vec3(scene==3?-.87+1.003*k:.61-.942*k,.47+.411*k,scene==1?2.98+.659*u:3.974-.618*u);
 vec3 at=vec3(scene==3?-.446+.894*k:.264-.467*k,scene==1?.357-.146*k:.0,.0);
 vec3 dir=aim(camera,at)*normalize(vec3(uv,1.63+.171*k));
 vec3 c=baseLight(dir);
 float t=18.;
 float entry=-(camera.z-.53)/dir.z;
 for(int j=0;j<96;j++){
  vec3 p=camera+dir*entry;
  if(p.z<-.481||p.y< -1.339||p.y>.48)break;
  vec2 d=geom(p);
  if(d.x<.00069){
   t=entry;c=shade(p,d.y,-dir);break;
  }
  entry+=max(.00041,.836*d.x);
 }
 c=flare(camera,dir,t,c);
 c+=motes(camera,dir,wick,.378,.311,t);
 return c;
}

