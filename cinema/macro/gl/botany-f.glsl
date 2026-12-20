in vec2 vUV;
in vec3 wPos;
flat in vec4 dye;
flat in vec3 args;
uniform sampler2D titleInk;
vec3 wing(vec2 q,vec3 base){
 float r=q.x;
 vec2 uv=vec2(r,(q.y-.5)*1.91);
 float stripe=sin(12.2*atan(uv.y,uv.x+.08)+.76*r)+.078*sin(16.*r);
 float ribs=soft(.082,.012,abs(stripe))*.713;
 float top=abs(uv.y);
 float outer=max(r,top);
 vec3 b=mix(vec3(.11,.281,.239),base,ss(-.073,.267,r));
 b+=vec3(.13,.143,.092)*smoothstep(.17,.57,top);
 float spots=ss(.696,.755,outer+.017*stripe)*soft(.92,.848,outer)*soft(-.497,-.891,stripe)*ss(.33,.4,r);
 b=mix(b,vec3(.015,.033,.034),max(ribs,ss(.742,.926,outer+.051*sin(17.*uv.y+3.*r))));
 b=mix(b,vec3(.842,.932,.719),spots);
 float eye=length((uv-vec2(.695,.134))*vec2(1.,.44));
 b=mix(b,vec3(.042,.176,.156),soft(.126,.083,eye));
 b=mix(b,vec3(.96,.641,.109),soft(.085,.057,eye));
 b=mix(b,vec3(.012,.033,.056),soft(.05,.041,eye));
 return b;
}
float splash(vec2 q,vec2 a,vec2 b,float sizeA,float sizeB){
 vec2 d=b-a;
 float v=sat(dot(q-a,d)/max(.00001,dot(d,d)));
 float dist=length(a+d*v-q);
 float edge=mix(sizeA,sizeB,v);
 return soft(edge+.0026,edge-.001,dist);
}
vec3 inkleaf(vec2 p,vec3 paper){
 if(abs(p.x-.5)>.433||abs(p.y-.5)>.392)return paper;
 float e=fbm(vec3(118.*p,5.371));
 vec2 uv=p+.0032*vec2(e,n2(128.*p));
 vec3 ink=vec3(.042,.031,.023)*(.46+.89*e);
 float wash=0.;vec3 col=paper;
 vec2 foot=vec2(.069,.762);
 for(int i=0;i<6;i++){
  float q=float(i)+1.;
  vec2 t=foot+vec2(.111+.062*sin(3.17*q),-.058-.043*cos(q*2.41));
  wash=max(wash,splash(uv,foot,t,.018-.002*q,.015-.002*q));
  vec2 twig=t;
  vec2 h=h3(q*71.+.1).xy;
  vec2 bud=twig+vec2(.07*(h.x-.34),-.13-.139*h.y);
  if(i%2==1)bud=twig+vec2(.131,-.019+.198*h.x);
  wash=max(wash,splash(uv,twig,bud,.0063,.0013));
  for(int j=0;j<3;j++){
   float f=float(j);vec2 z=mix(twig,bud,.64+.133*f);
   z.x+=.027*cos(f*3.18+q);
   float r=length((uv-z)*vec2(1.,1.24));
   float a=atan(uv.y-z.y,uv.x-z.x);
   float radius=(.021+.006*cos(5.*a+q))*(.91+.17*f);
   float shape=soft(radius+.003,radius-.002,r);
   vec3 pink=mix(vec3(.274,.038,.021),vec3(.834,.342,.257),ss(.0,radius,r));
   col=mix(col,pink,shape*(.764+.223*e));
  }
  foot=t;
 }
 col=mix(col,ink,wash*(.578+.351*e));
 float seal=max(abs(uv.x-.75),abs((uv.y-.766)*1.26));
 float stamp=max(soft(.0031,.0014,abs(seal-.038)),soft(.033,.028,seal)*ss(.42,.56,e));
 return mix(col,vec3(.404,.019,.013),.912*stamp);
}
void main(){
 vec3 p=wPos;vec2 uv=vUV;
 float a=uv.x*2.-1.,b=uv.y;
 int k=int(args.x);
 float seed=dye.w;
 vec3 d=dye.xyz;
 vec3 eye,look;float f,stop;pose(eye,look,f,stop);
 vec3 V=normalize(eye-p);
 vec3 N=normalize(cross(dFdx(p),dFdy(p)));
 if(dot(N,V)<0.)N=-N;
 float roughness=.53,translucence=.024;
 vec3 shine=vec3(.027);
 float fleck=textureLod(noise2,uv*vec2(.259,.39)+seed,1.).r;
 if(k==0){
  float rib=mix(.906,1.,ss(.008,.045,abs(sin(17.421*a+4.2*b*b))));
  float blush=.27*ss(.407,1.,b)+.243*abs(a)+.107*fleck;
  d=mix(d,mix(vec3(1.21,.863,.736),d,1.-ss(.022,.4,d.g)),blush);
  d*=rib*mix(vec3(.893,.192,.124),vec3(.951,.937,.925),ss(-.042,.459,b))*(.819+.26*fleck);
  translucence=.74;roughness=.491;shine=vec3(.021);
 }else if(k==1){
  d*=.73+.43*b+.164*sin(21.*b-3.6*abs(a))+.21*fleck;
  d=mix(d,d*2.2,soft(.056,.019,abs(a)));
  roughness=.421;translucence=.496;
 }else if(k==2){
  d*=.344+rough(vec3(41.56*a,6.432*b,seed*19.))*1.061;
  if(args.z>.5)shine+=vec3(.112);
 }else if(k==5){
  float weave=.89+.055*cos(a*42.)+.073*sin(b*170.)+.06*fleck;
  d*=weave;shine=vec3(.13,.094,.061);
  if(abs(a)>.87 || b>.97)d=vec3(.925,.472,.086)*weave;
  translucence=.31;
 }else if(k==6||k==7){
  d=wing(uv,d)*(.856+.249*fleck);translucence=.831;
 }else if(k==9){
  float fibers=.883+.143*fleck+.094*sin(315.*uv.y);
  if(args.y>1.)fibers+=.096*sin(517.*uv.x)+.032*sin(579.*uv.y);
  d*=fibers;
  if(args.y<-.5){
   if(args.y<-1.5)d=inkleaf(uv,d);
   float spine=args.y<-1.5?1.-uv.x:uv.x;
   d*=.57+.361*ss(.0,.101,spine)+.105*n2(uv*123.)+.147*exp(-41.*abs(spine-.081));
  }
 }else if(k==10){
  float lev=max(0.,log2(max(length(dFdx(uv)),length(dFdy(uv)))*610.));
  float ink=textureLod(titleInk,vec2((uv.x+args.y)*.5,b),lev).r;
  if(ink<.065)discard;
  d=vec3(.012,.006,.003)+vec3(.071,.025,.017)*(1.-ink);
 }else if(k==11){
  shine=vec3(.434,.382,.348);roughness=.329;
  d*=.89+.37*rough(vec3(54.*uv,21.));
 }else if(k==12){
  float border=abs(b-.72);
  float stitch=cos(28.*tau*uv.x+9.*b);
  d*=.78+.237*fleck;
  if(border<.058 || abs(b-.302)<.014)d=mix(vec3(.473,.081,.025),vec3(.936,.478,.083),sat(stitch));
  float flower=abs(length(vec2(fract(7.*uv.x)-.5,4.*(b-.508)))-.263-.036*sin(6.4*stitch));
  if(flower<.034)d=vec3(.967,.813,.452);
  shine=vec3(.141,.083,.051);translucence=.19;
 }
 float exposure=canopy(p);
 float power=lightTest(p,.00062)*(.264+.736*exposure);
 float vn=sat(dot(N,V));
 float nl=dot(N,sun);
 float direct=sat(nl);
 float back=sat(-nl);
 vec3 skylight=mix(vec3(.233,.169,.113),vec3(.322,.394,.444),.51+.49*N.y);
 vec3 C=d*skylight*(.84+.35*translucence);
 C+=ivoryLight*power*(d*(1.16*direct+1.47*translucence*back)+shine*ggx(N,V,sun,roughness));
 C+=d*translucence*vec3(.254,.206,.125)*(.377+exposure);
 C+=fresnel(V,N)*(.04+translucence*.022)*vec3(1.,.978,.938);
 if(k==10)C=d*1.17;
 C*=.691+.309*ss(-.03,.21,p.y);
 float haze=ss(1.83,6.41,length(eye-p));
 color=vec4(mix(C,vec3(.276,.357,.268),haze),1.);
}
