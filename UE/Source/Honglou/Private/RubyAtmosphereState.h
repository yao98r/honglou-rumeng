#pragma once

#include "RubySeason.h"
#include "RubyWeather.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Components/SceneComponent.h"

class UAudioComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMaterialParameterCollection;
class UPointLightComponent;
class UPostProcessComponent;
class USkyLightComponent;
class USoundWave;
class USpotLightComponent;
class UStaticMeshComponent;
class UTexture2D;

namespace RubyAir
{
    // A uniform axis conversion including local rig offsets.
    inline FVector ToCm(const FVector& P) { return FVector(-P.Z, P.X, P.Y) * 100.; }
    inline FVector Author(const FVector& P) { return FVector(P.Y, P.Z, -P.X) * .01; }
    inline FIntPoint Cell(double X, double Z, double Side=32.)
    {
        return FIntPoint(FMath::FloorToInt(X/Side), FMath::FloorToInt(Z/Side));
    }
    inline FLinearColor HexColor(const TCHAR* Hex)
    {
        return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
    }
    // AddInstanceComponent retains ownership, including idle/recycled meshes.
    template<typename T> T* New(ARubySeason* Owner, USceneComponent* Attach=nullptr)
    {
        T* C=NewObject<T>(Owner, NAME_None, RF_Transient);
        Owner->AddInstanceComponent(C);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Attach ? Attach : Owner->GetRootComponent());
        return C;
    }
    using FValues = TArray<TSharedPtr<FJsonValue>>;
    inline const FValues& Rows(const FJsonObject& J, const TCHAR* Key)
    {
        static const FValues None;
        const FValues* V=nullptr;
        return J.TryGetArrayField(Key, V) && V ? *V : None;
    }
    inline FVector Point(const FValues& A, int32 I)
    {
        return FVector(A[I]->AsNumber(), A[I+1]->AsNumber(), A[I+2]->AsNumber());
    }
    inline FLinearColor Vec(const FVector& V) { return FLinearColor(V.X,V.Y,V.Z,1.f); }
    inline float Mix01(float V) { return V*V*(3.f-2.f*V); }

    struct FLamp { FVector P; float Power; };
    struct FPane { FVector P, Axis; float Strength=0, Paper=0, Open=0; };
    struct FSite
    {
        int32 Kind=0;
        FVector P=FVector::ZeroVector;
        double U=0, V=0, Yaw=0, Scale=1, Seed=0, Landing=0;
    };
    struct FBody
    {
        UStaticMeshComponent* Root=nullptr;
        UStaticMeshComponent* Joint[3]={};
        UStaticMeshComponent* Glow=nullptr;
        UMaterialInstanceDynamic* GlowMat=nullptr;
        float Level=1.f;
        bool bRetiring=false;
    };
    struct FAir
    {
        UInstancedStaticMeshComponent* Planes=nullptr;
        UMaterialInstanceDynamic* Surface=nullptr;
        FVector Center=FVector(1.e6);
        int32 Season=-1;
        int32 Quality=-1;
    };
    using FSiteMap = TMap<FIntPoint,TArray<int32>>;
    using FSoundMap = TMap<FIntPoint,TArray<FVector2D>>;
}

struct FRubyMeadow;
struct FRubySeasonRuntime
{
    TSharedPtr<FRubyMeadow> Meadow;
    float IndoorMix=0, OutdoorEV=0;
    bool bInitialized=false, bComplete=true, bView=false, bIndoor=false, bMenu=false, bMuted=false;
    int32 Hour=1, Season=0, Quality=1, OldKey=-1;
    int32 Mode=RubyWeather::Follow, Precip=0, OldPrecip=-1;
    RubyWeather::FLayer SkyNow, SkyFrom, SkyGoal;
    float SkyBlend=1.f, SkyWait=0.f;
    bool bSkyDirty=false, bRecapture=false;
    FVector Eye=FVector::ZeroVector, PrevEye=FVector(1.e6);
    double Time=0.;
    float Dusk=0, Rain=0, Snow=0, Autumn=0, Exposure=1;
    float LightWait=0.f, PickWait=0.f, SoundWait=0.f;
    FLinearColor WindowTone=FLinearColor::White;

    UDirectionalLightComponent* Sun=nullptr;
    USkyLightComponent* Sky=nullptr;
    UExponentialHeightFogComponent* Haze=nullptr;
    UPostProcessComponent* Post=nullptr;
    UStaticMesh* Quad=nullptr;
    UStaticMeshComponent* Dome=nullptr;
    UMaterialInstanceDynamic* SkyMat=nullptr;
    UMaterialParameterCollection* Climate=nullptr;
    UTexture2D* Hemispheres[6]={};
    UPointLightComponent* Candles[12]={};
    USpotLightComponent* Beams[8]={};
    TArray<RubyAir::FLamp> Lamps;
    TArray<RubyAir::FPane> Panes;
    RubyAir::FSiteMap LampCells, PaneCells;

    TMap<FString,UStaticMesh*> Meshes;
    UMaterialInterface* GlowBase=nullptr;
    TArray<RubyAir::FSite> Sites;
    RubyAir::FSiteMap Low, Flight, Garden;
    TMap<int32,RubyAir::FBody> Active;
    TArray<RubyAir::FBody> Idle[8];
    TArray<uint8> Shelter;
    int32 X0=0, Z0=0, Width=0, Height=0;
    bool Open(int32 X, int32 Z) const
    {
        X-=X0; Z-=Z0;
        if (X<0 || X>=Width || Z<0 || Z>=Height) return false;
        const int32 K=Z*Width+X;
        return (Shelter[K>>3] & (1u<<(K&7)))==0;
    }
    RubyAir::FAir Air[2];
    int32 Front=0;
    float Blend=1, Luminance=1;

    TMap<FString,USoundWave*> Waves;
    UAudioComponent* Loops[8]={};
    UAudioComponent* Voices[11]={};
    float Gains[8]={}, Targets[8]={}, VoiceBase[11]={};
    float Master=.83f, Music=.65f, Ambient=.89f, FX=.86f, Distance=0.f;
    int32 Cursor=0, PreviousStep=0;
    FRandomStream Steps{51297};
    RubyAir::FSoundMap Bamboo, Water;
};
