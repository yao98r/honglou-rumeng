in vec2 grid;
in vec4 X,Y,Z,slot,pigment;
uniform int lightingPass;
out vec2 vUV;
out vec3 wPos;
flat out vec4 dye;
flat out vec3 args;
void main(){
 float x=grid.x*2.-1.,y=grid.y;
 float k=float(slot.w);
 float r=pigment.w;
 int mode=int(Y.w);
 vec3 P=slot.xyz;
 float h=X.w;
 vec3 wx=X.xyz,wy=Y.xyz,wz=Z.xyz;
 float theta=pi*x;
 vec3 local=vec3(x,y,0.);
 if(k<.5){
  float r1=pow(max(0.,sin(pi*y)),.55);
  float width=r1*(.733+.491*y);
  float tip=.078*exp(-31.*sq(x))*ss(.69,1.,y);
  local=vec3(x*width,y-tip,h*(.88*x*x*width+.62*y*y)+.029*sin(2.73*x+5.43*y+r*6.11)*y);
 }else if(k<1.5){
  float b=pow(max(0.,sin(pi*y)),.882);
  local=vec3(x*b,y,.083*abs(x)*b+h*y*y);
 }else if(k<2.5){
  float taper=mix(1.,h,y);
  local=vec3(sin(theta)*taper,y,cos(theta)*taper);
 }else if(k<4.5||k>11.5){
  float rad=cos((y-.5)*pi);
  float radius=k>11.5?1.+.047*cos(16.*theta)+.024*sin(13.*y+theta*7.):1.;
  if(k>11.5)radius*=1.156-.413*y;
  local=vec3(sin(theta)*rad*radius,sin((y-.5)*pi),cos(theta)*rad*radius);
 }else if(k<5.5){
  float phase=6.33*y+time*2.136+Z.w*26.;
  local=vec3(x*cos(phase*.741),y-.034*sq(y)*sin(phase),.022*x*sin(phase*.74));
  P.x+=y*(h+.094*sin(phase*.63)+.052*sin(phase*.92));
  P.z+=.057*y*sin(phase*.74);
 }else if(k<7.5){
  float phase=6.283185*(time*(mode==4?3.17:3.678)+.087*sin(time*4.79));
  float power=sin(phase+grid.x*.427);
  float flight=1.11*power+.291+.093*cos(time*4.16);
  float v=grid.x;
  float a=clamp(sin(pi*(v*.902+.002)),.0,1.);
  float U=(k==6.?.233:.18)*v;
  float width=k==6.?.093*pow(a,.716):.081*sqrt(a);
  float V=k==6.?.049+.117*pow(v,1.63):.022-.134*v-.08*v*v*exp(-127.*sq(v-.685));
  width*=1.+.056*sin(v*57.+.073)*sq(v);
  local=vec3(U*cos(flight),V+(y-.5)*width*2.,U*sin(flight)+width*sq(y-.5)*.616);
 }else if(k<11.)local=vec3(grid,0.);
 else if(k<12.)local=vec3(grid.x,y,.01*sq(y));
 vec3 off=wx*local.x+wy*local.y+wz*local.z;
 if(mode==1){
  float speed=.114+.056*r;
  float age=fract(P.y/2.2+time*speed);
  float k1=sin(10.4*age+r*34.24);
  P.y=1.81-1.811*age+.048*k1;
  P.y=max(.007,P.y);
  P.x+=.901*age+.127*sin(age*7.43+r*28.321)+.049*cos(time*2.32+r*7.48);
  P.z+=.081*cos(15.*age+43.*r);
  off.xy=turn(14.6*age+1.43*k1)*off.xy;
  off.yz=turn(6.4*age+2.1*k1+9.*r)*off.yz;
  off.xz=turn(7.11*age+9.*r)*off.xz;
 }else if(mode==2){
  P.x+=time*(.119+.057*r);P.z+=sin(time*.76+27.*r)*.053;
  P.y=.003+movingWater(P.xz);
  off.xz=turn(.5*sin(.715*time+11.5*r))*off.xz;
 }else if(mode==4||mode==5){
  vec3 shift=butterflies(mode,0.);
  vec3 tangent=butterflies(mode,.029)-butterflies(mode,-.029);
  vec3 g=P+off;
  float a=mode==4?.52:-.48;
  g.yz=turn(-.72+.236*cos(.97*time+a))*g.yz;
  g.xz=turn(a+.46*sin(time*1.314+a))*g.xz;
  g.xy=turn(1.32*sin(time*.929+a*2.45)+.295*sin(time*3.424+a))*g.xy;
  P=shift+g;off=vec3(0.);
 }
 vec3 pos=P+off;
 if(mode==3){
  pos.x+=.041*pos.y*sin(time*1.74+pos.z*1.47+pos.x*1.13);
  pos.y+=.012*sin(time*1.63+pos.x*2.44)*pos.y;
 }
 wPos=pos;vUV=grid;dye=pigment;args=vec3(k,h,Z.w);
 if(lightingPass==1){
  gl_Position=vec4(coverage(pos)*2.-1.,1.);
 }else{
  vec3 eye,look;float f,stop;
  pose(eye,look,f,stop);
  vec3 proj=(pos-eye)*aim(eye,look);
  float z=proj.z;
  float depth=(farZ+nearZ)*z/(farZ-nearZ)-2.*farZ*nearZ/(farZ-nearZ);
  gl_Position=vec4(2.*f*proj.xy*vec2(resolution.y/resolution.x,-1.),depth,z);
 }
}
