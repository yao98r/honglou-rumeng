vec3 reflection(vec3 rd){
 vec2 st=rd.xz*.87/(.279+abs(rd.y));
 float green=fbm(vec3(st*2.144,1.74+time*.017));
 float leaves=fbm(vec3(st*9.31+vec2(.139*sin(time*.486),.071*sin(1.17*time)),2.13));
 vec3 air=mix(vec3(.619,.677,.592),vec3(.181,.449,.723),ss(.23,.863,rd.y));
 vec3 canopy=mix(vec3(.022,.057,.019),vec3(.539,.637,.195),ss(.16,.87,leaves));
 canopy*=.61+.91*green;
 vec3 C=mix(canopy,air,ss(.251,.359,green-.436*leaves+.21*(rd.y-.45)));
 C+=vec3(4.14,3.47,2.61)*ss(.648,.819,leaves)*ss(.382,.649,green);
 float L=sat(dot(rd,sun));
 return C+vec3(4.8,4.61,3.59)*pow(L,183.)+vec3(.371,.298,.213)*pow(L,4.);
}
float rockTexture(vec2 p){
 return rough(vec3(p*vec2(3.524,6.781),5.634))+.087*n2(p*239.)+.04*n2(p*460.);
}
vec3 soil(vec2 p){
 float t=rockTexture(p);
 float ridges=n2(p*36.21);
 float pebble=fbm(vec3(p*56.,19.13));
 vec3 under=mix(vec3(.061,.022,.016),vec3(.348,.121,.056),ss(.245,.857,t));
 under=mix(under,vec3(.072,.164,.019)*ridges,ss(.48,.62,pebble)*ss(.039,1.26,length(p)));
 float s=clamp((pebble+.21*ridges)*.96,.057,1.);
 return under*(.34+1.08*s)+vec3(.174,.153,.083)*pow(pebble,6.);
}
void main(){
 vec2 uv=(vec2(gl_FragCoord.x,resolution.y-gl_FragCoord.y)-resolution*.5)/resolution.y;
 vec3 eye,look;float f,stop;pose(eye,look,f,stop);
 mat3 basis=aim(eye,look);
 vec3 rd=basis*normalize(vec3(uv,f));
 float t=eye.y/max(.001,-rd.y);
 if(t>farZ-.02){
  color=vec4(reflection(rd)*.697,1.);gl_FragDepth=1.;return;
 }
 if(scene==3||scene>=7){
  for(int i=0;i<7;i++){
   vec3 ground=eye+rd*t;
   float mound=.054*exp(-14.*(ground.x*ground.x+2.*ground.z*ground.z));
   t=(eye.y-mound)/max(.001,-rd.y);
  }
 }
 vec3 P=eye+rd*t;
 vec2 q=P.xz;
 float L=canopy(P);float sunshaft=lightTest(P,.000547);
 vec3 c;
 bool water=scene==1||scene==4||scene==5||scene==6;
 if(water){
  float t0=fbm(vec3(q*4.8,3.+.414*time));
  vec2 ripple=flow(q)*3.56+flow(q*.534+1.)*2.31+flow(q*1.93)*.68;
  ripple+=.24*vec2(t0-.45,n2(q*1.632+.24*time)-.5);
  vec3 N=normalize(vec3(ripple.x,1.,ripple.y));
  vec3 R=reflect(rd,N);
  vec3 reflectionColor=reflection(R);
  float film=.12+.78*fresnel(-rd,N);
  float caustic=.76+.27*sin(17.*t0+q.x*8.)+.49*pow(.5+.5*sin(27.*t0),5.);
  vec3 under=mix(vec3(.014,.078,.074),vec3(.059,.312,.235),ss(.24,.87,t0));
  c=mix(under*caustic,reflectionColor,film)*(.643+.62*L)*(.733+.267*sunshaft);
  c+=vec3(.195,.462,.379)*.071;
  c+=min(3.51,.172*ggx(N,-rd,sun,.19))*ivoryLight;
  c+=vec3(2.413,2.21,1.695)*ss(.73,.831,n2(q*54.+ripple))*ss(.53,.77,t0)*pow(sat(dot(normalize(vec3(-.43,.74,-.61)),R)),12.);
 }else if(scene==0||scene==2){
  float height=rockTexture(q);
  vec3 rock=mix(vec3(.097,.121,.113),vec3(.43,.371,.311),ss(.24,.788,height));
  float pore=(.56+.24*n2(q*413.)+.146*n2(q*12.));
  float v=abs(height-.56);
  rock+=soft(.021,.003,v)*vec3(.081,.066,.042);
  c=rock*pore*(.29+sunshaft*(.33+.74*L));
 }else{
  vec3 base=soil(q);
  c=base*(.395+sunshaft*(.439+.74*L));
  c*=.7+.3*ss(.02,.371,length(q));
  c+=vec3(.057,.039,.022)*ss(.13,1.,length(q));
 }
 float haze=ss(1.81,5.22,t);
 c=mix(c,reflection(rd)*.49,haze);
 color=vec4(c,1.);
 gl_FragDepth=min(.999999,zpos(t*dot(rd,basis[2])));
}
