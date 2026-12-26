#include "RubySeason.h"

#include "RubyAtmosphereState.h"
#include "RubyWildlifeMotion.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace RubyPrecip
{
    constexpr int32 Capacity=6400;
    constexpr int32 Stride=6;
    constexpr float Range[]={8.8f,11.84f,14.231f,17.36f};
    constexpr int32 RainDensity[]={1,2,3,4}, SnowDensity[]={1,1,2,2}, Leaves[]={8,14,22,29};

    // Bit-for-bit cell-key hash from life_air.gdshader. Crossing a metre only
    // replaces the outside edge of the lattice. All retained cells keep phase.
    static float Unit(uint32 K)
    {
        K=(K^(K>>16))*2246822519u;
        K=(K^(K>>13))*3266489917u;
        return float(K^(K>>16))/4294967295.f;
    }

    static void Populate(FRubySeasonRuntime& S, RubyAir::FAir& A)
    {
        const int32 Q=A.Quality, Weather=A.Season;
        const float Reach=Range[Q];
        UInstancedStaticMeshComponent* C=A.Planes;
        A.Center=S.Eye;
        C->ClearInstances();
        if (Weather==1) { C->SetVisibility(false); return; }
        A.Surface->SetScalarParameterValue(TEXT("SeasonIndex"),float(Weather));
        A.Surface->SetScalarParameterValue(TEXT("Reach"),Reach);
        TArray<FTransform> Transforms;
        TArray<float> Seeds;
        Transforms.Reserve(Capacity);
        Seeds.Reserve(Capacity*Stride);
        const auto Add=[&](const FVector& P,float Seed,float Phase,float Width)
        {
            if (Transforms.Num()>=Capacity) return;
            Transforms.Emplace(RubyAir::ToCm(P));
            Seeds.Add(float(P.X)); Seeds.Add(float(P.Y)); Seeds.Add(float(P.Z));
            Seeds.Add(Seed); Seeds.Add(Phase); Seeds.Add(Width);
        };
        if (Weather>=3)
        {
            const int32 Density=Weather==4 ? RainDensity[Q] : SnowDensity[Q];
            const int32 Half=FMath::CeilToInt(Reach+1.58f);
            const auto Center=RubyAir::Cell(S.Eye.X,S.Eye.Z,1.);
            // Bound each mesh at the lattice mid-height. The shader wraps
            // vertically in world space so an upstairs eye can still see drops below.
            const double Elevation=FMath::Max(-1.25,S.Eye.Y-8.55)+6.75;
            for (int32 Z=Center.Y-Half;Z<Center.Y+Half;++Z)
            for (int32 X=Center.X-Half;X<Center.X+Half;++X)
            {
                if (!S.Open(X,Z)) continue;
                for (int32 J=0;J<Density;++J)
                {
                    const uint32 K=uint32(X+8192)*1597334677u+uint32(Z+8192)*3812015801u+uint32(J)*2798796415u;
                    const FVector P(double(X)+.11+.78*Unit(K),Elevation,double(Z)+.11+.78*Unit(K+4711u));
                    Add(P,Unit(K+113u),Unit(K+4421u),Unit(K+32749u));
                }
            }
        }
        else
        {
            const int32 Extent=FMath::CeilToInt(Reach+2.9f);
            const FIntPoint Center=RubyAir::Cell(S.Eye.X,S.Eye.Z);
            for (int32 X=-1;X<=1;++X)
            for (int32 Z=-1;Z<=1;++Z)
            {
                const auto* Group=S.Garden.Find(Center+FIntPoint(X,Z));
                if (!Group) continue;
                for (int32 I : *Group)
                {
                    const auto& Site=S.Sites[I];
                    if (Weather!=2 && Site.Kind!=RubyMotion::Blossom) continue;
                    const FVector D=S.Eye-Site.P;
                    if (D.X*D.X+D.Z*D.Z>double((Extent+2)*(Extent+2))) continue;
                    FRandomStream Rand(int32(819221u+uint32(I)*77213u));
                    for (int32 J=0;J<Leaves[Q] && Transforms.Num()<Capacity;++J)
                    {
                        const double Phi=Rand.FRand()*RubyMotion::Tau;
                        const double R=.48+Rand.FRand()*1.432;
                        const FVector P(Site.P.X+R*FMath::Cos(Phi),Site.P.Y*(.831+.179*Rand.FRand()),Site.P.Z+R*FMath::Sin(Phi));
                        if (!S.Open(FMath::FloorToInt(P.X),FMath::FloorToInt(P.Z))) continue;
                        const float Seed=Rand.FRand();
                        const float Phase=Rand.FRand();
                        Add(P,Seed,Phase,Rand.FRand());
                    }
                }
            }
        }
        if (!Transforms.IsEmpty())
        {
            C->AddInstances(Transforms,false,false,false);
            // A single render-state notification after writing all seed data.
            for (int32 I=0;I<Transforms.Num();++I)
                C->SetCustomData(I,TArrayView<const float>(Seeds.GetData()+I*Stride,Stride),false);
            C->MarkRenderStateDirty();
        }
        C->SetVisibility(!Transforms.IsEmpty());
    }
}

void ARubySeason::ProbeWeather(float& Rain,float& Snow,float& Wet,float& Frost,int32& Visible,int32& Leaks) const
{
    Rain=Snow=Wet=Frost=0.f;
    Visible=Leaks=0;
    if (!State) return;
    const auto& S=*State;
    Rain=S.Rain; Snow=S.Snow; Wet=S.SkyNow.Wet; Frost=S.SkyNow.Frost;
    for (const auto& Slot : S.Air)
    {
        if (Slot.Season<3 || !Slot.Planes || !Slot.Planes->IsVisible()) continue;
        const int32 N=Slot.Planes->GetInstanceCount();
        Visible+=N;
        for (int32 I=0;I<N;++I)
        {
            FTransform Matrix;
            if (!Slot.Planes->GetInstanceTransform(I,Matrix,false)) { ++Leaks; continue; }
            const auto P=RubyAir::Author(Matrix.GetLocation());
            if (!S.Open(FMath::FloorToInt(P.X),FMath::FloorToInt(P.Z))) ++Leaks;
        }
    }
}

void ARubySeason::SetupAir()
{
    FRubySeasonRuntime& S=*State;
    UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Honglou/Materials/M_RubyAir.M_RubyAir"));
    Retain(Base,TEXT("M_RubyAir"));
    if (!S.Quad || !Base) return;
    for (auto& A : S.Air)
    {
        auto* C=RubyAir::New<UInstancedStaticMeshComponent>(this);
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCastShadow(false);
        C->SetStaticMesh(S.Quad);
        C->SetNumCustomDataFloats(RubyPrecip::Stride);
        C->SetVisibility(false);
        C->SetBoundsScale(3.f);
        A.Planes=C;
        A.Surface=UMaterialInstanceDynamic::Create(Base,this);
        C->SetMaterial(0,A.Surface);
        C->RegisterComponent();
    }
}

void ARubySeason::TickAir(float Dt, bool bSnap, bool bClimateChanged, bool bQualityChanged)
{
    FRubySeasonRuntime& S=*State;
    if (!S.Air[0].Planes || !S.Width) return;
    if (bSnap || bClimateChanged)
    {
        auto& Previous=S.Air[1-S.Front];
        const bool bRetain=!bSnap && Previous.Planes->IsVisible() && S.Blend<.5f;
        if (!bRetain)
        {
            Previous.Planes->SetVisibility(false);
            if (!bSnap && S.Air[S.Front].Planes->IsVisible()) S.Front=1-S.Front;
            S.Blend=bSnap ? 1.f : 0.f;
        }
        S.Air[S.Front].Planes->SetVisibility(false);
    }
    auto& Front=S.Air[S.Front];
    auto& Back=S.Air[1-S.Front];
    Front.Quality=S.Quality;
    Front.Season=S.Precip;
    const FVector Delta=Front.Center-S.Eye;
    const bool bMoved=S.Precip>=3 ?
        (RubyAir::Cell(S.Eye.X,S.Eye.Z,1.)!=RubyAir::Cell(Front.Center.X,Front.Center.Z,1.) || FMath::Abs(Delta.Y)>3.) :
        (S.Precip!=1 && Delta.X*Delta.X+Delta.Z*Delta.Z>=5.29);
    if (bSnap || bClimateChanged || bQualityChanged || bMoved)
        RubyPrecip::Populate(S,Front);
    static const float Target[]={.853f,1.f,.827f,.324f};
    S.Luminance=bSnap ? Target[S.Hour] : FMath::FInterpConstantTo(S.Luminance,Target[S.Hour],Dt,2.2f);
    S.Blend=FMath::Min(1.f,S.Blend+Dt*2.18f);
    const float Presence=RubyAir::Mix01(S.Blend);
    if (S.Blend>=1.f) Back.Planes->SetVisibility(false);
    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    const FRotationMatrix Basis(Camera ? Camera->GetCameraRotation() : FRotator::ZeroRotator);
    for (auto& A : S.Air)
    {
        if (!A.Planes->IsVisible()) continue;
        A.Surface->SetScalarParameterValue(TEXT("AirTime"),float(S.Time));
        const float Amount=A.Season==4 ? S.Rain : (A.Season==3 ? S.Snow : 1.f);
        A.Surface->SetScalarParameterValue(TEXT("RainStrength"),S.Rain);
        A.Surface->SetScalarParameterValue(TEXT("Presence"),(&A==&Front ? Presence : 1.f-Presence)*FMath::Sqrt(Amount));
        A.Surface->SetScalarParameterValue(TEXT("Brightness"),S.Luminance);
        A.Surface->SetVectorParameterValue(TEXT("Observer"),RubyAir::Vec(S.Eye));
        A.Surface->SetVectorParameterValue(TEXT("ViewRight"),RubyAir::Vec(Basis.GetUnitAxis(EAxis::Y)));
        A.Surface->SetVectorParameterValue(TEXT("ViewUp"),RubyAir::Vec(Basis.GetUnitAxis(EAxis::Z)));
    }
}
