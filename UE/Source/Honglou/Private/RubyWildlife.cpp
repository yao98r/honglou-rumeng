#include "RubySeason.h"

#include "RubyAtmosphereState.h"
#include "RubyWildlifeMotion.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Base64.h"

namespace RubyFauna
{
    struct FHinge
    {
        const TCHAR* Name=nullptr;
        FVector P=FVector::ZeroVector;
    };
    struct FRig
    {
        const TCHAR* Name;
        FHinge Joints[3];
    };
    static const FRig Rigs[]={
        {TEXT("crane"),{{TEXT("crane_head"),{0,1.385,-.268}}}},
        {TEXT("crane_fly"),{{TEXT("crane_l"),{-.112,.027,-.096}},{TEXT("crane_r"),{.112,.027,-.096}}}},
        {TEXT("duck"),{{TEXT("duck_head"),{0,.143,-.136}}}},
        {TEXT("koi"),{{TEXT("koi_tail"),{0,0,.107}}}},
        {TEXT("sparrow"),{{TEXT("sparrow_head"),{0,.061,-.029}},{TEXT("sparrow_tail"),{0,.04,.035}}}},
        {TEXT("butterfly"),{{TEXT("butterfly_l"),{-.0017,0,0}},{TEXT("butterfly_r"),{.0017,0,0}}}},
        {TEXT("swallow"),{{TEXT("swallow_l"),{-.014,.004,-.022}},{TEXT("swallow_r"),{.014,.004,-.022}},
                          {TEXT("swallow_tail"),{0,0,.043}}}},
        {TEXT("firefly"),{}},{TEXT("blossom"),{}},{TEXT("leaf"),{}}
    };
    static FRotator Rotation(const RubyMotion::FRotation& R)
    {
        constexpr double Degrees=360./RubyMotion::Tau;
        // The authored positive roll lifts the right wing. UE's positive roll lowers it.
        return FRotator(R.Pitch*Degrees,-R.Yaw*Degrees,-R.Roll*Degrees);
    }
    static UStaticMeshComponent* Part(ARubySeason* Actor, UStaticMesh* Mesh, UStaticMeshComponent* Parent,
                                      const FVector& P, bool bShadow)
    {
        UStaticMeshComponent* C=RubyAir::New<UStaticMeshComponent>(Actor,Parent);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetStaticMesh(Mesh);
        C->SetCastShadow(bShadow);
        C->SetRelativeLocation(RubyAir::ToCm(P));
        C->SetVisibility(false);
        C->SetCustomPrimitiveDataFloat(0,1.f);
        C->RegisterComponent();
        return C;
    }
    static RubyAir::FBody Borrow(ARubySeason* Actor, FRubySeasonRuntime& S, int32 Kind)
    {
        if (!S.Idle[Kind].IsEmpty()) return S.Idle[Kind].Pop(EAllowShrinking::No);
        RubyAir::FBody B;
        const FRig& Rig=Rigs[Kind];
        const bool bShadow=Kind==RubyMotion::Crane || Kind==RubyMotion::FlyingCrane ||
                           Kind==RubyMotion::Duck || Kind==RubyMotion::Sparrow;
        B.Root=Part(Actor,S.Meshes.FindRef(Rig.Name),nullptr,FVector::ZeroVector,bShadow);
        for (int32 I=0;I<3 && Rig.Joints[I].Name;++I)
        {
            const auto& H=Rig.Joints[I];
            B.Joint[I]=Part(Actor,S.Meshes.FindRef(H.Name),B.Root,H.P,bShadow);
        }
        if (Kind==RubyMotion::Firefly && S.Quad && S.GlowBase)
        {
            B.Glow=Part(Actor,S.Quad,B.Root,FVector(0,-.00043,.0053),false);
            B.GlowMat=UMaterialInstanceDynamic::Create(S.GlowBase,Actor);
            B.Glow->SetMaterial(0,B.GlowMat);
        }
        return B;
    }
    static void Weight(RubyAir::FBody& B,float Level)
    {
        B.Level=FMath::Clamp(Level,0.f,1.f);
        const float V=RubyAir::Mix01(B.Level);
        B.Root->SetCustomPrimitiveDataFloat(0,V);
        for (auto* Joint : B.Joint) if (Joint) Joint->SetCustomPrimitiveDataFloat(0,V);
    }
    static void Select(ARubySeason* Actor, FRubySeasonRuntime& S, bool bSnap)
    {
        const FIntPoint Center=RubyAir::Cell(S.Eye.X,S.Eye.Z);
        const double Radius=RubyMotion::Radius[S.Quality];
        struct FNear { double D; int32 I; };
        TArray<FNear,TInlineAllocator<24>> Candidates[8];
        for (int32 Tier=0;Tier<2;++Tier)
        {
            if (Tier && (S.Hour==3 || S.Precip>=3)) break;
            const auto& Cells=Tier ? S.Flight : S.Low;
            const int32 Span=Tier ? FMath::CeilToInt((96.*Radius+56.)/32.) : 2;
            for (int32 X=-Span;X<=Span;++X)
            for (int32 Z=-Span;Z<=Span;++Z)
            {
                const auto* Group=Cells.Find(Center+FIntPoint(X,Z));
                if (!Group) continue;
                for (int32 I : *Group)
                {
                    const auto& A=S.Sites[I];
                    if (!RubyMotion::Present(A.Kind,S.Hour,S.Precip>=3 ? S.Precip : RubyWeather::Season(S.Season)) || !S.Meshes.Contains(Rigs[A.Kind].Name)) continue;
                    const bool bActive=S.Active.Contains(I);
                    const double D=(S.Eye-A.P).SizeSquared();
                    const double Reach=Radius*RubyMotion::Ranges[A.Kind]+A.U+(bActive ? 2.1 : 0.);
                    if (D<=Reach*Reach) Candidates[A.Kind].Add(FNear{D*(bActive ? .83 : 1.),I});
                }
            }
        }
        TSet<int32> Wanted;
        for (int32 Kind=0;Kind<8;++Kind)
        {
            auto& Group=Candidates[Kind];
            Group.Sort([](const FNear& A,const FNear& B){ return A.D<B.D; });
            const int32 N=FMath::Min(Group.Num(),RubyMotion::Limits[Kind][S.Quality]);
            for (int32 J=0;J<N;++J) Wanted.Add(Group[J].I);
        }
        for (auto It=S.Active.CreateIterator();It;++It)
        {
            auto& B=It.Value();
            B.bRetiring=!Wanted.Contains(It.Key());
            if (bSnap && B.bRetiring)
            {
                B.Root->SetVisibility(false,true);
                S.Idle[S.Sites[It.Key()].Kind].Add(B);
                It.RemoveCurrent();
            }
            else if (bSnap && B.Level<1.f) Weight(B,1.f);
        }
        for (int32 I : Wanted)
        {
            if (S.Active.Contains(I)) continue;
            const auto& A=S.Sites[I];
            auto B=Borrow(Actor,S,A.Kind);
            B.bRetiring=false;
            B.Root->SetRelativeScale3D(FVector(A.Scale));
            Weight(B,bSnap ? 1.f : 0.f);
            B.Root->SetVisibility(true,true);
            S.Active.Add(I,B);
        }
        S.PrevEye=S.Eye;
    }
}

void ARubySeason::SetupWildlife(const FJsonObject& Garden, const TMap<FString,UStaticMesh*>& Models)
{
    FRubySeasonRuntime& S=*State;
    const auto Add=[this,&S,&Models](const TCHAR* Name)
    {
        const FString Key=FString(TEXT("wl_"))+Name;
        UStaticMesh* M=Models.FindRef(Key);
        Retain(M,Key);
        if (M) S.Meshes.Add(Name,M);
    };
    for (int32 Kind=0;Kind<8;++Kind)
    {
        const auto& Rig=RubyFauna::Rigs[Kind];
        Add(Rig.Name);
        for (const auto& Joint : Rig.Joints) if (Joint.Name) Add(Joint.Name);
    }
    S.GlowBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Honglou/Materials/M_RubyGlow.M_RubyGlow"));
    Retain(S.GlowBase,TEXT("M_RubyGlow"));

    const TSharedPtr<FJsonObject>* Source=nullptr;
    if (!Garden.TryGetObjectField(TEXT("nature"),Source) || !Source || !Source->IsValid())
    {
        Retain(nullptr,TEXT("garden.nature"));
        return;
    }
    const auto& Nature=**Source;
    const auto& Grid=RubyAir::Rows(Nature,TEXT("bounds"));
    FString Bits;
    if (Nature.GetIntegerField(TEXT("v"))!=1 || Grid.Num()!=4 ||
        !Nature.TryGetStringField(TEXT("shelter"),Bits) || !FBase64::Decode(Bits,S.Shelter))
    {
        Retain(nullptr,TEXT("garden.nature v1 shelter"));
        return;
    }
    S.X0=int32(Grid[0]->AsNumber()); S.Z0=int32(Grid[1]->AsNumber());
    S.Width=int32(Grid[2]->AsNumber()); S.Height=int32(Grid[3]->AsNumber());
    if (S.Width<=0 || S.Height<=0 || S.Width%8!=0 ||
        int64(S.Width)*S.Height!=int64(S.Shelter.Num())*8 || int64(S.Width)*S.Height>MAX_int32)
    {
        S.Width=S.Height=0;
        Retain(nullptr,TEXT("garden.nature bounds"));
        return;
    }
    const auto& Sites=RubyAir::Rows(Nature,TEXT("sites"));
    S.Sites.SetNum(Sites.Num());
    int32 Errors=0;
    for (int32 I=0;I<Sites.Num();++I)
    {
        const auto& Entries=Sites[I]->AsArray();
        if (Entries.Num()<9) { ++Errors; continue; }
        const FString Key=Entries[0]->AsString();
        int32 Kind=0;
        while (Kind<10 && Key!=RubyFauna::Rigs[Kind].Name) ++Kind;
        if (Kind>=10) { ++Errors; continue; }
        auto& A=S.Sites[I];
        A.Kind=Kind;
        A.P=RubyAir::Point(Entries,1);
        A.U=Entries[4]->AsNumber(); A.V=Entries[5]->AsNumber();
        A.Yaw=Entries[6]->AsNumber(); A.Scale=Entries[7]->AsNumber();
        A.Seed=Entries[8]->AsNumber(); A.Landing=Entries.Num()>9 ? Entries[9]->AsNumber() : A.P.Y;
        const bool bHigh=Kind==RubyMotion::FlyingCrane || Kind==RubyMotion::Swallow;
        auto& Cells=Kind>=RubyMotion::Blossom ? S.Garden : (bHigh ? S.Flight : S.Low);
        Cells.FindOrAdd(RubyAir::Cell(A.P.X,A.P.Z)).Add(I);
    }
    if (Errors || S.Sites.IsEmpty()) Retain(nullptr,TEXT("garden.nature.sites"));
}

void ARubySeason::TickWildlife(float Dt)
{
    FRubySeasonRuntime& S=*State;
    const int32 Key=S.Hour*20+S.Season*4+S.Quality;
    const double D=(S.Eye-S.PrevEye).SizeSquared();
    const bool bSnap=S.OldKey<0 || D>400.;
    S.PickWait-=Dt;
    if (S.OldKey!=Key || S.OldPrecip!=S.Precip || D>17. || (S.PickWait<=0.f && D>.49))
    {
        RubyFauna::Select(this,S,bSnap);
        S.PickWait=S.bIndoor ? .37f : .246f;
    }
    TickAir(Dt,bSnap,S.OldPrecip!=S.Precip,S.OldKey%4!=S.Quality);
    S.OldPrecip=S.Precip;
    S.OldKey=Key;

    for (auto It=S.Active.CreateIterator();It;++It)
    {
        const auto& A=S.Sites[It.Key()];
        auto& B=It.Value();
        if (B.bRetiring || B.Level<1.f)
            RubyFauna::Weight(B,B.Level+(B.bRetiring ? -2.86f : 2.86f)*Dt);
        if (B.bRetiring && B.Level<=0.f)
        {
            B.Root->SetVisibility(false,true);
            S.Idle[A.Kind].Add(B);
            It.RemoveCurrent();
            continue;
        }
        const auto Pose=RubyMotion::Pose(A,S.Time);
        const FVector P=RubyAir::ToCm(FVector(Pose.X,Pose.Y,Pose.Z));
        B.Root->SetWorldLocationAndRotation(P,RubyFauna::Rotation(Pose.Body));
        for (int32 J=0;J<3 && B.Joint[J];++J)
            B.Joint[J]->SetRelativeRotation(RubyFauna::Rotation(Pose.Joint[J]));
        if (B.Glow)
        {
            const FVector Facing=RubyAir::ToCm(S.Eye)-B.Glow->GetComponentLocation();
            B.Glow->SetWorldRotation(FRotationMatrix::MakeFromZ(Facing.GetSafeNormal()).Rotator());
            B.Glow->SetRelativeScale3D(FVector(32.*(.0026+.0035*Pose.Flash)));
            B.GlowMat->SetScalarParameterValue(TEXT("Pulse"),float(.13+.844*Pose.Flash)*RubyAir::Mix01(B.Level));
        }
    }
}
