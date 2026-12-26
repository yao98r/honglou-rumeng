"""Pure HLSL source for the ten Honglou materials. No engine import in this module.
The generated graphs store their own shader text and need no external .ush files.
"""

INPUTS = {
    # Explicit input typing is also used by the standalone D3DCompile test.
    "CardUV":"float2", "Key":"float2", "VCol":"float3", "VOpacity":"float",
    "WorldCM":"float3", "SurfaceN":"float3", "Face":"float", "ToEye":"float3",
    "LocalCM":"float3", "PixelCM":"float", "DistanceFade":"float", "Visibility":"float",
    "Rain":"float", "Rainfall":"float", "Snow":"float", "Autumn":"float", "Dusk":"float", "WindTime":"float",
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
    return "(2.*lerp(("+sample+")/12.92,pow(max((("+sample+")+.055)/1.055,0.),2.4),step(.04045,("+sample+"))))"

BASIS = r"""
float3 wp=float3(WorldCM.y,WorldCM.z,-WorldCM.x)*.01;
float3 n=normalize(SurfaceN.xyz)*Face;
float3 tint=max("""+unpack_tint()+r""",.001);
float m=floor(Key.x+.5);
float fx=floor(Key.y+.5);
"""

SHELTER = r"""
float2 mapUV=saturate((wp.xz+float2(736.,672.))/float2(1472.,1440.));
float4 bay=Eaves.Sample(EavesSampler,mapUV);
float2 eavesHeight=bay.ba*15.9375;
float low=1.-smoothstep(eavesHeight.x-.08,eavesHeight.x+.25,wp.y);
float high=(1.-low)*(1.-smoothstep(eavesHeight.y-.03,eavesHeight.y+.32,wp.y));
float occluder=max(low*bay.r,high*bay.g);
"""
CANOPY = SHELTER + r"""float ceiling=max((eavesHeight.x-wp.y)*low,(eavesHeight.y-wp.y)*high);
float openSky=(1.-occluder*(1.-.21*Dusk))*(1.-saturate(1.-ceiling*.73)*occluder*.34);
"""

# Interpolating an empty texel's zero height with a neighbouring room cuts
# diagonal holes in upper corners. Resolve the nearest full ceiling there.
# The canopy holds two storeys at two cells per metre in the authoring grid.
CEILING_CHECK = r"""
    float2 cells=float2(2944.,2880.);
    float2 tapUV=(floor(mapUV*cells)+.5)/cells;
    float2 roofs=Eaves.SampleLevel(EavesSampler,tapUV,0.).ba;
    float topM=max(roofs.x,roofs.y)*15.9375;
    float shield=step(.1,topM)*(1.-smoothstep(topM-.035,topM+.207,wp.y));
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
else if(m==3.)look=float4(3.,1.83,1.28,.89);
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
else if(m==25.)look=float4(16.,1.74,.94,.19);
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
bool boards=m==22. || m==23.;
bool veneer=(m>=11. && m<=17.) || boards;
bool masonry=m>=18. && m<=25. && !boards;
bool paver=masonry && m>=20.;
bool metal=m==30. || m==31. || fx==4.;
bool ceramic=m==32. || m==39. || m==64. || fx==3.;
bool roof=m==26. || m==27.;
// The entrance and barrel courses have actual rolled geometry and vertex
// colours. Applying the 12-channel roof normal a second time would corrugate them.
bool barrel=m==0. && fx==5.;
if(barrel) look=float4(17.,.12,.28,.145);
float2 cardX=ddx(CardUV), cardY=ddy(CardUV);
float2 uvFoot=abs(cardX)+abs(cardY);
float3 worldX=ddx(WorldCM.xyz), worldY=ddy(WorldCM.xyz);
float2 groundX=float2(worldX.y,-worldX.x)*.01,groundY=float2(worldY.y,-worldY.x)*.01;
float nearFade=1.-smoothstep(2.2,8.7,length(abs(worldX)+abs(worldY)));
float rough=.89, spec=.27, metalness=0.;
if(m==2. || m==3. || m==4.) { rough=m==2. ? .645 : .774; spec=.388; }
if(metal) { rough=.357; spec=.59; metalness=m==30. ? .77 : .64; }
if(ceramic) {rough=.203; spec=.59;}
if(veneer) {rough=m==13. ? .405 : .557; spec=.42;}
if(textile) {rough=.84; spec=.28;}

// Grid dimensions and running bond are the ones painted into Ink. Use the
// inside of a single surveyed stone so its original joints do not cross the
// hand-painted courses. Pick a different cut for each piece, including across
// repeats. Gradients and the tangent frame stay on the continuous UV chart.
float2 fine=ground ? wp.xz*.56+float2(.76,.46) : CardUV*look.y;
float2 surveyUV=fine;
float2 courses=float2(2.,2.), piece=0., keys=0.;
[branch] if(masonry || roof)
{
    if(m==18.) courses=float2(6.,14.);
    if(m==19. || m==24.) courses=float2(6.,12.);
    if(m==20.) courses=float2(3.,6.);
    if(m==21.) courses=float2(4.,4.);
    if(roof) courses=float2(12.,6.);
    float2 row=CardUV*courses;
    if(!roof && m!=21. && m!=25.) row.x+=floor(row.y)*.5;
    float2 cell=floor(row);
    piece=frac(row);
    float3 h=frac(cell.xyx*float3(.1031,.11369,.13787));
    h+=dot(h,h.yzx+19.19);
    keys=frac((h.xx+h.yz)*h.zy);
    float2 centre=float2(.19+.62*keys.x,.102+.2*floor(5.*keys.y));
    float2 extent=roof ? float2(.091,.123) : float2(.277,.122);
    if(m==20.)
    {
        centre=keys.x<.5 ? float2(.578,.461) : float2(.484,.758);
        centre.x+=(keys.y-.5)*.097;
        extent=float2(.285,.147);
    }
    if(m==21.)
    {
        // T_StudioColor[13] has five granite tiles along both axes.
        centre=(floor(5.*keys)+.5)*.2;
        extent=.183;
    }
    if(m==25.) { centre=keys; extent=.695; }
    fine=CardUV*courses*extent;
    surveyUV=centre+(piece-.5)*extent;
    float2 footprint=courses*uvFoot;
    keys=lerp(keys,.5,smoothstep(.151,.616,max(footprint.x,footprint.y)));
}
[branch] if(boards)
{
    float2 row=CardUV*float2(9.,1.);
    float col=floor(row.x);
    keys.x=frac(52.919*frac(col*.10713+floor(wp.y)*.0913));
    row.y+=keys.x*.868;
    keys.y=frac(64.6381*frac(col*.25783+floor(row.y)*.7129+.209));
    piece=frac(row);
    fine=CardUV*float2(1.361,1.056);
    surveyUV=fine+keys;
}

// Each array is a single sampler, independently of its number of layers.
float2 field=0.;
float coarseness=.402;
[branch] if(ground || boards || m==3. || m==4. || (paver && Rain>.33))
{
    float2 span=float2(1472.,1440.);
    field=Drain.SampleGrad(DrainSampler,mapUV,groundX/span,groundY/span).rg;
    coarseness=Ink.SampleGrad(InkSampler,float3(wp.xz*.035,3.),groundX*.035,groundY*.035).x;
}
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
float2 scanDX=ddx(fine),scanDY=ddy(fine);
float3 pigment=Studio.SampleGrad(StudioSampler,float3(surveyUV,look.x),scanDX,scanDY).rgb*1.9922;
float4 grain=Grain.SampleGrad(GrainSampler,float3(surveyUV,look.x),scanDX,scanDY);
float2 secondUV=fine*1.19;
float2 du=scanDX*1.19,dv=scanDY*1.19;
[branch] if(turf || m==10.)
{
    float barkTransition=Ink.SampleGrad(InkSampler,float3(wp.xz*.067,4.),groundX*.067,groundY*.067).r;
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
float joint=0.;
if(m==3. || m==4.)
{
    // Follow the crevices in the surveyed rock. Only a low damp foot or a
    // water margin cools them towards moss green. High ledges keep their ochre.
    float fissure=1.-smoothstep(.74,.925,grain.a);
    float margin=max(field.y,1.-smoothstep(.035,.37,wp.y));
    albedo*=1.-fissure*(float3(.082,.077,.066)+margin*float3(.166,.067,.19));
    rough-=.086*margin*fissure;
}
if(veneer && !boards)
{
    // Satin finish follows open grain even where a fine strand is subpixel.
    float fibre=saturate((1.-grain.a)*2.55);
    rough+=.118*fibre-.044;
    tilt*=1.19;
}

// Satin weave or vessel striations disappear smoothly below the pixel footprint.
float2 lines=fine*(textile ? float2(729.,597.) : veneer ? float2(1793.,14.) : float2(1117.,954.));
float2 resolved=1.-smoothstep(.18,.48,fwidth(lines));
[branch] if(textile || m==29. || veneer || metal || m==32.)
{
    if(veneer) resolved.y=0.;
    float2 strand=sin(lines*6.2831853+float2(.46,.31)*grain.b)*resolved;
    float mark=dot(strand,float2(.5,.5));
    albedo*=1.+mark*(textile ? .137 : .058);
    tilt+=strand*(textile ? .18 : metal ? .026 : .07);
    rough+=.039*mark;
}
[branch] if(masonry)
{
    // Invert the UV Jacobian. A narrow bevel keeps its width in millimetres
    // across a 2.55 m road repeat, a 3.21 m court, a wall and smaller carvings.
    float jac=abs(cardX.x*cardY.y-cardX.y*cardY.x);
    float2 mm=10.*float2(length(worldX*cardY.y-worldY*cardX.y),
                         length(worldY*cardX.x-worldX*cardY.x))/max(jac,1.e-13);
    mm=clamp(mm,40.,16000.);
    float2 pitchMM=mm/courses;
    float2 seam=min(piece,1.-piece)*pitchMM;
    float2 blur=max(.3,.52*mm*uvFoot);
    float gap=paver ? 3.7 : 2.35;
    float lip=paver ? 4.2 : 2.9;
    float2 faceMask=smoothstep(gap-blur,gap+blur,seam);
    float2 bevel=faceMask*(1.-smoothstep(gap+lip*.45-blur,gap+lip+blur,seam));
    float2 visible=smoothstep(30.,74.,pitchMM)*(1.-smoothstep(4.,16.,blur));
    float2 gapMask=(1.-faceMask)*visible*min(1.,gap/blur);
    joint=max(gapMask.x,gapMask.y);
    tilt+=sign(piece-.5)*bevel*visible*(m==25. ? .258 : .407);
    pore*=1.-.42*joint;
    albedo*=1.+(keys.y-.5)*.111-.117*joint;
    // A dressed slab, a fired wall brick and a honed marble have different
    // finishes. Preserve the measured variation around those working means.
    rough=m==25. ? .494 : m==21. ? .609 : m==20. ? .683 : paver ? .731 : .791;
    float meanR=m==25. ? .891 : m==21. ? .544 : m==20. ? .127 : .838;
    rough+=.37*(grain.b-meanR)+.087*(keys.x-.5);
    rough=lerp(rough,.925,joint);
    spec=paver ? .411 : .338;
}
// Boards are 2.95 m per UV tile. The old baked dark bands represented 8 cm gaps.
// Use fine timber grain, very narrow bevels and staggered end joints with smooth pixel filtering.
[branch] if(boards)
{
    float2 toSeam=min(piece,1.-piece)*float2(.32778,2.95);
    float2 size=max(uvFoot*2.95,.00018);
    float2 bevel=1.-smoothstep(.00073,.0018+size*.42,toSeam);
    bevel*=min(1.,.0057/size);
    joint=max(bevel.x,bevel.y);
    float3 oak=m==22.?float3(.173,.084,.041):float3(.218,.098,.048);
    float3 washed=lerp(oak*float3(.79,.73,.702),oak*float3(1.23,1.28,1.38),keys.y);
    float patina=saturate(coarseness*1.23);
    albedo=washed*pow(clamp(pigment,.266,1.714),.863)*(.932+.101*patina);
    albedo*=lerp(1.,.221,joint);
    rough=clamp(.494+.32*(grain.b-.5)+.071*keys.y+.284*joint+.36*(1.-grain.a),.352,.958);
    spec=.438;
    pore*=1.-.484*joint;
    tilt=.84*tilt+sign(piece-.5)*bevel*(1.-bevel)*.96;
}
[branch] if(fx>=31. && fx<=33.)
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
[branch] if(fx==38.)
{
    // Weathered terracotta, limited to the votive object mentioned in ch. XXXIX.
    float2 localClay=float2(wp.x*.71+wp.z*.59,wp.y*.88+wp.z*.37);
    float2 clayX=float2(dot(groundX,float2(.71,.59)),worldX.z*.0088+groundX.y*.37);
    float2 clayY=float2(dot(groundY,float2(.71,.59)),worldY.z*.0088+groundY.y*.37);
    float fleck=Ink.SampleGrad(InkSampler,float3(localClay*1.029,4.),clayX*1.029,clayY*1.029).r;
    float pit=Ink.SampleGrad(InkSampler,float3(localClay*3.034,7.),clayX*3.034,clayY*3.034).g;
    float loss=smoothstep(.154,.462,fleck+.44*pit);
    float3 clay=float3(.271,.097,.036)*(.517+.891*pit);
    albedo=lerp(albedo*float3(.453,.316,.206),clay,loss*.73);
    rough=.861;spec=.169;tilt+=.447*(float2(fleck,pit)-.33);
}
[branch] if(roof)
{
    float2 pitch=CardUV*float2(12.,6.);
    float2 resolvedTile=1.-smoothstep(float2(.15,.097),float2(.49,.41),uvFoot*float2(12.,6.));
    float2 rib=float2(sin(6.2831853*pitch.x),cos(6.2831853*pitch.x));
    float lap=(1.-smoothstep(.006,.094,frac(pitch.y)))*resolvedTile.y;
    tilt.x+=rib.x*(.72+.15*rib.y)*resolvedTile.x;
    tilt.y+=.46*lap;
    joint=saturate(lap+.32*(1.-rib.y)*resolvedTile.x);
    rough=(m==27. ? .318 : .606)+.103*joint+.38*(grain.b-.838)+.071*(keys.x-.5);
    albedo*=1.+.094*(keys.y-.5);
    spec=m==27. ? .478 : .367;
    pore*=1.-lap*.145;
}
if(barrel) { rough=.485+.38*(grain.b-.838); spec=.428; }
float3 base=albedo*colour;
if(m==25. || m==2.)
{
    // Roll off pale veins before the base-colour clamp, without hue shifts.
    float peak=max(base.r,max(base.g,base.b));
    base/=1.+.72*max(peak-.421,0.);
}
bool outdoor=fx==5. || roof || ground || masonry || (m>=2. && m<=4.) || m==34.;
float up=saturate(SurfaceN.z);
// RG encodes the room's shade, not a direct percentage of open sky.
// Illumination and Dusk must have no effect on the rain shadow.
float exposure=outdoor ? 1.-smoothstep(.012,.115,occluder) : 0.;
[branch] if(Rain+Snow>0. && exposure>0. && max(bay.r,bay.g)>.012)
{
""" + CEILING_CHECK + r"""
    exposure*=1.-shield;
}
float wet=0.,puddle=0.,snowCap=0.;
[branch] if(Rain>0. && exposure>0.)
{
    // Low pores, tile laps and joints are the last to dry. No standing water
    // on timber, grass, rounded stones, sloped roofs or narrow trim.
    float retention=saturate(joint+(1.-grain.a)*1.66);
    float film=saturate(Rain*exposure*smoothstep(.025,.764,up));
    wet=film+film*(1.-film)*retention*.83;
    float absorb=turf ? .183 : (roof || barrel || veneer) ? .207 : .321;
    base*=1.-wet*(absorb+.103*retention);
    float satin=turf ? .615 : (ground || m==3. || m==4. || m==34.) ? .421 : .296;
    rough=lerp(rough,satin+.114*joint,wet*.853);
    spec=lerp(spec,.325,wet*.75);
    [branch] if(paver && up>.966 && wet>.33)
    {
        float basin=Ink.SampleGrad(InkSampler,float3(wp.xz*.247,3.),groundX*.247,groundY*.247).r;
        float fill=basin+.29*(coarseness-.402)+.062*(keys.x-.5)+.032*field.y;
        puddle=smoothstep(.33,.962,wet)*smoothstep(.966,.998,up)
              *smoothstep(.611-.149*wet,.682-.149*wet,fill);
        rough=lerp(rough,.135,puddle);
        spec=lerp(spec,.258,puddle);
        base*=1.-.082*puddle;
    }
}
[branch] if(Snow>0. && exposure>0.)
{
    float3 upper=Ink.SampleGrad(InkSampler,float3(wp.xz*.15,7.),groundX*.15,groundY*.15).rgb;
    float settle=Snow*exposure*smoothstep(.311,.938,up);
    snowCap=saturate(settle*(.824+.209*smoothstep(.619,.88,upper.r)+.063*joint));
    base=lerp(base,float3(.858,.912,.967)*(.763+.245*upper.g),snowCap);
    rough=lerp(rough,.866,snowCap);
    spec=lerp(spec,.293,snowCap);
}
tilt*=nearFade*(1.-puddle*.846)*(1.-snowCap*.688);
""" + FRAME + r"""
OutPacked=float4(saturate(rough),spec,metalness,
                  saturate(lerp(.34,1.,openSky)*lerp(pore,1.,snowCap)));
OutGlow=float3(0.,0.,0.);
if(fx==2.) OutGlow=min(base*float3(1.5,.87,.25)*(.36+Dusk*4.4),float3(2.7,1.74,.82));
if(fx==6.) OutGlow=base*float3(.96,.65,.34)*(.076+Dusk*.69)*lerp(openSky,1.,.5);
if(fx==7.) OutGlow=base*.24;
float2 skyPane=wp.xy*.121+wp.zy*.31;
float2 paneX=ddx(skyPane), paneY=ddy(skyPane);
[branch] if(fx==9.)
{
    float through=Ink.SampleGrad(InkSampler,float3(skyPane,3.),paneX,paneY).r;
    float castAmount=clamp((wp.y-.39)*.211,.04,.561);
    float luminosity=.17+castAmount*.59+through*.337;
    OutGlow=base*lerp(float3(.817,.883,.91),float3(1.26,.69,.263),Dusk)*luminosity*(.383+.832*(1.-openSky))*(1.-.54*Rainfall);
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

RAIN_SHADOW = r"""
float outdoors=1.;
[branch] if(Rain+Snow>0.)
{
    float2 mapUV=saturate((wp.xz+float2(736.,672.))/float2(1472.,1440.));
""" + CEILING_CHECK + r"""
    outdoors=1.-shield;
}
float damp=Rain*outdoors;
"""

LEAF_SWAY=r"""
float3 wp=float3(WorldCM.y,WorldCM.z,-WorldCM.x)*.01;
float mode=floor(Key.y+.5);
float gust=mode==0. || mode==-4. ? 0. : (1.-saturate(CardUV.y))*(1.+.65*Rainfall)*(mode<0. ? .098 : 1.);
float east=.029*sin(wp.x*1.73+WindTime*1.65+wp.z*.46)+.025*sin(wp.z*.6+wp.y*.52+WindTime*2.6);
float south=.036*cos(wp.x*1.16+WindTime*1.57);
return float3(-south,east,0.)*100.*gust;
"""
LEAVES=BASIS+RAIN_SHADOW+r"""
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
    base=lerp(base,float3(.571,.661,.742),Snow*outdoors*(.26+.46*patch));
    float up=fx<0. ? .26 : .432;
    n=normalize(lerp(n,float3(0.,0.,1.),up));
    back=fx==-3. ? .67 : .46;
}
OutNormal=n;
OutPacked=float4(woody ? .88 : .839-.093*damp,.157+.041*damp,0.,.91);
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
float east=sin(wp.x*1.8+wp.z*1.686+WindTime*1.72)*(.048+.051*Rainfall);
float south=cos(wp.z*.86-wp.x*.32+WindTime*1.223)*.042;
return float3(-south,east,0.)*100.*height*height;
"""
BANK=BASIS+RAIN_SHADOW+r"""
float3 coord=float3(CardUV,clamp(m,0.,5.));
float4 source=Rock.Sample(RockSampler,coord);
float4 detail=Relief.Sample(ReliefSampler,coord);
float2 tilt=(detail.rg*float2(2.,-2.)+float2(-1.,1.))*.77;
float2 fine=CardUV;
float3 base=source.rgb*tint;
float ore=Ink.Sample(InkSampler,float3(wp.xz*1.61,4.)).g;
float shore=1.-smoothstep(.07,.179+.14*ore,wp.y);
float wet=max(damp*(.39+.61*smoothstep(.04,.83,SurfaceN.z)),shore);
if(m>3.5)
{
    base*=float3(.774,.943,.827);
    base=lerp(base,base*float3(1.43,.81,.55),Autumn*.77);
    wet=.79*damp;
}
else
{
    base*=float3(.919,.957,.879);
    base=lerp(base,base*float3(.67,.941,.59),smoothstep(.18,.41,ore)*.663);
}
base*=1.-wet*(.31+.121*(1.-detail.a));
float snowCap=Snow*outdoors*smoothstep(.16,.92,SurfaceN.z);
if(m<3.5) snowCap*=1.-.924*shore;
tilt*=(1.-.61*snowCap)*(1.-.16*wet);
base=lerp(base,float3(.8,.877,.955),snowCap);
""" + FRAME + r"""
float wetRough=lerp(clamp(detail.b,.411,.92),.289,wet*.859);
OutPacked=float4(lerp(wetRough,.866,snowCap),lerp(.364,.281,wet),0.,lerp(detail.a,1.,snowCap));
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
// Lanterns and display cases do not acquire a global film in sheltered rooms.
OutPacked=float4(.132,.56,0.,1.);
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
    float weight=band==0 ? .692 : band==1 ? .29+Rainfall*.59 : .108;
    float chop=sin(st.y*2.4+st.x*.21);
    [unroll] for(int i=0;i<4;++i)
    {
        float f=float(i)*.86+1.;
        float2 axis=float2(cos(f*1.7),sin(f*1.7));
        waves+=axis*sin(dot(st,axis)*f*2.85+WindTime*(.64+f*.43)+chop)*.015*weight;
    }
}
[branch] if(Rainfall>.001 && distanceM<28.)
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
    waves+=ripples*(1.06*Rainfall)*(1.-smoothstep(13.,28.,distanceM));
}
float3 n=normalize(float3(-waves.y,waves.x,1.));
float3 view=normalize(ToEye.xyz);
float facing=saturate(abs(dot(view,n)));
float fresnel=.039+.91*pow(1.-facing,3.38);
float shore=smoothstep(.016,.77,DistanceFade);
float3 base=lerp(float3(.071,.112,.062),float3(.017,.062,.045),shore);
base*=.67+Ink.Sample(InkSampler,float3(pos*.087,4.)).r*.92;
base*="""+unpack_tint()+r"""*(1.-.28*Rainfall);
// UE provides the actual reflected scene. Use the sky only as a low energy
// fallback and keep the transmitted scene visible to koi near the surface.
float glint=pow(saturate(dot(reflect(-view,n),SunDir.xyz)),612.)*.207*(1.-Rainfall);
float trans=lerp(.69,.083,smoothstep(.006,1.,DistanceFade))*(1.-Rainfall*.42);
OutOpacity=saturate(1.-trans*(1.-fresnel));
OutNormal=n;
OutPacked=float4(.137+.17*Rainfall,.43,.016,1.);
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
    "M_Solid":(SOLID,COMMON+" Dusk Rain Rainfall Snow Autumn Ink Studio Grain Eaves Drain",PBR),
    "M_Leaves":(LEAVES,COMMON+" Rain Snow Autumn Ink Eaves",MASKED_PBR),
    "M_Water":(WATER,"WorldCM VCol PixelCM ToEye DistanceFade Dusk Rainfall WindTime SunDir SkyTone Ink",TRANS),
    "M_Shade":(SHADE,"CardUV Key VCol VOpacity Ink","OutOpacity:1"),
    "M_Gold":(GOLD,COMMON+" Dusk Letters Gilding Studio Grain Eaves",PBR),
    "M_Glass":(GLASS,"CardUV Key VCol VOpacity SurfaceN Face ToEye Dusk Ink",TRANS),
    "M_Bank":(BANK,COMMON+" Rain Snow Autumn Ink Rock Relief Eaves",PBR),
    "M_Herb":(HERB,COMMON+" Rain Snow Autumn Ink Rock Relief Eaves",MASKED_PBR),
    "M_Creature":(SOLID,COMMON+" Dusk Rain Rainfall Snow Autumn Ink Studio Grain Eaves Drain",PBR),
    "M_Mirror":(MIRROR,"CardUV SurfaceN Face Studio",PBR)
}
MASKS={
    "M_Leaves":(LEAF_MASK,"CardUV Key Ink",.416),
    "M_Herb":(HERB_MASK,"CardUV Key Rock",.44),
    "M_Creature":(CREATURE_MASK,"Visibility WorldCM",.5),
}
WIND={
    "M_Leaves":(LEAF_SWAY,"CardUV Key WorldCM WindTime Rainfall",12.),
    "M_Herb":(HERB_SWAY,"WorldCM LocalCM WindTime Rainfall",29.),
}
