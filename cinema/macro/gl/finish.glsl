void main(){
 vec2 uv=(vec2(gl_FragCoord.x,resolution.y-gl_FragCoord.y)-resolution*.5)/resolution.y;
 vec2 film=uv*(1.+.024*dot(uv,uv));
 vec3 c=sceneLight(film);
 c*=1.04-.31*dot(uv,uv);
 vec3 v=pow(tone(c),vec3(.454545));
 v=vec3(.019,.024,.025)+v*vec3(.993,.982,.968);
 float grain=dither(gl_FragCoord.xy+vec2(fid*57,fid*113));
 v+=grain*(.010+(.021*(1.-abs(2.*v.g-1.))));
 color=vec4(v,1);
}
