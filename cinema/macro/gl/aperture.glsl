uniform sampler2D filmImage;
uniform sampler2D sceneDepth;
float focusRead(vec2 tc,float focus,float strength){
 float r=travel(textureLod(sceneDepth,tc,0.).r);
 return clamp(strength*(1.-focus/r),-.044,.034);
}
vec3 sceneLight(vec2 uv){
 vec3 eye,look;float f,stop;
 pose(eye,look,f,stop);
 vec2 ratio=vec2(resolution.y/resolution.x,-1.);
 vec2 st=.5+uv*ratio;
 float focus=length(look-eye);
 float center=abs(focusRead(st,focus,stop));
 float radius=.0015+center;
 float weight=1.;
 vec3 c=textureLod(filmImage,st,0.).rgb;
 float phase=6.2832*randf(gl_FragCoord.xy);
 for(int j=0;j<38;j++){
  float k=float(j)+.5;
  vec2 sampleAt=st+ratio*radius*sqrt(k/38.)*vec2(cos(phase),sin(phase));
  float size=focusRead(sampleAt,focus,stop);
  float dist=radius*sqrt(k/38.);
  float value=soft(dist-.002,dist+.001,abs(size));
  if(size>center+.003)value*=.287;
  vec3 fcol=textureLod(filmImage,sampleAt,0.).rgb;
  float sparkle=1.+2.436*ss(.737,2.15,max(max(fcol.r,fcol.g),fcol.b));
  value*=sparkle;
  c+=fcol*value;weight+=value;
  phase+=2.399963;
 }
 c/=weight;
 c+=vec3(.065,.048,.023)*exp(-7.*dot(uv-vec2(-.43,.36),uv-vec2(-.43,.36)));
 if(scene>=7)c*=vec3(.983,.942,.997);
 if(scene==10)c+=vec3(.187,.162,.152)*ss(.71,1.,u);
 return c;
}
