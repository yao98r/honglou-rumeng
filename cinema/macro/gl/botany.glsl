uniform sampler2D sunMap;
const vec3 sun=vec3(-.475746,.839918,-.26073);
const float nearZ=.052,farZ=22.;
const vec3 ivoryLight=vec3(1.05,.919,.771);
float zpos(float d){return farZ/(farZ-nearZ)*(1.-nearZ/d);}
float travel(float z){return nearZ*farZ/(farZ-z*(farZ-nearZ));}
mat3 sunBasis(){vec3 a=normalize(cross(sun,vec3(0.,1.,0.)));return mat3(a,normalize(cross(sun,a)),normalize(sun));}
vec3 coverage(vec3 P){
 vec3 dir=(P-vec3(0.,.28,0.))*sunBasis();
 return vec3(dir.xy/4.02+.5,.5-dir.z/9.);
}
float lightTest(vec3 P,float bias){
 vec3 at=coverage(P);
 if(any(greaterThan(abs(at.xy-.5),vec2(.497))))return 1.;
 float s=0.;
 for(int j=0;j<3;j++)for(int i=0;i<3;i++){
  float d=textureLod(sunMap,at.xy+vec2(i-1,j-1)*.00066,0.).r;
  s+=soft(-.00008,.00011,d+bias-at.z);
 }
 return s/9.;
}
void pose(out vec3 from,out vec3 focus,out float f,out float aperture){
 float a=u-.5;
 if(scene==0){
  from=vec3(.14+.54*a,1.373-.34*a,1.24-.29*a);
  focus=vec3(.09+.21*a,.049,.011);
  f=1.31+.17*a;aperture=.026;
 }else if(scene==1){
  from=vec3(-.31+.315*a,.535+.31*a,1.057-.363*a);
  focus=vec3(.106+.71*a,.019,-.019+.18*a);
  f=1.151+.12*a;aperture=.041;
 }else if(scene==2){
  from=vec3(.16-.22*a,1.372-.13*a,.34+.41*a);
  focus=vec3(.108,.059,-.247+.25*a);
  f=1.403+.17*a;aperture=.034;
 }else if(scene==4){
  from=vec3(.11-.49*a,.31+.37*a,1.42-.51*a);
  focus=vec3(-.025+.226*a,.59-.12*a,0.);
  f=1.35;aperture=.066;
 }else if(scene==5||scene==6){
  bool first=scene==5;
  from=first?vec3(-.121+.14*a,.62+.73*a,1.203-.31*a):vec3(.26+.436*a,1.04-.533*a,1.624+.446*a);
  focus=vec3(.023+.343*a,.39+.029*sin(time*1.02),-.123*a);
  f=first?1.32:1.411;
  aperture=first?.047:.064;
 }else if(scene==3||scene==9){
  from=vec3(.125+.53*a,.812-.39*a,1.421-.532*a);
  focus=vec3(-.12+.068*a,.142-.029*a,.067);
  f=scene==9?1.73:1.28;aperture=.043;
 }else if(scene==7){
  from=vec3(.441-.456*a,.94-.276*a,.34+.26*a);
  focus=vec3(.075-.15*a,.057,.096);
  f=1.32;aperture=.033;
 }else if(scene==8){
  from=vec3(-1.46+.241*a,.63-.23*a,1.086-.322*a);
  focus=vec3(-.364+.28*a,.191-.187*a,.103);
  f=1.302;aperture=.067;
 }else{
  from=vec3(.117-.429*a,.41+.34*a,1.456+.689*a);
  focus=mix(vec3(-.177,.153,.12),vec3(.28,1.063,-1.42),ss(.042,.984,u));
  f=1.05+.196*u;aperture=.078;
 }
}
vec2 flow(vec2 q){
 float a=.0059*sin(34.*q.y-14.*q.x-3.13*time)+.0042*sin(24.513*q.x+16.57*q.y-time*2.15);
 float b=.006*sin(q.x*36.27+q.y*11.73-2.*time)+.00344*cos(31.*q.y+1.64*time);
 return vec2(a,b);
}
float movingWater(vec2 p){return (.126*flow(p).x+.07*flow(p*1.71).y);}
float canopy(vec3 p){
 vec2 q=p.xz-(p.y-.731)*sun.xz/sun.y;
 vec3 r=vec3(q*3.39+vec2(.072*sin(time*.484),.121*cos(.78*time)),2.12+.054*time);
 return ss(.206,.57,fbm(r)+.15*n(r*3.47));
}
vec3 butterflies(int i,float dt){
 float s=time+dt;float a=float(i-4);
 float signx=i==4?1.:-1.;
 float turn0=s*.93+pi*a;
 vec3 p=vec3(.177*sin(turn0)+.064*cos(s*2.17+a)+.387*(u-.5),.397+.124*cos(turn0)+.028*sin(7.143*s+2.*a),.188*cos(turn0+.107)+.073*sin(2.29*s)-.286*(u-.5));
 p.x+=.128*signx;p.y+=.037*sin(2.41*s+1.1)*signx;
 return p;
}

