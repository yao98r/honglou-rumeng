#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RubySeason.generated.h"

class FJsonObject;
class UStaticMesh;
struct FRubySeasonRuntime;

// Spawn once in an empty, unlit level. This actor owns the scene lights and sound.
// World-facing coordinates are UE centimetres. Site data stays in authoring metres.
UCLASS(NotBlueprintable)
class HONGLOU_API ARubySeason : public AActor
{
    GENERATED_BODY()
public:
    ARubySeason();
    // May return false if source data or cooked resources are missing.
    // Remaining subsystems still run. Repeated initialization is a no-op.
    bool Initialize(const TSharedPtr<FJsonObject>& Garden, const TMap<FString, UStaticMesh*>& Models);
    void SetTime(int32 Hour, int32 Climate, int32 Mode=0, double Passage=0.);
    // Inspect the current weather and the real, visible instance buffers on demand.
    void ProbeWeather(float& Rain,float& Snow,float& Wet,float& Frost,int32& Visible,int32& Leaks) const;
    void SetQuality(int32 Level);
    void SetView(const FVector& EyeCm, bool bIndoor, bool bMenu=false);
    void SetWindow(int32 JsonIndex, float OpenFraction);
    void ConfigureSound(float Master, float Music, float Ambient, float FX);
    void SetMuted(bool bMuted);
    void PlayCue(const FString& Key, float Db=0.f, float Pitch=1.f);
    void Stride(float DistanceCm, int32 FloorMode, bool bRunning);
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> ParticleQuad;
    UPROPERTY()
    TObjectPtr<UStaticMesh> SkySphere;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UObject>> RetainedAssets;
    TSharedPtr<FRubySeasonRuntime> State;
    void Retain(UObject* Object, const FString& Label);
    void SetupLights(const FJsonObject& Garden);
    void SetupAir();
    void SetupMeadow();
    void TickMeadow();
    void SetupWildlife(const FJsonObject& Garden, const TMap<FString,UStaticMesh*>& Models);
    void SetupAudio(const FJsonObject& Garden);
    void ApplyTime(bool bCapture=true);
    void TickLights(float Dt);
    void TickAudio(float Dt);
    void TickWildlife(float Dt);
    void TickAir(float Dt, bool bSnap, bool bClimateChanged, bool bQualityChanged);
};
