#include "RubySeason.h"

#include "RubyAtmosphereState.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

DEFINE_LOG_CATEGORY_STATIC(LogRubySeason, Log, All);

ARubySeason::ARubySeason()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SeasonOrigin")));
    // Hard references on the CDO ensure engine primitives make it into a cooked build.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    ParticleQuad=PlaneAsset.Object;
    SkySphere=SphereAsset.Object;
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
}

void ARubySeason::Retain(UObject* Object, const FString& Label)
{
    if (Object) RetainedAssets.Add(Object);
    else
    {
        State->bComplete=false;
        UE_LOG(LogRubySeason,Error,TEXT("Missing seasonal asset/data: %s"),*Label);
    }
}

bool ARubySeason::Initialize(const TSharedPtr<FJsonObject>& Garden, const TMap<FString,UStaticMesh*>& Models)
{
    if (State.IsValid()) return State->bInitialized && State->bComplete;
    if (!Garden.IsValid() || !GetWorld())
    {
        UE_LOG(LogRubySeason,Error,TEXT("Initialize needs garden.json and a world"));
        return false;
    }
    SetActorTransform(FTransform::Identity);
    State=MakeShared<FRubySeasonRuntime>();
    SetupLights(*Garden);
    SetupWildlife(*Garden,Models);
    SetupAir();
    SetupMeadow();
    SetupAudio(*Garden);
    State->bInitialized=true;
    ApplyTime();
    SetActorTickEnabled(true);
    UE_LOG(LogRubySeason,Display,TEXT("Loaded %d lanterns, %d windows, %d sites, %d sounds, complete=%d"),
        State->Lamps.Num(),State->Panes.Num(),State->Sites.Num(),State->Waves.Num(),int32(State->bComplete));
    return State->bComplete;
}

void ARubySeason::EndPlay(const EEndPlayReason::Type Reason)
{
    if (State.IsValid())
    {
        for (UAudioComponent* C : State->Loops) if (IsValid(C)) C->Stop();
        for (UAudioComponent* C : State->Voices) if (IsValid(C)) C->Stop();
        State.Reset();
    }
    RetainedAssets.Reset();
    Super::EndPlay(Reason);
}

void ARubySeason::SetView(const FVector& EyeCm, bool bIndoor, bool bMenu)
{
    if (!State || EyeCm.ContainsNaN()) return;
    FRubySeasonRuntime& S=*State;
    S.Eye=RubyAir::Author(EyeCm);
    S.bView=true;
    if (S.bIndoor!=bIndoor || S.bMenu!=bMenu) S.SoundWait=S.LightWait=0;
    S.bIndoor=bIndoor;
    S.bMenu=bMenu;
}

void ARubySeason::SetWindow(int32 JsonIndex, float OpenFraction)
{
    if (State && State->Panes.IsValidIndex(JsonIndex))
        State->Panes[JsonIndex].Open=FMath::Clamp(OpenFraction,0.f,1.f);
}

void ARubySeason::SetTime(int32 Hour, int32 Climate, int32 Mode, double Passage)
{
    if (!State) return;
    auto& S=*State;
    Hour=FMath::Clamp(Hour,0,3);
    Climate=FMath::Clamp(Climate,0,4);
    Mode=FMath::Clamp(Mode,0,int32(RubyWeather::Variable));
    const auto NewSky=RubyWeather::Sample(Climate,Mode,Passage);
    const bool bChanged=Mode!=S.Mode || Climate!=S.Season;
    const bool bHour=Hour!=S.Hour;
    if (!bChanged && !bHour && NewSky==S.SkyGoal) return;
    S.Hour=Hour;
    S.Season=Climate;
    S.Mode=Mode;
    S.SkyGoal=NewSky;
    // Cross-fade a manual selection from the current mixture, even on rapid clicks.
    // The opening menu, scripted camera cuts and unmodified legacy shots start settled.
    if (bChanged)
    {
        S.SkyFrom=S.SkyNow;
        S.SkyBlend=(S.OldKey<0 || S.SkyNow==NewSky || Mode==RubyWeather::Follow) ? 1.f : 0.f;
    }
    if (S.SkyBlend>=1.f) S.SkyNow=NewSky;
    if (bHour || bChanged)
    {
        S.SkyWait=0.f;
        ApplyTime(bHour || S.SkyBlend>=1.f);
    }
    else S.bSkyDirty=true;
}

void ARubySeason::SetQuality(int32 Level)
{
    if (!State) return;
    Level=FMath::Clamp(Level,0,3);
    if (Level==State->Quality) return;
    State->Quality=Level;
    ApplyTime();
}

void ARubySeason::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!State || !FMath::IsFinite(DeltaSeconds)) return;
    FRubySeasonRuntime& S=*State;
    if (!S.bView)
    {
        const APlayerCameraManager* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
        if (!Camera) return;
        S.Eye=RubyAir::Author(Camera->GetCameraLocation());
    }
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,1.f);
    S.Time+=Dt;
    S.SkyWait-=Dt;
    if (S.SkyBlend<1.f || S.bSkyDirty || S.bRecapture)
    {
        S.SkyBlend=FMath::Min(1.f,S.SkyBlend+Dt/2.8f);
        if (S.SkyWait<=0.f)
        {
            S.SkyWait=.075f;
            S.SkyNow=RubyWeather::Mix(S.SkyFrom,S.SkyGoal,RubyWeather::Ease(S.SkyBlend));
            ApplyTime(S.SkyBlend>=1.f && !S.bSkyDirty);
            S.bSkyDirty=false;
        }
    }
    TickLights(Dt);
    TickWildlife(Dt);
    TickMeadow();
    TickAudio(Dt);
}

void ARubySeason::SetupLights(const FJsonObject& Garden)
{
    FRubySeasonRuntime& S=*State;
    S.Sun=RubyAir::New<UDirectionalLightComponent>(this);
    S.Sun->SetCastShadows(true);
    S.Sun->RegisterComponent();
    S.Sky=RubyAir::New<USkyLightComponent>(this);
    S.Sky->SkyDistanceThreshold=150000.f;
    S.Sky->bLowerHemisphereIsBlack=true;
    S.Sky->RegisterComponent();
    S.Haze=RubyAir::New<UExponentialHeightFogComponent>(this);
    S.Haze->SetFogHeightFalloff(.18f);
    S.Haze->SetFogCutoffDistance(140000.f);
    S.Haze->SetStartDistance(600.f);
    S.Haze->SetVolumetricFogDistance(5600.f);
    S.Haze->SetVolumetricFogScatteringDistribution(.52f);
    S.Haze->RegisterComponent();

    S.Post=RubyAir::New<UPostProcessComponent>(this);
    S.Post->bUnbound=true;
    S.Post->Priority=1.f;
    FPostProcessSettings& PP=S.Post->Settings;
    PP.bOverride_AutoExposureMethod=true; PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true; PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;
    PP.bOverride_WhiteTemp=true;
    PP.bOverride_BloomIntensity=true;
    PP.bOverride_BloomThreshold=true; PP.BloomThreshold=1.14f;
    PP.bOverride_AmbientOcclusionIntensity=true;
    PP.bOverride_AmbientOcclusionRadius=true; PP.AmbientOcclusionRadius=91.f;
    PP.bOverride_AmbientOcclusionRadiusInWS=true; PP.AmbientOcclusionRadiusInWS=true;
    PP.bOverride_ColorSaturation=true; PP.ColorSaturation=FVector4(1.,1.,1.,.959);
    PP.bOverride_ColorContrast=true; PP.ColorContrast=FVector4(1.,1.,1.,.967);
    PP.bOverride_ColorGamma=true; PP.ColorGamma=FVector4(1.,1.,1.,1.041);
    S.Post->RegisterComponent();

    S.Climate=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Honglou/Materials/MPC_Season.MPC_Season"));
    Retain(S.Climate,TEXT("MPC_Season"));
    S.Quad=ParticleQuad.Get();
    Retain(S.Quad,TEXT("Engine Plane"));
    UStaticMesh* Sphere=SkySphere.Get();
    Retain(Sphere,TEXT("Engine Sphere"));
    UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Honglou/Materials/M_RubySky.M_RubySky"));
    Retain(Base,TEXT("M_RubySky"));
    for (int32 I=0;I<6;++I)
    {
        const FString Key=FString::Printf(TEXT("/Game/Honglou/Skies/T_RubySky_%d.T_RubySky_%d"),I,I);
        S.Hemispheres[I]=LoadObject<UTexture2D>(nullptr,*Key);
        Retain(S.Hemispheres[I],Key);
    }
    if (Base && Sphere)
    {
        S.Dome=RubyAir::New<UStaticMeshComponent>(this);
        S.Dome->SetStaticMesh(Sphere);
        S.Dome->SetGenerateOverlapEvents(false);
        S.Dome->SetCanEverAffectNavigation(false);
        S.Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        S.Dome->SetCastShadow(false);
        S.Dome->SetWorldScale3D(FVector(8000.));
        S.SkyMat=UMaterialInstanceDynamic::Create(Base,this);
        S.Dome->SetMaterial(0,S.SkyMat);
        S.Dome->RegisterComponent();
    }
    for (UPointLightComponent*& C : S.Candles)
    {
        C=RubyAir::New<UPointLightComponent>(this);
        C->SetVisibility(false);
        C->SetIntensityUnits(ELightUnits::Lumens);
        C->SetCastShadows(false);
        C->SetLightColor(RubyAir::HexColor(TEXT("ffbc6c")));
        C->SetSourceRadius(4.75f);
        C->SetSpecularScale(.42f);
        C->SetVolumetricScatteringIntensity(.14f);
        C->RegisterComponent();
    }
    for (USpotLightComponent*& C : S.Beams)
    {
        C=RubyAir::New<USpotLightComponent>(this);
        C->SetVisibility(false);
        C->SetIntensityUnits(ELightUnits::Lumens);
        C->SetCastShadows(false);
        C->SetAttenuationRadius(535.f);
        C->SetInnerConeAngle(32.f);
        C->SetOuterConeAngle(77.f);
        C->SetSourceRadius(30.5f);
        C->SetSpecularScale(.41f);
        C->SetVolumetricScatteringIntensity(.21f);
        C->RegisterComponent();
    }

    for (const auto& V : RubyAir::Rows(Garden,TEXT("fires")))
    {
        const auto& E=V->AsArray();
        if (E.Num()<5) continue;
        const FVector P=RubyAir::Point(E,0);
        const int32 I=S.Lamps.Add(RubyAir::FLamp{P,float(E[4]->AsNumber())});
        S.LampCells.FindOrAdd(RubyAir::Cell(P.X,P.Z)).Add(I);
    }
    const auto& Sashes=RubyAir::Rows(Garden,TEXT("sashes"));
    for (const auto& V : RubyAir::Rows(Garden,TEXT("windows")))
    {
        const int32 I=S.Panes.AddDefaulted();
        const auto& E=V->AsArray();
        if (E.Num()<6) continue;
        RubyAir::FPane& Pane=S.Panes[I];
        const double A=E[5]->AsNumber();
        Pane.Axis=FVector(-FMath::Sin(A),0.,-FMath::Cos(A));
        Pane.P=RubyAir::Point(E,0)+FVector(0,.146,0)+Pane.Axis*.211;
        Pane.Strength=FMath::Clamp(float(E[3]->AsNumber())*.308f,.62f,1.32f);
        if (Sashes.IsValidIndex(I) && Sashes[I]->AsArray().Num()>=4)
            Pane.Paper=float(Sashes[I]->AsArray()[3]->AsNumber());
        S.PaneCells.FindOrAdd(RubyAir::Cell(Pane.P.X,Pane.P.Z)).Add(I);
    }
    if (S.Lamps.IsEmpty() || S.Panes.IsEmpty() || S.Panes.Num()!=Sashes.Num())
        Retain(nullptr,TEXT("garden.fires/windows/sashes"));
}

void ARubySeason::ApplyTime(bool bCapture)
{
    FRubySeasonRuntime& S=*State;
    const int32 H=S.Hour, Q=S.Quality;
    static const float Dusks[]={.12f,0,.22f,1};
    static const FVector SunDirs[]={{.69,.429,-.63},{-.541,.847,.42},{-.75,.38,-.581},{.37,.76,-.72}};
    static const TCHAR* Warm[]={TEXT("ffe1b7"),TEXT("ffefda"),TEXT("ffbc84"),TEXT("c4d6ff")};
    static const TCHAR* Light[]={TEXT("c3d7da"),TEXT("c7d9ec"),TEXT("ecd2bf"),TEXT("829ecd")};
    static const TCHAR* Low[]={TEXT("ffe6c1"),TEXT("faefd9"),TEXT("ffcd98"),TEXT("465576")};
    static const TCHAR* High[]={TEXT("6b9eaa"),TEXT("4c91b1"),TEXT("9186a3"),TEXT("142745")};
    static const TCHAR* Tint[]={TEXT("ffead3"),TEXT("fffbf1"),TEXT("ffd1a3"),TEXT("f6f8ff"),TEXT("c3d1df"),TEXT("dee3ec")};
    static const float EV[]={1.5f,1.22f,1.97f,1.27f,1.17f,1.17f};
    static const float SunPower[]={2.49f,2.71f,2.46f,.446f}, Fill[]={.481f,.531f,.424f,.26f};
    static const float End[]={141,171,164,135}, Gain[]={.78f,1,1.1f,1.1f};
    static const float Mist[]={.00252f,.00121f,.00206f,.0017f}, HazePower[]={.747f,.739f,.698f,.375f};
    static const float CameraEV[]={1.057f,.962f,1.056f,1.267f}, WindowEV[]={1.09f,1.51f,1.13f,.412f};
    static const float Shadow[]={46,78,107,126}, Angle[]={0,.41f,.582f,.744f};
    // Peaks in the original six upper-hemisphere captures. Normalised altitude and azimuth.
    static const float Peaks[][2]={{.224121094f,.600219727f},{.531738281f,.595092773f},{.212402344f,.600219727f},
                                     {.674316406f,.60144043f},{.256347656f,.58190918f},{.082519531f,.616821289f}};
    S.Dusk=Dusks[H];
    const auto& V=S.SkyNow;
    S.Rain=V.Rainfall;
    S.Snow=V.Snowfall;
    S.Precip=RubyWeather::Particle(S.Season,V);
    const float GreyMix=FMath::Clamp(V.Cover*.94f+V.Veil*.12f,0.f,1.f);
    S.Autumn=S.Season==2 ? 1.f : 0.f;
    const FLinearColor Grey=RubyAir::HexColor(H==3 ? TEXT("34415a") : TEXT("b4c2c7"));
    const FLinearColor Horizon=FMath::Lerp(RubyAir::HexColor(Low[H]),Grey,GreyMix*.88f);
    const FLinearColor Zenith=FMath::Lerp(RubyAir::HexColor(High[H]),Grey,GreyMix*.86f);
    const FLinearColor Cloud=FMath::Lerp(FMath::Lerp(Horizon,FLinearColor::White,H==3 ? 0.f : .55f),Grey,GreyMix);
    const FVector Dir=RubyAir::ToCm(SunDirs[H]).GetSafeNormal();
    const int32 K=H;
    constexpr int32 CloudIndex=4;
    const FLinearColor SunTint=RubyAir::HexColor(Tint[K]);
    if (S.SkyMat)
    {
        if (S.Hemispheres[K]) S.SkyMat->SetTextureParameterValue(TEXT("SkyPage"),S.Hemispheres[K]);
        if (S.Hemispheres[CloudIndex]) S.SkyMat->SetTextureParameterValue(TEXT("CloudPage"),S.Hemispheres[CloudIndex]);
        if (S.Hemispheres[5]) S.SkyMat->SetTextureParameterValue(TEXT("SnowPage"),S.Hemispheres[5]);
        S.SkyMat->SetScalarParameterValue(TEXT("SnowCloud"),V.Snowfall);
        S.SkyMat->SetScalarParameterValue(TEXT("Overcast"),V.Cover);
        S.SkyMat->SetScalarParameterValue(TEXT("Veil"),V.Veil);
        S.SkyMat->SetVectorParameterValue(TEXT("CloudSettings"),FLinearColor(Peaks[CloudIndex][0],
            Peaks[CloudIndex][1],EV[CloudIndex]*(H==3 ? .091f : (H==1 ? 1.f : .78f))));
        S.SkyMat->SetVectorParameterValue(TEXT("Horizon"),Horizon);
        S.SkyMat->SetVectorParameterValue(TEXT("CloudTint"),Cloud);
        S.SkyMat->SetVectorParameterValue(TEXT("SolarTint"),SunTint);
        S.SkyMat->SetVectorParameterValue(TEXT("SunVector"),RubyAir::Vec(Dir));
        S.SkyMat->SetVectorParameterValue(TEXT("SkySettings"),FLinearColor(Peaks[K][0],Peaks[K][1],EV[K]));
        S.SkyMat->SetScalarParameterValue(TEXT("Drift"),(K==1 || K>=4) ? .026f : 0.f);
        S.SkyMat->SetScalarParameterValue(TEXT("Disc"),(1.f-.83f*S.Dusk)*FMath::Max(0.f,1.f-1.31f*GreyMix));
    }
    if (S.Climate)
    {
        if (auto* M=GetWorld()->GetParameterCollectionInstance(S.Climate))
        {
            M->SetScalarParameterValue(TEXT("Dusk"),S.Dusk);
            M->SetScalarParameterValue(TEXT("Rain"),V.Wet);
            M->SetScalarParameterValue(TEXT("Rainfall"),V.Rainfall);
            M->SetScalarParameterValue(TEXT("Snow"),V.Frost);
            M->SetScalarParameterValue(TEXT("Autumn"),S.Autumn);
            M->SetScalarParameterValue(TEXT("Weather"),float(RubyWeather::Season(S.Season)));
            M->SetVectorParameterValue(TEXT("SunDir"),RubyAir::Vec(Dir));
            M->SetVectorParameterValue(TEXT("SkyTone"),FMath::Lerp(Horizon,Zenith,.71f));
        }
    }

    // Convert diffuse irradiance to lux, keeping the original relative powers.
    S.Sun->SetWorldRotation((-Dir).Rotation());
    S.Sun->SetDynamicShadowCascades(Q==0 ? 2 : 4);
    S.Sun->SetDynamicShadowDistanceMovableLight(Shadow[Q]*100.f);
    S.Sun->SetLightSourceAngle(Angle[Q]+GreyMix*2.4f);
    S.Sun->SetLightColor(FMath::Lerp(RubyAir::HexColor(Warm[H]),RubyAir::HexColor(TEXT("c7d5e4")),GreyMix*.72f));
    S.Sun->SetIntensity(UE_PI*SunPower[H]*(1.f-.86f*GreyMix+.22f*S.Snow));
    S.Sky->SetLightColor(FMath::Lerp(RubyAir::HexColor(Light[H]),Grey,GreyMix*.45f));
    // The night dome has a lower measured radiance, so compensate when sampling it for fill.
    // The courtyard floor returns a diffuse warm bounce even below a deep roof.
    const float Bounce=(H==3?.022f:.162f)*(1.f-.49f*S.Rain+.34f*S.Snow);
    S.Sky->SetLowerHemisphereColor(FLinearColor(Bounce*1.15f,Bounce,Bounce*.82f));
    S.Sky->SetIntensity((H==3 ? 5.3f : 2.48f)*(Fill[H]+GreyMix*.136f+S.Snow*.041f));
    if (bCapture) S.Sky->RecaptureSky();
    S.bRecapture=!bCapture;
    const float Reach=End[H]*(1.f-.25f*S.Rain-.10f*S.Snow)*Gain[Q]/(1.f+2.86f*V.Veil);
    S.Haze->SetFogDensity(5.5f/Reach);
    S.Haze->SetFogMaxOpacity(.88f+.111f*V.Veil);
    S.Haze->SetFogInscatteringColor(FMath::Lerp(Horizon,Zenith,.29f)*HazePower[H]);
    S.Haze->SetVolumetricFog(Q>=2);
    S.Haze->SetVolumetricFogAlbedo(Horizon.ToFColor(true));
    S.Haze->SetVolumetricFogExtinctionScale(220.f*(Mist[H]+S.Rain*.0012f+S.Snow*.0011f+V.Veil*.0053f));
    // The dawn and dusk captures are already warm. White balance is deliberately
    // restrained to prevent paper windows and flame-lit silk from turning orange.
    static const float Kelvin[]={6450.f,6500.f,6250.f,6720.f};
    S.Post->Settings.WhiteTemp=FMath::Lerp(Kelvin[H],6700.f,S.Rain*.48f);
    S.OutdoorEV=FMath::Log2(CameraEV[H]+.16f*S.Rain)-.18f;
    S.Post->Settings.AutoExposureBias=S.OutdoorEV+S.IndoorMix*(H==3 ? .866f : 1.22f);
    S.Post->Settings.BloomIntensity=Q>0 ? .361f : 0.f;
    S.Post->Settings.AmbientOcclusionIntensity=Q>0 ? .85f : 0.f;
    S.WindowTone=FMath::Lerp(RubyAir::HexColor(Warm[H]),RubyAir::HexColor(Light[H]),.45f+S.Rain*.48f);
    S.Exposure=WindowEV[H]*(1.f-S.Rain*.35f);
    if (bCapture) S.SoundWait=S.LightWait=0;
}

void ARubySeason::TickLights(float Dt)
{
    FRubySeasonRuntime& S=*State;
    if (S.Climate)
        if (auto* M=GetWorld()->GetParameterCollectionInstance(S.Climate))
            M->SetScalarParameterValue(TEXT("WindTime"),float(S.Time));
    if (S.SkyMat) S.SkyMat->SetScalarParameterValue(TEXT("SkyClock"),float(S.Time));
    // Entering an enclosed study raises exposure by at most 1.22 EV. Leaving it
    // adapts faster, with no frame of the indoor boost after a fast-travel cut.
    const float Target=S.bIndoor ? 1.f : 0.f;
    if ((S.Eye-S.PrevEye).SizeSquared()>400.) S.IndoorMix=Target;
    else S.IndoorMix=FMath::Lerp(S.IndoorMix,Target,1.f-FMath::Exp(-(S.bIndoor ? 2.8f : 5.8f)*Dt));
    S.Post->Settings.AutoExposureBias=S.OutdoorEV+S.IndoorMix*(S.Hour==3 ? .866f : 1.22f);
    S.LightWait-=Dt;
    if (S.LightWait>0.f && (S.Eye-S.PrevEye).SizeSquared()<400.) return;
    S.LightWait=.193f;
    struct FNear { double D; int32 Index; };
    TArray<FNear,TInlineAllocator<64>> Fires, Windows;
    const FIntPoint Home=RubyAir::Cell(S.Eye.X,S.Eye.Z);
    for (int32 I=-1;I<=1;++I)
    for (int32 J=-1;J<=1;++J)
    {
        const FIntPoint Cell=Home+FIntPoint(I,J);
        if (S.Dusk>0 || S.Rain>0 || S.bIndoor)
            if (const auto* Group=S.LampCells.Find(Cell))
                for (int32 K : *Group)
                {
                    const double D=(S.Eye-S.Lamps[K].P).SizeSquared();
                    if (D<468.) Fires.Add(FNear{D,K});
                }
        if (const auto* Group=S.PaneCells.Find(Cell))
            for (int32 K : *Group)
            {
                const auto& Pane=S.Panes[K];
                const FVector Delta=S.Eye-Pane.P;
                const double D=Delta.SizeSquared();
                if (D<196.) Windows.Add(FNear{D+(FVector::DotProduct(Delta,Pane.Axis)<0. ? 11. : 0.),K});
            }
    }
    const auto Closer=[](const FNear& A,const FNear& B){ return A.D<B.D; };
    Fires.Sort(Closer); Windows.Sort(Closer);
    for (int32 I=0;I<12;++I)
    {
        UPointLightComponent* C=S.Candles[I];
        if (!Fires.IsValidIndex(I) || (I>=5 && S.Quality==0)) { C->SetVisibility(false); continue; }
        const auto& E=S.Lamps[Fires[I].Index];
        C->SetWorldLocation(RubyAir::ToCm(E.P));
        C->SetAttenuationRadius(420.f*FMath::Sqrt(E.Power));
        const float Power=(.26f+S.Dusk*2.23f+S.Rain*.32f)*E.Power*FMath::Clamp(1.5f-float(Fires[I].D)/300.f,0.f,1.f);
        const float Flicker=1.f+.018f*FMath::Sin(float(S.Time)*7.3f+float(Fires[I].Index));
        C->SetIntensity(FMath::Min(88.f,27.f*Power*Flicker));
        C->SetVisibility(true);
    }
    static const int32 Count[]={3,6,7,8};
    for (int32 I=0;I<8;++I)
    {
        USpotLightComponent* C=S.Beams[I];
        if (!Windows.IsValidIndex(I) || I>=Count[S.Quality]) { C->SetVisibility(false); continue; }
        const auto& E=S.Panes[Windows[I].Index];
        C->SetWorldLocationAndRotation(RubyAir::ToCm(E.P),RubyAir::ToCm(E.Axis+FVector(0,-.55,0)).Rotation());
        C->SetCastShadows(S.Quality>=1 && I<(S.Quality>=2 ? 2 : 1) && Windows[I].D<48.);
        C->SetLightColor(S.WindowTone);
        const float Paper=.67f-.31f*E.Paper+(.52f+.31f*E.Paper)*E.Open;
        const float Power=S.Exposure*E.Strength*Paper*FMath::Clamp(1.56f-float(Windows[I].D)/123.f,0.f,1.f);
        C->SetIntensity(FMath::Min(111.f,76.f*Power));
        C->SetVisibility(true);
    }
}
