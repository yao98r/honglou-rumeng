"""Pure HLSL source for the ten Honglou materials. No engine import in this module.
The generated graphs store their own shader text and need no external .ush files.
"""

INPUTS = {
    # Explicit input typing is also used by the standalone D3DCompile test.
    "CardUV":"float2", "Key":"float2", "VCol":"float3", "VOpacity":"float",
    "WorldCM":"float3", "SurfaceN":"float3", "Face":"float", "ToEye":"float3",
    "LocalCM":"float3", "PixelCM":"float", "DistanceFade":"float", "Visibility":"float",
    "Rain":"float", "Snow":"float", "Autumn":"float", "Dusk":"float", "WindTime":"float",
    "SunDir":"float4", "SkyTone":"float4",
    "Ink":"Texture2DArray", "Letters":"Texture2DArray", "Gilding":"Texture2DArray",
    "Studio":"Texture2DArray", "Grain":"Texture2DArray",
    "Rock":"Texture2DArray", "Relief":"Texture2DArray",
    "Eaves":"Texture2D", "Drain":"Texture2D",
}
TEXTURES = {
    "Ink":"T_ClothAndStone", "Letters":"T_Couplets", "Gilding":"T_GoldEdge",
    "Studio":"T_StudioColor", "Grain":"T_StudioGrain",
    "Rock":"T_BankColor", "Relief":"T_BankGrain", "Eaves":"T_Canopy","Drain":"T_Drainage",
}

# xyz are east, up, south in the authoring program. Tangent operations below
# stay entirely in UE world space. StaticMeshBuilder packs the linear half-scale
# tint with ToFColor(true). The vertex factory presents the packed UNORM values
# to the pixel graph. Undo that packing before doubling, including for pastels.
def unpack_tint(sample="VCol.rgb"):
    return "(2.*lerp(("+sample+")/12.92,pow((("+sample+")+.055)/1.055,2.4),step(.04045,("+sample+"))))"

BASIS = r"""
float3 wp=float3(WorldCM.y,WorldCM.z,-WorldCM.x)*.01;
float3 n=normalize(SurfaceN.xyz)*Face;
float3 tint=max("""+unpack_tint()+r""",.001);
float m=floor(Key.x+.5);
float fx=floor(Key.y+.5);
"""

CANOPY = r"""
float2 mapUV=saturate((wp.xz+float2(736.,672.))/float2(1472.,1440.));
float4 bay=Eaves.Sample(EavesSampler,mapUV);
float2 eavesHeight=bay.ba*15.9375;
float low=1.-smoothstep(eavesHeight.x-.08,eavesHeight.x+.25,wp.y);
float high=(1.-low)*(1.-smoothstep(eavesHeight.y-.03,eavesHeight.y+.32,wp.y));
float occluder=max(low*bay.r,high*bay.g);
float ceiling=max((eavesHeight.x-wp.y)*low,(eavesHeight.y-wp.y)*high);
float openSky=(1.-occluder*(1.-.21*Dusk))*(1.-saturate(1.-ceiling*.73)*occluder*.34);
"""

# Derive the cotangent frame from the authored UVs. Normalize each vector
# independently to retain uneven stretching, inside surfaces and mirrored roofs.
FRAME = r"""
float3 dx=ddx(WorldCM.xyz),dy=ddy(WorldCM.xyz);
float3 xp=cross(dy,n),yp=cross(n,dx);
float2 ux=ddx(fine),uy=ddy(fine);
float3 tx=xp*ux.x+yp*uy.x;
float3 ty=xp*ux.y+yp*uy.y;
float orientation=sign(dot(cross(dx,dy),n));
tx*=orientation*rsqrt(max(dot(tx,tx),1.e-22));
ty*=orientation*rsqrt(max(dot(ty,ty),1.e-22));
OutNormal=normalize(n+tx*tilt.x+ty*tilt.y);
"""

# Scanned finish, repeats, diffuse microcontrast, relief amplitude.
KEYS = r"""
float4 look=float4(0.,1.,0.,0.);
if(m==1.)look=float4(2.,1.38,1.53,.65);
else if(m==2.)look=float4(17.,1.4,1.09,.51);
else if(m==3.)look=float4(3.,1.83,1.43,.98);
else if(m==4.)look=float4(4.,1.81,1.45,1.04);
else if(m==5.)look=float4(7.,1.54,1.64,.9);
else if(m==6.)look=float4(5.,1.59,1.45,.88);
else if(m==7.)look=float4(8.,1.67,.47,.24);
else if(m==8.)look=float4(8.,1.77,1.31,.82);
else if(m==9.)look=float4(16.,1.8,1.35,.18);
else if(m==10.)look=float4(9.,1.16,1.3,.96);
else if(m==11.||m==12.||m==16.)look=float4(1.,1.35,1.32,.69);
else if(m>=13.&&m<=17.)look=float4(0.,1.22,.93,.43);
else if(m==18.||m==19.)look=float4(17.,2.16,.7,.39);
else if(m==20.)look=float4(15.,1.03,1.17,.45);
else if(m==21.)look=float4(13.,2.11,1.24,.60);
else if(m==22.||m==23.)look=float4(1.,1.1,1.11,.71);
else if(m==24.)look=float4(17.,1.87,1.,.47);
else if(m==25.)look=float4(16.,1.74,1.53,.23);
else if(m==26.||m==27.)look=float4(17.,3.2,.57,.26);
else if(m==28.)look=float4(11.,2.49,.74,.41);
else if(m==29.||m==65.||(m>=54.&&m<=57.))look=float4(11.,2.7,.42,.12);
else if(m==30.||m==31.)look=float4(0.,3.6,.41,.19);
else if(m==32.||m==39.||m==64.)look=float4(16.,1.9,.25,.077);
else if(m==33.)look=float4(14.,1.07,1.3,.48);
else if(m==34.)look=float4(18.,1.42,.85,.53);
else if(m>=35.&&m<=38.)look=float4(12.,2.07,.84,.48);
else if(m==66.)look=float4(14.,1.04,1.,1.2);
else if(m==67.)look=float4(17.,1.34,1.21,.48);
else if(m==69.)look=float4(4.,2.05,1.,.65);
"""

SOLID = BASIS + CANOPY + KEYS + r"""
float3 albedo=Ink.Sample(InkSampler,float3(CardUV,clamp(m,0.,69.))).rgb;
float3 colour=pow(tint,2.16);
bool turf=m==6.;
bool ground=turf || m==5. || m==8.;
bool textile=m==28. || (m>=35.&&m<=38.);
bool veneer=(m>=11. && m<=17.) || m==22. || m==23.;
bool metal=m==30. || m==31. || fx==4.;
bool ceramic=m==32. || m==39. || m==64. || fx==3.;
bool roof=m==26. || m==27.;
float2 fine=ground ? wp.xz*.56+float2(.76,.46) : CardUV*look.y;
float2 uvFoot=fwidth(CardUV);
float nearFade=1.-smoothstep(2.2,8.7,length(fwidth(WorldCM.xyz)));
float rough=.89, spec=.27, metalness=0.;
if(metal) { rough=.357; spec=.59; metalness=m==30. ? .77 : .64; }
if(ceramic) {rough=.203; spec=.59;}
if(veneer || m==27.) {rough=m==13. ? .405 : .579; spec=.42;}
if(textile) {rough=.84; spec=.28;}

// Each array is a single sampler, independently of its number of layers.
float2 field=Drain.Sample(DrainSampler,mapUV).rg;
float coarseness=Ink.Sample(InkSampler,float3(wp.xz*.035,3.)).x;
if(ground || m==4.)
{
    albedo*=lerp(.62,1.36,smoothstep(.08,.52,coarseness));
    if(turf)
    {
        albedo*=lerp(float3(.736,.891,.765),float3(1.36,.77,.643),Autumn*.9);
        albedo*=1.-.312*field.y-.154*(1.-field.x);
        albedo*=lerp(float3(1.,1.,1.),float3(.385,.698,.744),smoothstep(.049,.36,-wp.y));
    }
}
float3 pigment=Studio.Sample(StudioSampler,float3(fine,look.x)).rgb*1.9922;
float4 grain=Grain.Sample(GrainSampler,float3(fine,look.x));
float2 secondUV=fine*1.19;
float2 du=ddx(secondUV), dv=ddy(secondUV);
float barkTransition=Ink.Sample(InkSampler,float3(wp.xz*.067,4.)).r;
[branch] if(turf || m==10.)
{
    float weight=turf ? smoothstep(.08,.49,barkTransition) : smoothstep(.037,.178,albedo.r);
    float3 next=float3(secondUV,min(18.,look.x+1.));
    pigment=lerp(pigment,Studio.SampleGrad(StudioSampler,next,du,dv).rgb*1.9922,weight);
    grain=lerp(grain,Grain.SampleGrad(GrainSampler,next,du,dv),weight);
}
albedo*=pow(max(pigment,.065),look.z);
float2 tilt=(grain.rg*float2(2.,-2.)+float2(-1.,1.))*look.w;
float chisel=(metal||ceramic) ? .12 : veneer ? .24 : .36;
rough=clamp(rough+(grain.b-.57)*chisel*step(.001,look.z),.163,.993);
float pore=lerp(1.,grain.a,saturate(.2+.77*look.w)*step(.001,look.z));

// Satin weave or vessel striations disappear smoothly below the pixel footprint.
float2 lines=fine*(textile ? float2(729.,597.) : veneer ? float2(1793.,14.) : float2(1117.,954.));
float2 resolved=1.-smoothstep(.18,.48,fwidth(lines));
if(textile || m==29. || veneer || metal || m==32.)
{
    if(veneer) resolved.y=0.;
    float2 strand=sin(lines*6.2831853+float2(.46,.31)*grain.b)*resolved;
    float mark=dot(strand,float2(.5,.5));
    albedo*=1.+mark*(textile ? .137 : .058);
    tilt+=strand*(textile ? .18 : metal ? .026 : .07);
    rough+=.039*mark;
}
if(m>=18. && m<=25. && m!=22. && m!=23.)
{
    float4 joints=float4(2.,2.,0.,.006);
    if(m==18.) joints=float4(6.,14.,.5,.032);
    if(m==19.) joints=float4(6.,12.,.5,.035);
    if(m==20.) joints=float4(3.,6.,.5,.018);
    if(m==21.) joints=float4(4.,4.,0.,.014);
    if(m==24.) joints=float4(6.,12.,.5,.028);
    float2 q=CardUV*joints.xy;
    q.x+=floor(q.y)*joints.z;
    float2 dist=frac(q)-.5;
    float2 grid=(.5-abs(dist))*float2(joints.y/joints.x,1.);
    float local=1.-smoothstep(.02,.14,length(uvFoot)*joints.y);
    float br=joints.w;
    float2 bevel=smoothstep(0.,br*.95,grid)*(1.-smoothstep(br,br*2.3,grid));
    tilt+=sign(dist)*bevel*.51*local;
    float crack=(1.-smoothstep(0.,br*1.52,min(grid.x,grid.y)))*local;
    pore*=1.-.55*crack;
    albedo*=1.-.15*crack;
    rough=lerp(rough,.951,crack);
}
// Boards are 2.95 m per UV tile. The old baked dark bands represented 8 cm gaps.
// Use fine timber grain, very narrow bevels and staggered end joints with smooth pixel filtering.
if(m==22. || m==23.)
{
    float2 boardUV=CardUV*float2(9.,1.);
    float colno=floor(boardUV.x);
    float key0=frac(52.919*frac(colno*.10713+floor(wp.y)*.0913));
    float2 piece=boardUV+float2(0.,key0*.868);
    float rowno=floor(piece.y);
    float key1=frac(64.6381*frac(colno*.25783+rowno*.7129+.209));
    float2 along=frac(piece);
    float2 toSeam=min(along,1.-along)*float2(.32778,2.95);
    float2 size=max(uvFoot*2.95,.00018);
    float2 bevel=1.-smoothstep(.00073,.0018+size*.42,toSeam);
    bevel*=min(1.,.0057/size);
    float joint=max(bevel.x,bevel.y);
    float3 oak=m==22.?float3(.173,.084,.041):float3(.218,.098,.048);
    float3 washed=lerp(oak*float3(.79,.73,.702),oak*float3(1.23,1.28,1.38),key1);
    float2 plankCoord=float2(CardUV.x*1.361+key0,CardUV.y*1.056+key1);
    float3 grains=Studio.SampleGrad(StudioSampler,float3(plankCoord,1.),ddx(fine),ddy(fine)).rgb*1.9922;
    float patina=saturate(coarseness*1.23);
    albedo=washed*pow(clamp(grains,.266,1.714),.863)*(.932+.101*patina);
    albedo*=lerp(1.,.221,joint);
    rough=clamp(.494+.232*(grain.b-.5)+.071*key1+.284*joint,.352,.958);
    spec=.438;
    pore*=1.-.484*joint;
    tilt=.47*tilt+sign(along-.5)*bevel*(1.-bevel)*.96;
}
if(fx>=31. && fx<=33.)
{
    // Individual jacquard threads and six-lobed roundels are unique to the tagged panels.
    float2 rhythm=fx==32.?float2(7.,9.):fx==33.?float2(5.,3.):float2(5.,5.);
    float2 repeatUV=CardUV*rhythm;
    repeatUV.x+=floor(repeatUV.y)*.5;
    float2 petal=frac(repeatUV)-.5;
    float r2=dot(petal,petal);
    float dist=sqrt(r2+.0000001);
    float co=petal.x/max(dist,.00001);
    float f3=4.*co*co*co-3.*co;
    float f6=2.*f3*f3-1.;
    float lace=abs(dist-(.194+.061*f6));
    float footprint=max(dot(uvFoot,rhythm)*.42,.003);
    float petals=(1.-smoothstep(.004,.008+footprint,lace))*saturate(.026/footprint);
    float bead=1.-smoothstep(.031,.048+footprint,dist);
    float orbit=1.-smoothstep(.003,.006+footprint,abs(dist-.345));
    float comb=pow(saturate(.5+.5*f6),3.)*smoothstep(.042,.084,dist)*(1.-smoothstep(.129,.261,dist));
    float relief=saturate(max(bead,petals)+.44*orbit*min(.025/footprint,1.)+.347*comb);
    relief*=1.-smoothstep(.06,.29,footprint);
    float hem=1.-smoothstep(.008,.016+footprint*.16,min(frac(CardUV.y),1.-frac(CardUV.y)));
    if(fx==33.){
        float glaze=min(1.,.174+1.18*relief);
        albedo=lerp(albedo,float3(.027,.087,.226),saturate(glaze*.979+.841*hem));
        spec=.58;
        rough=.236+.074*grain.b;
    }
    else {
        float3 thread=lerp(float3(.583,.286,.082),float3(.971,.804,.514),grain.b);
        float stitch=fx==32.?.19:.596;
        albedo*=1.-.046*comb;
        albedo=lerp(albedo,thread,saturate(relief*stitch+hem*stitch*.28));
        rough=lerp(rough,.48,relief*.795);
        spec+=.117*relief;
        tilt+=.028*relief*float2(co,f6);
    }
}
if(fx==35.)
{
    float fibre=.862+.138*abs(sin(CardUV.y*327.824));
    albedo*=fibre;
}
if(fx==36.) {rough=.307+.146*grain.b;spec=.481;}
if(fx==37.) {rough=.246;spec=.58;albedo*=float3(.624,.869,.756);}
if(fx==38.)
{
    // Weathered terracotta, limited to the votive object mentioned in ch. XXXIX.
    float2 localClay=float2(wp.x*.71+wp.z*.59,wp.y*.88+wp.z*.37);
    float fleck=Ink.Sample(InkSampler,float3(localClay*1.029,4.)).r;
    float pit=Ink.Sample(InkSampler,float3(localClay*3.034,7.)).g;
    float loss=smoothstep(.154,.462,fleck+.44*pit);
    float3 clay=float3(.271,.097,.036)*(.517+.891*pit);
    albedo=lerp(albedo*float3(.453,.316,.206),clay,loss*.73);
    rough=.861;spec=.169;tilt+=.447*(float2(fleck,pit)-.33);
}
if(roof)
{
    float2 pitch=CardUV*float2(12.,6.);
    tilt.x+=sin(6.2831853*pitch.x)*.74*(1.-smoothstep(.15,.49,uvFoot.x*12.));
    tilt.y+=.52*(1.-smoothstep(.006,.125,frac(pitch.y)))*(1.-smoothstep(.097,.41,uvFoot.y*6.));
    rough=m==27. ? .33 : .68;
}
float3 upper=Ink.Sample(InkSampler,float3(wp.xz*.15,7.)).rgb;
float basin=Ink.Sample(InkSampler,float3(wp.xz*.247,3.)).r;
float through=Ink.Sample(InkSampler,float3(wp.xy*.121+wp.zy*.31,3.)).r;
bool outdoor=fx==5. || roof || ground || m==3. || m==4. || m==34. || m==24. || m==21. || m==20.;
float exposure=outdoor ? smoothstep(.4,.96,SurfaceN.z) : 0.;
float snowCap=Snow*exposure*smoothstep(.055,.4,upper.r)*smoothstep(.81,.96,openSky);
float wet=Rain*exposure*smoothstep(.61,.992,openSky);
float puddle=(!roof && !turf) ? wet*smoothstep(.32,.52,basin) : 0.;
float3 base=lerp(albedo*colour*(1.-.25*wet),float3(.88,.93,.98),snowCap*.98);
tilt*=nearFade*(1.-puddle*.72)*(1.-snowCap*.65);
""" + FRAME + r"""
OutPacked=float4(saturate(lerp(rough,.21,wet*.76+puddle*.22)),spec+puddle*.18,metalness,
                  saturate(lerp(.34,1.,openSky)*lerp(pore,1.,snowCap)));
OutGlow=float3(0.,0.,0.);
if(fx==2.) OutGlow=min(base*float3(1.5,.87,.25)*(.36+Dusk*4.4),float3(2.7,1.74,.82));
if(fx==6.) OutGlow=base*float3(.96,.65,.34)*(.076+Dusk*.69)*lerp(openSky,1.,.5);
if(fx==7.) OutGlow=base*.24;
if(fx==9.)
{
    float castAmount=clamp((wp.y-.39)*.211,.04,.561);
    float luminosity=.17+castAmount*.59+through*.337;
    OutGlow=base*lerp(float3(.817,.883,.91),float3(1.26,.69,.263),Dusk)*luminosity*(.383+.832*(1.-openSky))*(1.-.54*Rain);
}
return saturate(base);
"""

GOLD=BASIS+CANOPY+r"""
// Keep the five-hundred-twelve pixel painted page for the long view. Close up,
// the matching 1024-pixel signed-distance page supplies the raised gold stroke.
float3 coord=float3(saturate(CardUV),clamp(m,0.,170.));
float3 original=Letters.Sample(LettersSampler,coord).rgb;
float2 fine=CardUV;
float localV=frac(CardUV.y*4.);
float lineV=floor(CardUV.y*4.)*.25+.002;
float green=Letters.SampleLevel(LettersSampler,float3(.002,lineV,coord.z),0.).g;
float cinnabar=Letters.SampleLevel(LettersSampler,float3(.059,lineV+.171,coord.z),0.).r;
float footprint=length(fwidth(CardUV))*1024.;
float sdf=Gilding.Sample(GildingSampler,coord).r-.5;
float edge=clamp(.047+.068*footprint,.069,.39);
float foil=smoothstep(-edge,edge,sdf);
float seal=step(.0546,CardUV.x)*step(CardUV.x,.088)*step(.60,localV)*step(localV,.805);
seal*=step(.022,green)*step(.25,cinnabar);
float3 lacquer=green<.022 ? float3(.022,.012,.009) : float3(.008,.043,.037);
float3 woodUV=float3(CardUV.yx*float2(2.,1.67),0.);
float3 wood=Studio.Sample(StudioSampler,woodUV).rgb*2.;
float4 grooves=Grain.Sample(GrainSampler,woodUV);
float3 leaf=Studio.Sample(StudioSampler,float3(CardUV*18.,11.)).rgb*2.;
float3 gold=float3(.979,.722,.319)*lerp(float3(1.,1.,1.),leaf,.36);
float3 dxu=float3(.00075,0.,0.),dyu=float3(0.,.00075,0.);
float shadow=Gilding.Sample(GildingSampler,coord+float3(.0012,.0015,0.)).r;
float occlusion=1.-smoothstep(.38,.59,shadow)*.56;
float2 slope;
slope.x=Gilding.Sample(GildingSampler,coord+dxu).r-Gilding.Sample(GildingSampler,coord-dxu).r;
slope.y=Gilding.Sample(GildingSampler,coord+dyu).r-Gilding.Sample(GildingSampler,coord-dyu).r;
lacquer=lerp(lacquer,float3(.432,.04,.018),seal)*lerp(float3(1.,1.,1.),wood,.6);
float blend=1.-smoothstep(1.44,6.9,footprint);
float3 base=lerp(original,lerp(lacquer*occlusion,gold,foil),blend)*tint;
float2 tilt=(grooves.gr*float2(-2.,2.)+float2(1.,-1.))*.26;
tilt-=slope*4.35*(1.-smoothstep(.028,.21,abs(sdf)))*blend;
""" + FRAME + r"""
OutPacked=float4(lerp(.51,.314,foil),.57,.61*foil,lerp(.42,1.,openSky));
OutGlow=base*(.158+.156*Dusk);
return saturate(base);
"""

LEAF_SWAY=r"""
float3 wp=float3(WorldCM.y,WorldCM.z,-WorldCM.x)*.01;
float mode=floor(Key.y+.5);
float gust=mode==0. || mode==-4. ? 0. : (1.-saturate(CardUV.y))*(1.+.65*Rain)*(mode<0. ? .098 : 1.);
float east=.029*sin(wp.x*1.73+WindTime*1.65+wp.z*.46)+.025*sin(wp.z*.6+wp.y*.52+WindTime*2.6);
float south=.036*cos(wp.x*1.16+WindTime*1.57);
return float3(-south,east,0.)*100.*gust;
"""
LEAVES=BASIS+r"""
float3 pigment=Ink.Sample(InkSampler,float3(CardUV,clamp(m,0.,69.))).rgb;
float3 base=pigment*pow(tint,2.13);
float patch=.5+.5*sin(wp.x*.66+wp.z*.23+wp.y*.21);
bool woody=fx==-4.;
bool summer=m==41. || (m>43. && m<54.) || fx==-1. || fx==-5. || fx==-6.;
if(summer)
{
    float3 warm=float3(base.g*1.482,base.g*.713,base.b*.61);
    if(fx==-6. || m==49.) warm=float3(base.g*1.82,base.g*1.37,base.b*.39);
    if(fx==-5. || m==45.) warm=float3(max(base.r,base.g*1.75),base.g*.43,base.b*.39);
    base=lerp(base,warm,Autumn*(.56+.42*patch));
}
float2 q=float2(abs(CardUV.x-.5),CardUV.y);
float2 footprint=fwidth(q);
float midrib=1.-smoothstep(0.,.016+footprint.x,q.x);
float angle=frac((q.y+q.x*.513)*11.);
float veins=1.-smoothstep(.01,.09+footprint.y*11.,abs(angle-.5));
float closeUp=1.-smoothstep(.002,.115,length(fwidth(CardUV)));
float back=0.;
if(!woody && m<54.)
{
    if(fx<0. && fx!=-3.) base*=1.+(.36*midrib+.113*veins)*closeUp;
    base*=float3(.84,.891,.89);
    base=lerp(base,float3(.571,.661,.742),Snow*(.26+.46*patch));
    float up=fx<0. ? .26 : .432;
    n=normalize(lerp(n,float3(0.,0.,1.),up));
    back=fx==-3. ? .67 : .46;
}
OutNormal=n;
OutPacked=float4(woody ? .88 : .839-.093*Rain,.157+.041*Rain,0.,.91);
OutGlow=base*(woody ? .012 : .058);
OutScatter=base*back;
return saturate(base);
"""
LEAF_MASK=r"""
return Ink.Sample(InkSampler,float3(CardUV,clamp(floor(Key.x+.5),0.,69.))).a;
"""

HERB_SWAY=r"""
float3 wp=float3(WorldCM.y,WorldCM.z,-WorldCM.x)*.01;
float height=clamp(LocalCM.z*.01,0.,1.65);
float east=sin(wp.x*1.8+wp.z*1.686+WindTime*1.72)*(.048+.051*Rain);
float south=cos(wp.z*.86-wp.x*.32+WindTime*1.223)*.042;
return float3(-south,east,0.)*100.*height*height;
"""
BANK=BASIS+r"""
float3 coord=float3(CardUV,clamp(m,0.,5.));
float4 source=Rock.Sample(RockSampler,coord);
float4 detail=Relief.Sample(ReliefSampler,coord);
float2 tilt=(detail.rg*float2(2.,-2.)+float2(-1.,1.))*.77;
float2 fine=CardUV;
float3 base=source.rgb*tint;
float ore=Ink.Sample(InkSampler,float3(wp.xz*1.61,4.)).g;
float wet=max(.84*Rain,1.-smoothstep(.07,.179+.14*ore,wp.y));
if(m>3.5)
{
    base*=float3(.774,.943,.827);
    base=lerp(base,base*float3(1.43,.81,.55),Autumn*.77);
    wet=.79*Rain;
}
else
{
    base*=float3(.919,.957,.879);
    base=lerp(base,base*float3(.67,.941,.59),smoothstep(.18,.41,ore)*.663);
}
base*=1.-wet*.4;
float snowCap=Snow*smoothstep(.16,.92,SurfaceN.z);
tilt*=1.-.61*snowCap;
base=lerp(base,float3(.8,.877,.955),snowCap);
""" + FRAME + r"""
OutPacked=float4(lerp(clamp(detail.b,.411,.92),.289,wet*.859),.33+wet*.22,0.,detail.a);
OutGlow=base*(m>3.5 ? .074 : .006);
return saturate(base);
"""
HERB=BANK.replace("return saturate(base);","OutScatter=base*.33; return saturate(base);")
HERB_MASK=r"""
return Rock.Sample(RockSampler,float3(CardUV,clamp(floor(Key.x+.5),0.,5.))).a;
"""
CREATURE_MASK=r"""
// World-space 3 mm ordered noise, stable while paused. Do not depend on
// engine-private view uniforms in the shadow or depth material permutations.
float3 cell=floor(WorldCM.xyz*3.33333);
float3 a=frac(cell*.1031);
a+=dot(a,a.yzx+33.33);
float threshold=frac((a.x+a.y)*a.z);
return step(threshold+.00001,saturate(Visibility)) + step(.99999,Visibility);
"""
SHADE=r"""
float4 ink=Ink.Sample(InkSampler,float3(CardUV,clamp(floor(Key.x+.5),0.,69.)));
OutOpacity=saturate(ink.a*VOpacity*2.);
return ink.rgb*"""+unpack_tint()+r""";
"""

GLASS=r"""
float4 sampleColour=Ink.Sample(InkSampler,float3(CardUV,clamp(floor(Key.x+.5),0.,69.)));
float3 tint=sampleColour.rgb*"""+unpack_tint()+r""";
float3 n=normalize(SurfaceN.xyz)*Face;
float rim=pow(1.-saturate(abs(dot(n,ToEye.xyz))),3.7);
float lamp=smoothstep(.08,.25,tint.r-tint.b);
OutOpacity=clamp((.091+.248*rim+.111*lamp)*sampleColour.a*VOpacity*2.,0.,.66);
OutNormal=n;
OutPacked=float4(.132+.058*Rain,.56,0.,1.);
OutGlow=tint*lamp*(.057+.349*Dusk);
return saturate(tint*.52);
"""

MIRROR=r"""
float2 q=CardUV*2.-1.;
float edge=smoothstep(.868,1.,max(abs(q.x),abs(q.y)));
float nearMask=1.-smoothstep(.0009,.015,length(fwidth(CardUV)));
float score=.5+.5*sin(176.*CardUV.x+87.*CardUV.y)*sin(235.*CardUV.x-243.*CardUV.y);
float3 patina=Studio.Sample(StudioSampler,float3(CardUV*float2(.6,1.23),11.)).rgb*1.9922;
float age=saturate(.037+.055*score*nearMask+edge*.24+.12*abs(patina.g-1.));
float3 bronze=lerp(float3(.813,.779,.589),float3(.254,.392,.277),age);
OutNormal=normalize(SurfaceN.xyz)*Face;
OutPacked=float4(.056+.271*age,.57,.963-.21*age,1.);
OutGlow=float3(0.,0.,0.);
return bronze;
"""

WATER=r"""
float2 pos=float2(WorldCM.y,-WorldCM.x)*.01;
float distanceM=PixelCM*.01;
float2 waves=float2(0.,0.);
[unroll] for(int band=0;band<3;++band)
{
    float2 st=band==0 ? pos*.647+float2(.064,-.017)*WindTime : band==1 ? pos.yx*1.937 : pos*4.841;
    float weight=band==0 ? .692 : band==1 ? .29+Rain*.59 : .108;
    float chop=sin(st.y*2.4+st.x*.21);
    [unroll] for(int i=0;i<4;++i)
    {
        float f=float(i)*.86+1.;
        float2 axis=float2(cos(f*1.7),sin(f*1.7));
        waves+=axis*sin(dot(st,axis)*f*2.85+WindTime*(.64+f*.43)+chop)*.015*weight;
    }
}
[branch] if(Rain>.5 && distanceM<29.2)
{
    float2 p=pos*1.523;
    float2 cells=floor(p);
    float2 ripples=float2(0.,0.);
    [unroll] for(int u=-1;u<=1;++u)
    [unroll] for(int v=-1;v<=1;++v)
    {
        float2 id=cells+float2(float(u),float(v));
        float3 h=frac(id.xyx*float3(.1031,.11369,.13787));
        h+=dot(h,h.yzx+19.19);
        float2 seed=frac((h.xx+h.yz)*h.zy);
        float t=frac(WindTime*(.827+.64*seed.x)+seed.y*311.);
        float2 d=p-id-seed;
        float radius=length(d);
        float ring=radius-.665*t;
        float w=1.-smoothstep(.004,.143,abs(ring));
        ripples+=d/(radius+.03)*w*cos(ring*64.)*(1.-t)*.111;
    }
    waves+=ripples*1.06*(1.-smoothstep(13.,28.,distanceM));
}
float3 n=normalize(float3(-waves.y,waves.x,1.));
float3 view=normalize(ToEye.xyz);
float facing=saturate(abs(dot(view,n)));
float fresnel=.039+.91*pow(1.-facing,3.38);
float shore=smoothstep(.016,.77,DistanceFade);
float3 base=lerp(float3(.071,.112,.062),float3(.017,.062,.045),shore);
base*=.67+Ink.Sample(InkSampler,float3(pos*.087,4.)).r*.92;
base*="""+unpack_tint()+r"""*(1.-.28*Rain);
// UE provides the actual reflected scene. Use the sky only as a low energy
// fallback and keep the transmitted scene visible to koi near the surface.
float glint=pow(saturate(dot(reflect(-view,n),SunDir.xyz)),612.)*.207*(1.-Rain);
float trans=lerp(.69,.083,smoothstep(.006,1.,DistanceFade))*(1.-Rain*.42);
OutOpacity=saturate(1.-trans*(1.-fresnel));
OutNormal=n;
OutPacked=float4(.137+.17*Rain,.43,.016,1.);
OutGlow=(SkyTone.rgb*(.046*fresnel)+float3(1.,.807,.544)*glint+base*.113)*(1.-.57*Dusk);
return saturate(base);
"""

# name, program, pixel inputs, separate mask and vertex paths. A bare mask
# never sees the full lighting program during depth-only or shadow passes.
COMMON="CardUV Key VCol WorldCM SurfaceN Face"
PBR="OutNormal:3 OutPacked:4 OutGlow:3"
MASKED_PBR=PBR+" OutScatter:3"
TRANS=PBR+" OutOpacity:1"
DEFS={
    "M_Solid":(SOLID,COMMON+" Dusk Rain Snow Autumn Ink Studio Grain Eaves Drain",PBR),
    "M_Leaves":(LEAVES,COMMON+" Rain Snow Autumn Ink",MASKED_PBR),
    "M_Water":(WATER,"WorldCM VCol PixelCM ToEye DistanceFade Dusk Rain WindTime SunDir SkyTone Ink",TRANS),
    "M_Shade":(SHADE,"CardUV Key VCol VOpacity Ink","OutOpacity:1"),
    "M_Gold":(GOLD,COMMON+" Dusk Letters Gilding Studio Grain Eaves",PBR),
    "M_Glass":(GLASS,"CardUV Key VCol VOpacity SurfaceN Face ToEye Dusk Rain Ink",TRANS),
    "M_Bank":(BANK,COMMON+" Rain Snow Autumn Ink Rock Relief",PBR),
    "M_Herb":(HERB,COMMON+" Rain Snow Autumn Ink Rock Relief",MASKED_PBR),
    "M_Creature":(SOLID,COMMON+" Dusk Rain Snow Autumn Ink Studio Grain Eaves Drain",PBR),
    "M_Mirror":(MIRROR,"CardUV SurfaceN Face Studio",PBR)
}
MASKS={
    "M_Leaves":(LEAF_MASK,"CardUV Key Ink",.416),
    "M_Herb":(HERB_MASK,"CardUV Key Rock",.44),
    "M_Creature":(CREATURE_MASK,"Visibility WorldCM",.5),
}
WIND={
    "M_Leaves":(LEAF_SWAY,"CardUV Key WorldCM WindTime Rain",12.),
    "M_Herb":(HERB_SWAY,"WorldCM LocalCM WindTime Rain",29.),
}
