// Hung lantern plaques of the imperial visit. The four words of the arch in V
// give way to a second inscription seen through the same lens in CXVI.
const vec3 gold=vec3(1.,.577,.147),blue=vec3(.08,.274,.53),lacquer=vec3(.19,.028,.013);
bool dream,lit,stone;float light,phase;
float boxdist(vec3 p,vec3 b){vec3 v=abs(p)-b;return length(max(v,0.))+min(0.,max(max(v.x,v.y),v.z));}
vec2 op(vec2 a,float b,float id){return a.x<b?a:vec2(b,id);}
vec2 dmap(vec3 r){
 // stepped ogee frames, applied pin moulding, ceiling beam.
 vec3 p=vec3(abs(r.xy),r.z);
 float x=p.x-1.50,y=p.y-.432,w=max(x,y);
 vec2 d=vec2(boxdist(r+vec3(0,0,.112),vec3(1.636,.556,.091))-.022,1.);
 d=op(d,boxdist(vec3(w-.049,min(x,y)-.001,p.z-.014),vec3(.036,1.68,.048))-.009,2.);
 d=op(d,length(vec2(w-.015,p.z-.061))-.012,3.);
 d=op(d,length(vec2(w-.086,p.z-.058))-.012,3.);
 d=op(d,length(vec2(w-.113,p.z-.025))-.037,4.);
 d=op(d,length(vec2(w-.151,p.z-.038))-.013,3.);
 d=op(d,boxdist(p-vec3(0.,0.,-.252),vec3(1.679,.62,.082))-.017,4.);
 d=op(d,boxdist(p-vec3(0.,.733,-.475),vec3(5.8,.123,.36))-.025,5.);
 d=op(d,boxdist(p-vec3(0.,.873,-.259),vec3(5.9,.024,.22))-.022,3.);
 d=op(d,boxdist(p-vec3(2.128,0.,-.53),vec3(.448,.64,.218))-.023,2.);
 d=op(d,boxdist(p-vec3(1.72,0.,-.29),vec3(.065,.603,.091))-.021,5.);
 d=op(d,boxdist(p-vec3(2.451,0.,-.069),vec3(.16,2.6,.217))-.032,5.);
 d=op(d,boxdist(p-vec3(2.451,.688,-.048),vec3(.234,.08,.268))-.032,4.);
 return d;
}
vec3 gn(vec3 p){
 vec2 e=vec2(.00037,0);
 return normalize(vec3(dmap(p+e.xyy).x-dmap(p-e.xyy).x,dmap(p+e.yxy).x-dmap(p-e.yxy).x,dmap(p+e.yyx).x-dmap(p-e.yyx).x));
}
float nearMark(float v,float w){return soft(w+.00117,w-.0006,abs(v));}
vec2 flower(vec2 q){
 float a=atan(q.y,q.x),r=length(q);
 vec2 p=r*vec2(cos(abs(mod(a+pi/8.,pi/4.)-pi/8.)),sin(abs(mod(a+pi/8.,pi/4.)-pi/8.)));
 float e=length((p-vec2(.047,0.))*vec2(.71,1.36))-.024;
 float f=length((p-vec2(.059,.016))*vec2(1.,1.8))-.018;
 float t=nearMark(r-.016,.003)+nearMark(r-.092,.002)+nearMark(e,.0027)+nearMark(f,.0018);
 float core=nearMark(r,.012)+.73*nearMark(p.y,.0023)*ss(.018,.026,r)*soft(.074,.05,r);
 return vec2(sat(t+core),sat(.79*ss(.002,.004,-e)+.3*ss(.001,.002,-f)+.72*nearMark(r,.017)));
}
float press(vec2 p){
 float width=(scene==2?1.41:scene==7?2.14:2.617);
 return imprint(scene,p/width,.07);
}
vec3 etch(vec3 pos,vec3 N,vec3 V,float id){
 vec2 p=pos.xy,b=abs(p);
 float rim=max(b.x-1.50,b.y-.432);
 float diff=ss(-.001,.009,rim);
 float seed=fbm(pos*vec3(3.1,3.7,5.4));
 float micro=n2(p*374.)*.48+n2(vec2(p.x*35.,p.y*244.+seed*3.))*.52;
 float inks=(id<1.1)?press(p):0.;
 vec2 slope=vec2(press(p-vec2(.002,0.))-press(p+vec2(.002,0.)),press(p-vec2(0.,.002))-press(p+vec2(0.,.002)));
 float erode=ss(.023,.28,seed)*(.87+.17*micro);
 float vein=0.;
 vec2 field=vec2(mod(p.x+.211,.422)-.211,mod(p.y+.137,.274)-.137);
 vec2 f=flower(turn(pi*.13)*field);
 if(id>1.1){
  slope=vec2(0.);
  if(id<2.5){
   float st=b.x>1.65?max(b.x-2.021,b.y-.145):max(b.x-1.50,b.y-.432)-.049;
   vec2 lane=vec2(b.x-1.50>b.y-.432?b.y:b.x,st);
   float winding=cos(lane.x*115.);
   vein=sat(nearMark(st,.0018)*.74+nearMark(st-sin(lane.x*59.)*.016,.0023)+nearMark(st+sin(lane.x*59.)*.016,.0023));
   if(b.x>1.65){
    vec2 tile=vec2(b.x-2.038,mod(p.y+.146,.292)-.146);
    f=flower(turn(pi*.13)*tile*.71);
    vein=max(f.x,nearMark(b.x-1.883,.006)+nearMark(b.x-2.20,.004));
   }
  }
  if(id>4.5&&b.y>.604&&b.y<.85){
   vec2 k=vec2(mod(p.x+.165,.33)-.165,b.y-.731);
   f=flower(turn(.22)*k);
   vein=sat(.93*f.x+nearMark(abs(k.y)-.103,.005)+nearMark(abs(k.x)+1.39*abs(k.y)-.155,.005));
  }
 }
 vec3 L=normalize(vec3(.47*sin(phase)-.4,.61,.45));
 vec2 jitter=vec2(n2(p*814.),n2(p*770.+10.))-.5;
 N=normalize(N+vec3((stone?-.77:.54)*slope+.076*jitter,0.));
 float nl=sat(dot(N,L));
 float spec=ggx(N,V,L,.31+.17*micro);
 float front=sat(dot(N,V));
 float cavity=ss(-.018,.112,rim)*.23;
 float direct=stone?.31:lit?.081:.142;
 float vis=(.7+.53*seed)*(.81+.38*micro)*(.81+.23*sat(N.y+.51));
 vec3 sun=(nl*.84+.47)*direct*mix(vec3(1.,.58,.31),vec3(1.,.88,.73),dream?.87:.18)+vec3(.021,.042,.062);
 vec3 leaf=gold*(vis*(.014+sun*1.73)+spec*.67+.12*pow(1.-front,2.));
 if(id<1.5){
  vec3 ground;
  float border=max(b.x-1.431,b.y-.363);
  vec2 corner=abs(b-vec2(1.319,.264));
  float key=max(corner.x,corner.y);
  float tendrils=nearMark(border-.003,.004)+nearMark(border-.022,.0017)+nearMark(key-.102,.0037)+nearMark(key-.077,.002);
  tendrils+=flower(turn(.4)*corner*1.36).x;
  float outline=soft(-.004,-.06,rim);
  if(lit){
   float wave=.43+.33*sq(cos((p.x-.38)*3.93))+.09*cos(phase*1.23+p.x*6.+1.)+.12*n2(p*15.);
   float weft=.898+.09*cos(506.*p.y)+.15*micro+.09*n2(p*35.);
   float silk=weft*(.74+.19*seed)*light*mix(.282,1.,outline)*(.37+.73*exp(-sq((p.y+.03)*3.57)))*wave;
   silk*=1.-.049*f.x-.16*f.y;
   vec3 tint=scene==1?vec3(1.,.575,.211):vec3(1.19,.342,.048);
   ground=(.167+silk*.82)*tint*(.51+.48*vis)*mix(.33,1.,outline)+.031*vis*sun;
   ground=mix(ground,leaf*.42, sat(tendrils)*.93);
   ground=mix(ground,vec3(.037,.007,.003)*(.22+vis)+leaf*ss(.43,.51,abs(slope.x))*.39,inks);
  }else if(stone){
   float marble=fbm(ortho*pos*vec3(6.,7.,3.)+seed);
   float fog=ss(.026,.001,abs(marble-.33));
   vec3 jade=mix(vec3(.257,.424,.49),vec3(.78,.87,.8),ss(.24,.79,marble));
   ground=jade*sun*(.34+vis)*(.73+.25*outline)*(.98-.139*fog);
   ground=mix(ground,leaf,sat(tendrils));
   if(!dream)ground*=vec3(.13,.25,.32);
   ground=mix(ground,dream?vec3(.008,.015,.032)*vis+leaf*length(slope)*.38:leaf*1.48,inks);
  }else{
   ground=(scene==5?lacquer:vec3(.022,.089,.084))*sun*vis+(.012+.089*spec)*blue;
   ground=mix(ground,leaf*(.94+.37*micro),sat(tendrils)*.68);
   ground=mix(ground,leaf*(1.67+.37*micro)+.11*gold*erode,inks);
  }
  return ground+.013*sun;
 }
 vec3 cc=stone?vec3(.35,.53,.57):id>4.5?lacquer:vec3(.016,.188,.145);
 vec3 wood=cc*vis*sun*(1.+.49*f.y);
 return mix(wood+(.019+.038*spec)*blue,leaf*.86+.047*gold*light,sat(vein)+(1.-sat(vein))*float(id>2.5&&id<3.5));
}
vec3 haze(vec3 dir){
 vec3 g=vec3(.011,.016,.026);
 float w=fbm(dir*3.7+vec3(time*.07,.31,.04));
 if(dream)return mix(vec3(.14,.305,.382),vec3(.94,.69,.478),w)*.69;
 if(stone)return (.053+smoothstep(.43,.7,w)*.12)*blue;
 for(int j=0;j<3;j++){
  vec2 q=dir.xy*vec2(11.,14.)*(1.+.52*float(j));
  vec2 b=floor(q);
  vec3 h=h3(dot(b,vec2(24.71,83.4))+float(j)*7.2);
  vec2 f=fract(q)-.22-h.xy*.56;
  float t=length(f);
  float v=ss(.51,.99,h.z);
  g+=vec3(1.,.398,.127)*v*(.24*exp(-12.*t*t)+1.37*soft(.194,.13,t));
 }
 return g;
}
vec3 sceneLight(vec2 uv){
 dream=scene==8||scene==9;
 lit=scene<=2;
 stone=dream||scene==3||scene==4;
 phase=time*.68+float(scene)*2.;
 light=(lit?1.42:stone?.14:.93)*(1.+.024*sin(phase*6.14)+.017*cos(phase*9.32)+.01*n2(vec2(time*14.,3.)));
 float fly=soft(-.17,1.16,u);
 float pan=(scene==4?1.-fly:fly);
 if(dream)pan=scene==9?1.-fly:fly;
 vec3 ro=vec3(mix(-1.31,.922,pan),-.852-.48*(1.-fly),4.48-.81*fly);
 if(stone&&!dream)ro=vec3(.77-1.17*pan,-1.21+.32*pan,4.72-.91*pan);
 if(scene==5||scene==6)ro.x*=-.75;
 if(scene==1){ro.x*=-.88;ro.y*=.57;ro.z+=.38*(1.-fly);}
 if(scene==0){ro.z+=.19;ro.y-=.14;}
 vec3 dir=aim(ro,vec3(.168-.311*pan,-.16+.123*fly,0.))*normalize(vec3(uv,1.80));
 float t=1.28,id=0.;
 for(int i=0;i<61;i++){
  vec2 f=dmap(ro+dir*t);
  if(f.x<.00055){id=f.y;break;}
  t+=f.x*.925;
  if(t>6.49)break;
 }
 vec3 p=ro+dir*t;
 vec3 col=id<.5?haze(dir):etch(p,gn(p),-dir,id);
 if(lit){
  float bloom=length(vec2(max(0.,abs(p.x)-1.3),max(0.,abs(p.y)-.33)));
  col+=light*vec3(.047,.018,.0017)*exp(-4.7*bloom);
 }
 if(dream){
  vec2 wind=uv+vec2(time*.14,.02*sin(phase));
  float mist=fbm(vec3(wind*vec2(1.8,4.3),phase*.17));
  col=mix(col,mix(blue,vec3(1.,.83,.61),mist),(.123+.38*ss(.19,.49,abs(uv.y)))*ss(.39,.77,mist));
 }
 return col+motes(ro,dir,vec3(0.),dream?.784:.392,.93,t);
}

