#version 430
out vec4 color;
uniform vec2 resolution;
uniform float u,time;
uniform int scene,fid;
uniform sampler3D noise3;
uniform sampler2D noise2;
const float pi=3.14159265,tau=6.28318531;
const vec3 sunset=vec3(1.,.526,.216),dawn=vec3(.182,.377,.44);
#define ss(a,b,x) smoothstep(a,b,x)
#define sat(x) clamp(x,0.,1.)
float sq(float a){return a*a;}
float soft(float a,float b,float x){float f=sat((x-a)/(b-a));return f*f*(3.-2.*f);}
float h1(float a){a=fract(a*.1031);a*=a+33.33;return fract(a*a+a);}
vec3 h3(float a){vec3 p=fract(vec3(a)*vec3(.1031,.103,.0973));p+=dot(p,p.zxy+31.32);return fract((p.xxy+p.zyz)*p.yzx);}
float hash31(vec3 p){p=fract(p*vec3(.1099,.1134,.13787));p+=dot(p,p.zxy+29.31);return fract((p.x+p.z)*p.y);}
float n(vec3 x){return textureLod(noise3,(x+.5)/128.,0.).r;}
float n2(vec2 p){return textureLod(noise2,(p+.5)/512.,0.).g;}
float randf(vec2 p){return textureLod(noise2,(floor(p)+.5)/512.,0.).r;}
float dither(vec2 p){return textureLod(noise2,(floor(p)+.5)/512.,0.).b-.5;}
mat2 turn(float a){float x=cos(a),y=sin(a);return mat2(x,y,-y,x);}
const mat3 ortho=mat3(.0,.8,.6,-.8,.36,-.48,-.6,-.48,.64);
float fbm(vec3 p){float r=.53*n(p);p=ortho*p*2.05+3.74;r+=.26*n(p);p=ortho*p*2.11+5.61;r+=.132*n(p);p=ortho*p*2.12+4.47;return r+.067*n(p);}
float rough(vec3 p){return fbm(p)+.034*n(p*15.1)+.017*n(ortho*p*32.3)+.009*n(p*63.1);}
mat3 aim(vec3 from,vec3 at){vec3 z=normalize(at-from),x=normalize(cross(z,vec3(0,1,0)));return mat3(x,cross(x,z),z);}
float ggx(vec3 norm,vec3 V,vec3 L,float roughness){
 vec3 hv=normalize(L+V);
 float nl=sat(dot(norm,L)),nv=sat(dot(norm,V)),nh=sat(dot(norm,hv));
 float m=sq(roughness),m2=m*m;
 float den=nh*nh*(m2-1.)+1.;
 float d=m2/(pi*den*den+.0001);
 float k=sq(roughness+1.)*.125;
 float g=nl/(nl*(1.-k)+k)*nv/(nv*(1.-k)+k);
 return g*d/max(.0001,4.*nl*nv)*nl;
}
float fresnel(vec3 v,vec3 n){return pow(sat(1.-dot(n,v)),5.);}
vec3 tone(vec3 a){
 a=max(a,vec3(0));
 a=a*(2.34*a+.032)/(a*(2.35*a+.65)+.14);
 return sat(a);
}
vec3 stars(vec2 p,float qty){
 vec2 ip=floor(p);float rnd=hash31(ip.xyx);vec2 local=fract(p)-.17-.66*h3(hash31(ip.yyx)*337.).xz;
 return mix(vec3(.82,.93,1.),vec3(1.,.73,.46),rnd)*ss(1.-qty,1.,rnd)*exp(-310.*dot(local,local));
}
vec3 motes(vec3 ro,vec3 rd,vec3 focus,float density,float pace,float dist){
 vec3 c=vec3(0.);
 for(int j=0;j<26;j++){
  vec3 h=h3(float(j)*78.343+5.72);
  vec3 pos=vec3(7.,4.,5.)*(h-.5)+focus;
  float ytime=time*pace*(.036+.041*h.x);
  pos.y+=ytime;pos.x+=.24*sin(2.6*ytime+4.*h.z);pos.z+=.18*cos(ytime*1.21+8.*h.y);
  vec3 d=pos-ro;float t=dot(d,rd);
  if(t<.1||t>dist)continue;
  float defocus=sq(min(1.,abs(t-length(focus-ro))*.51));
  float size=.0018+defocus*.021;
  float rr=dot(d-rd*t,d-rd*t)/sq(size);
  c+=density*(.022+.18*sq(sin(h.z*74.+ytime*4.)))*(.33+2.*(1.-defocus))*(exp(-.065*rr)*.16+soft(1.21,.42,rr))*mix(vec3(1.,.6,.32),vec3(.97,.91,.7),h.x);
 }
 return c;
}


// Right-to-left, upright inscriptions. All marks are checked against the local Chengjia edition.
uniform sampler2D signs;
float imprint(int idx,vec2 p,float lod){
 if(max(abs(p.x),abs(p.y))>.4995)return 0.;
 vec2 t=vec2(float(idx%4),float(idx/4));
 return textureLod(signs,(vec2(p.x,-p.y)+.5+t)*.25,lod).r;
}

