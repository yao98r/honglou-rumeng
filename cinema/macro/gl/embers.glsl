
// Celadon hem from ch. XXXIV and the loose manuscript meet the same charcoal tray.
// Z is up here. Curl, charring and ash follow a moving reaction front on each sheet.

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
 float fold=.067*exp(-6.6*k)*cos(k*44.-1.);
 float bow=p.x+.058*sin(3.91*p.y);
 fold+=.041*exp(-36.*abs(bow+.73))-.017*exp(-31.*abs(bow+.792));
 fold+=.029*exp(-38.*abs(p.y-.37+.012*p.x))+.031*exp(-21.*abs(p.x-.418));
 float amp=.007+.064*ss(.634,1.096,max(abs(p.x),abs(p.y)));
 float flutter=.67*sin(12.39*p.x+6.774*p.y+t*1.67)+.41*cos(15.33*p.y+t*1.569);
 return .13+fold+amp*(.46+.49*flutter)+.008*fbm(vec3(p*21.,8.))+rise*.068*(p.x+.281);
}

vec3 ro,rd,lit;
float nearest,elapsed,clockwise;
mat2 foldRot[2];
vec3 air[2];
float lift[2],burn[2];
vec2 sizeSheet[2];
float flicker;
vec3 plane(float z){return ro+rd*((z-ro.z)/rd.z);}
float lightFrom(float k){return .873+.247*n(vec3(k,2.37*time,7.64))+.104*n(vec3(k,11.*time,3.12));}
float edge(vec2 p,vec2 d){vec2 a=abs(p)-d;return min(max(a.x,a.y),.0)+length(max(a,.0));}
float scorch(vec2 p,int layer){
 vec2 center=layer==0?vec2(-.65,-.56):vec2(.39,-.643);
 float path=length((p-center)*vec2(.83,.971));
 float seed=layer==0?2.43:19.72;
 float rough=fbm(vec3(p*5.99,seed))-.5;
 float ripple=.482*rough+.052*n(vec3(29.14*p,seed))+.079*sin(p.x*5.+p.y*7.46+seed);
 float reach=min(path,length(p-vec2(.94,.3))+.866);
 return reach+ripple-burn[layer];
}
vec2 uvPaper(vec3 p,int i){return foldRot[i]*(p.xy-air[i].xy);}
float height(vec2 p,int i,float d){
 float w=lift[i];
 float top=air[i].z;
 float c=ss(.416,.979,abs(p.x));
 float x=length(p);
 float sag=soft(1.03,.31,x);
 float flutter=.047*sin(p.x*3.61+.21+time*1.46)+.057*cos(3.9*p.y+.924*time);
 float mid=1.-ss(-.21,.481,d);
 float curl=ss(-.11,.07,d)*soft(.32,.0,d);
 if(i==0){
  float folds=silkWaves(p*1.42,.427*time,.0)-.163;
  top+=folds*.68+.078*ss(.602,1.091,x)+.028*sin(6.*p.y+2.7*p.x);
  top+=w*(flutter-.116*sag+.231*p.x-.132*p.y);
 }else{
  top+=.024*exp(-78.*abs(p.x+.08))+.047*sin(2.73*p.x+.16*p.y);
  top+=w*(.294*p.y-.184*p.x-.071*sag);
 }
 top+=curl*(.067+.11*sin(11.2*p.x+.4*time))*(1.-w);
 top+=mid*.057*c-.101*soft(-.03,-.279,d);
 return top;
}
vec3 metal(vec3 p,vec3 N,float radius){
 vec3 eye=-rd;
 vec3 warm=normalize(vec3(.93,-.327,.493));
 vec3 flare=normalize(vec3(-.24,.437,.496));
 float v=atan(p.y,p.x);
 float patina=fbm(vec3(cos(v)*6.71,sin(v)*5.4,8.64*p.z))+.117*n(p*96.);
 vec3 bronze=mix(vec3(.031,.049,.038),vec3(.259,.102,.024),ss(.22,.742,patina));
 float edge=ss(1.144,1.273,radius);
 float stipple=sin(377.*v)*sin(135.*radius);
 float line=exp(-84.*abs(radius-1.212));
 float curl=exp(-71.*abs(radius-1.281-.026*cos(v*36.)));
 float bead=exp(-148.*abs(radius-1.322));
 float groove=exp(-87.*abs(radius-1.257));
 float gilt=ss(.27,.73,curl+.66*line+.65*bead);
 bronze=mix(bronze,vec3(.512,.294,.084),gilt);
 vec3 reflection=reflect(rd,N);
 float core=soft(1.412,.56,radius);
 float shine=ggx(N,eye,flare,.323);
 shine+=ggx(N,eye,warm,.224);
 vec3 outLight=vec3(.314,.26,.239)*(.719+.099*stipple);
 outLight+=flicker*vec3(.997,.47,.137)*(1.043*core+.94*sat(dot(N,flare))+.028*shine);
 outLight+=vec3(.26,.366,.579)*ss(.216,.98,N.z);
 vec3 color=outLight*bronze*(1.-.54*groove);
 color+=vec3(.253,.091,.026)*exp(-32.*abs(reflection.x-.86))*ss(.16,.71,reflection.y);
 color+=vec3(.121,.043,.012)*exp(-121.*abs(radius-1.356));
 return color;
}
vec3 coals(vec3 p){
 float d=length(p.xy);
 vec2 grid=p.xy*vec2(3.726,5.22);
 grid+=.148*vec2(sin(p.y*7.82),cos(p.x*11.1))+.313*(vec2(fbm(p*14.11),fbm(p*18.99))-.5);
 vec2 id=floor(grid),uv=fract(grid)-.5;
 float best=4.,second=4.,seed=.0;
 for(int i=-1;i<2;i++)for(int j=-1;j<2;j++){
  vec2 cell=vec2(float(i),float(j));
  vec3 h=h3(hash31(vec3(id+cell,7.61))*164.);
  float value=length(uv-cell+.642*(h.xy-.5));
  if(value<best){second=best;best=value;seed=h.z;}
  else second=min(second,value);
 }
 float cracks=exp(-23.*abs(second-best));
 float n0=fbm(p*vec3(8.9,8.2,3.17));
 float ash=fbm(p*vec3(133.,103.,67.));
 float heat=ss(.071,.879,n0+.307*sin(time*2.41+seed*6.411)+.221*seed);
 float lava=(cracks*.917+.414*heat*pow(best,2.12))*(.117+1.387*heat)*(.16+1.382*n0)+.008;
 vec3 charred=mix(vec3(.011,.004,.002),vec3(.154,.118,.092),ss(.37,.781,ash)*soft(.82,.31,heat));
 charred*=.72+.53*ash;
 vec3 fill=charred+flicker*vec3(.926,.087,.004)*lava;
 fill+=vec3(.971,.291,.052)*ss(.496,1.662,lava);
 float ashFall=ss(4.317,8.071,elapsed);
 float drift=fbm(p*vec3(5.838,7.14,1.64)+7.13);
 float charMask=ss(.371,.657,drift+.357*(ash-.5))*soft(.97,.49,d);
 fill=mix(fill,vec3(.161,.106,.079)*(.13+.87*ash),ashFall*charMask);
 return fill*(.46+.54*soft(1.174,.86,d));
}
void brass(){
 // Broad circular tub with a cold bronze lip and several deep grooves.
 vec3 p=plane(.0);
 float r=length(p.xy);
 float satin=fbm(p*vec3(3.,8.,2.));
 lit=vec3(.092,.021,.012)*(.266+.612*satin)*(.74+.29*sin(p.y*128.+satin));
 lit*=.32+.68*ss(1.361,1.721,length(p.xy-vec2(.126,.123)));
 nearest=-ro.z/rd.z;
 if(r<1.163){
  vec3 h=p;
  for(int i=0;i<3;i++)h=plane(.042+.113*fbm(h*vec3(5.29,5.7,4.3)));
  nearest=(h.z-ro.z)/rd.z;
  lit=coals(h);
 }
 // Inner and outer walls, solved analytically even at a grazing camera angle.
 for(int j=0;j<2;j++){
  float radius=j==0?1.354:1.16;
  float a=dot(rd.xy,rd.xy),b=dot(ro.xy,rd.xy),c=dot(ro.xy,ro.xy)-radius*radius;
  float disc=b*b-a*c;
  if(disc<.0)continue;
  float t=(-b+(j==0?-1.:1.)*sqrt(disc))/a;
  vec3 pt=ro+t*rd;
  if(t<.0||t>=nearest||pt.z>.326||pt.z<.0)continue;
  vec3 N=normalize(vec3(pt.xy*(j==0?1.:-1.),.041*sin(51.*pt.z)));
  nearest=t;
  lit=metal(pt,N,radius)*(j==0?.72:1.01);
  if(j==1)lit+=vec3(.917,.137,.017)*soft(.273,.0,pt.z)*flicker;
 }
 p=plane(.326);r=length(p.xy);
 vec3 N=vec3(0.,0.,1.);
 if(r>=1.16&&r<=1.354){
  float d=.056*sin(138.*r)+.341*cos(64.*r);
  N=normalize(vec3(p.xy*d,1.));
  nearest=(p.z-ro.z)/rd.z;
  lit=metal(p,N,r);
 }
}

void sheet(int layer){
 if(air[layer].z>3.52)return;
 float lo=air[layer].z-.607,hi=air[layer].z+.608;
 vec3 p;
 vec2 uv;
 float d=.0;
 for(int i=0;i<13;i++){
  float z=.5*(lo+hi);
  p=plane(z);
  uv=clamp(uvPaper(p,layer),-sizeSheet[layer],sizeSheet[layer]);
  d=scorch(uv,layer);
  float h=height(uv,layer,d);
  if(z>h)hi=z;else lo=z;
 }
 uv=uvPaper(p,layer);
 d=scorch(uv,layer);
 float t=(p.z-ro.z)/rd.z;
 if(t>nearest||t<.012||d<-.046)return;
 vec2 ext=sizeSheet[layer];
 float edgeD=edge(uv,ext);
 if(edgeD>.004*sin(11.21*uv.x+5.*uv.y))return;
 // The object corners fully enter the basin before the edge burns away.
 if(p.z<.334&&length(p.xy)>1.239)return;
 vec2 e=vec2(.0047,0.);
 float ax=height(uv+e.xy,layer,scorch(uv+e.xy,layer))-height(uv-e.xy,layer,scorch(uv-e.xy,layer));
 float ay=height(uv+e.yx,layer,scorch(uv+e.yx,layer))-height(uv-e.yx,layer,scorch(uv-e.yx,layer));
 vec3 N=normalize(vec3(transpose(foldRot[layer])*vec2(-ax,-ay),.0094));
 float hair=fbm(p*141.);
 float glow=exp(-abs(d)*16.);
 float edgeHeat=exp(-53.*abs(d-.0125));
 float lamp=flicker*(.613+.419*sat(dot(N,normalize(vec3(-.374,-.17,.546)))));
 vec3 base;
 if(layer==0){
  base=silkThread(uv*1.569,ext*1.569,9,.987,.47,1.316);
 }else{
  float idx=imprint(11,uv/.971,1.319);
  base=vec3(.781,.616,.394)*(.737+.437*hair);
  base*=1.-.42*exp(-abs(uv.x+.08)*98.);
  float frame=abs(edgeD+.041);
  base=mix(base,vec3(.163,.054,.026),.644*soft(.006,.002,frame));
  base=mix(base,vec3(.014,.008,.004)*(.839+.216*hair),sat(idx*1.337));
 }
 float hot=soft(.168,.06,d+hair*.038);
 float charredAmount=soft(.087,.013,d);
 vec3 light=mix(vec3(.137,.159,.177),vec3(.851,.433,.172),lamp);
 vec3 c=base*light*mix(vec3(1.),vec3(.337,.137,.043),hot);
 c=mix(c,vec3(.042,.011,.004)*(.311+2.331*hair),charredAmount);
 c+=flicker*vec3(1.286,.201,.017)*glow*(.473+.819*hair);
 c+=vec3(1.827,1.031,.102)*edgeHeat*(.186+.816*hair);
 c+=base*vec3(.491,.092,.018)*soft(.31,.0,-edgeD)*soft(.737,.31,p.z);
 nearest=t;lit=c;
}
float fire(vec3 p){
 vec3 q=p+vec3(.024*sin(2.316*time)+.093*p.z,.008*cos(3.31*time),-.224);
 float r=length(q.xy);
 vec3 gas=q*vec3(4.4,3.7,2.53)-vec3(.273*time,.234*time,2.633*time);
 float w=n(gas*.783);
 float i=fbm(gas+1.314*w);
 float element=soft(1.148,.991,r);
 float top=element*(.248+.241*w);
 float field=i+.117*n(2.81*gas+3.9*i)-.52;
 float action=ss(.256,1.287,elapsed)*soft(7.131,3.726,elapsed);
 float d=4.;
 for(int j=0;j<2;j++){
  if(air[j].z>1.)continue;
  vec2 uv=uvPaper(vec3(q.xy,.0),j);
  float edgeD=edge(uv,sizeSheet[j]);
  float nearBand=abs(scorch(uv,j));
  float along=max(nearBand,edgeD+.177);
  d=min(d,min(max(edgeD,nearBand),along));
 }
 float edgeFire=exp(-4.7*d);
 top+=action*(.377*edgeFire+.476*field+.22)*element;
 float h=ss(.0,.117,p.z)*soft(top+.471+field*.491,.174,q.z);
 float m=(.91*h+field*.987+.073*edgeFire)*element;
 return ss(.924,1.361,m)*h*(.253+.743*action);
}
vec3 volume(vec3 color){
 float nearT=max(.01,(1.731-ro.z)/rd.z);
 float farT=min(nearest,(.075-ro.z)/rd.z);
 float wind=ss(.36,4.27,elapsed);
 float stride=max(.0,(farT-nearT)/29.);
 float heat=.0;
 if(stride>.00001){
  float s=dither(gl_FragCoord.xy)*.620+.5;
  for(int i=0;i<29;i++){
   vec3 p=ro+rd*(nearT+stride*(float(i)+s));
   if(length(p.xy)>1.321) continue;
   heat+=fire(p)*stride;
  }
 }
 float rate=.056+.944*soft(9.716,3.368,elapsed);
 vec3 alpha=vec3(.0);
 alpha+=vec3(1.391,.136,.004)*heat*2.37;
 alpha+=vec3(.916,.377,.031)*ss(.087,.476,heat)*1.64;
 alpha+=vec3(.927,.793,.334)*ss(.427,.643,heat)*1.417;
 color=color*mix(1.,exp(-heat*3.844),rate)+alpha*flicker*rate;
 return color;
}
vec3 scraps(){
 vec3 sparks=vec3(0.);
 float activity=.16+.868*ss(.0,1.938,elapsed)*soft(8.51,5.481,elapsed);
 for(int k=0;k<50;k++){
  vec3 h=h3(float(k)*17.478+1.486);
  float t=fract(.176*time*(1.07+h.z)+h.x*9.32);
  vec3 p=vec3((h.x-.5)*1.925+.273*t+.116*cos(5.11*t+24.*h.y),(.5-h.y)*1.371, .163+2.049*t);
  vec3 v=p-ro;
  float dist=dot(rd,v);
  if(dist>nearest+.017)continue;
  vec3 w=v-rd*dist;
  float r=.0061*(1.61-h.z)+.018*t;
  vec2 uv=turn(h.z*3.14+t*16.83)*vec2(w.x,w.y+.592*w.z);
  float s=exp(-dot(w,w)*3182.)+1.419*soft(r,.537*r,length(uv*vec2(1.,1.37)));
  sparks+=vec3(1.451,.248,.034)*s*(1.-t)*(.241+.65*h.z)*activity;
 }
 return sparks;
}
vec3 sceneLight(vec2 uv){
 // The cloth is released in the last second of the quote. The manuscript follows.
 elapsed=scene==0?(u-1.)*6.708+.612:u*10.916+.612;
 float release=sat((elapsed+.919)/1.13);
 float drop=sat((elapsed+ .129)/.672);
 float weight=1.-sq(drop);
 float motion=ss(-1.76,-.04,elapsed);
 float rise=scene==0?1.-motion:0.;
 lift[0]=weight;
 air[0]=vec3(-.074+.061*weight+.671*rise,.019-.381*weight-.413*rise,.257+.82*weight+.272*rise+.039*sin(time*3.19)*weight);
 foldRot[0]=turn(.186+.294*weight+.04*weight*sin(3.*time));
 sizeSheet[0]=vec2(.792);
 burn[0]=-.241+2.618*ss(-.082,3.918,elapsed);
 if(elapsed>.542)air[0].z+=.072*exp(-7.36*(elapsed-.542))*sin((elapsed-.542)*18.471);
 float ts=sat((elapsed-1.502)/.936);
 float m=1.-ts*ts;
 lift[1]=m;
 air[1]=vec3(.123-.471*m,.071+.446*m,.364+2.847*m);
 if(ts==.0)air[1].z=7.;
 foldRot[1]=turn(-.411+.71*m);
 sizeSheet[1]=vec2(.563,.691);
 burn[1]=-.261+2.674*ss(2.21,6.11,elapsed);
 float k=ss(.0,1.,u);
 flicker=lightFrom(1.)*(.62+.366*soft(9.77,5.971,elapsed));
 vec3 look=vec3(.0,.0,.326);
 if(scene==0){
  look=mix(air[0]+vec3(-.532+.411*k,-.043,-.112),look,ss(.699,.983,u));
  ro=vec3(.829-.647*k,-2.712+.217*k,3.982-.041*k);
 }else{
  look+=vec3(-.214*k,.142*k,-.084*k);
  ro=vec3(.182-1.112*k,-2.495-.617*k,3.941+1.697*k);
 }
 rd=aim(ro,look)*normalize(vec3(uv,scene==0?2.514-.985*k:1.529-.068*k));
 brass();
 if(elapsed<4.093)sheet(0);
 if(elapsed>1.502&&elapsed<6.16)sheet(1);
 vec3 rgb=volume(lit);
 rgb+=scraps();
 return rgb;
}

