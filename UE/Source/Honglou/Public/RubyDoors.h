#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RubyWalk.h"
#include "RubyDoors.generated.h"

class FJsonObject;
class UMaterialInterface;
class UStaticMesh;
struct FRubyDoorsRuntime;

// Runtime presentation is streamed near the player. The collision and state of a
// door do not depend on a visible component. Advance after Navigator::Tick.
UCLASS(NotBlueprintable)
class HONGLOU_API ARubyDoors : public AActor
{
    GENERATED_BODY()
public:
    ARubyDoors();
    TFunction<void(const FString&)> OnCue;
    TFunction<void(int32, float)> OnWindow;

    bool Initialize(const TSharedPtr<FJsonObject>& Garden, const TMap<FString,UStaticMesh*>& Models,
                    HonglouWalk::Navigator& Nav);
    void SetQuality(int32 Level);
    void SetMirrorMaterial(UMaterialInterface* Material);
    void Refresh(HonglouWalk::Navigator& Nav, bool bEnsureSafe=true);
    void Advance(HonglouWalk::Navigator& Nav, float Dt);
    FString Prompt() const;
    bool Interact(HonglouWalk::Navigator& Nav);
    bool IsSeated() const;
    TArray<double> CaptureSeat() const;
    bool RestoreSeat(const TArray<double>& Seat, HonglouWalk::Navigator& Nav);
    void Stand(HonglouWalk::Navigator& Nav);
    FVector EyeCm(const HonglouWalk::Pose& State) const;
    TMap<FString,bool> Snapshot() const;
    void Restore(const TMap<FString,bool>& Changes, HonglouWalk::Navigator& Nav);
    int32 Blocking(HonglouWalk::Point P) const;
    int32 Occluder(HonglouWalk::Point A, HonglouWalk::Point B) const;
    bool PanelBetween(HonglouWalk::Point A,HonglouWalk::Point B,double Margin) const;
    int32 DoorTarget() const;
    int32 WindowTarget() const;
    int32 SeatTarget() const;
    bool IsOpen(int32 DoorIndex) const;
    float WindowFraction(int32 WindowIndex) const;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(Transient)
    TMap<FString,TObjectPtr<UStaticMesh>> Retained;
    UPROPERTY()
    TObjectPtr<UStaticMesh> MirrorBox;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> MirrorMaterial;

    TSharedPtr<FRubyDoorsRuntime> Runtime;
    void Stream(HonglouWalk::Point P, bool bForce);
    void ApplyPose(int32 Id);
    void NotifyCue(bool bOpen);
    bool AutoOpen(int32 DoorIndex, HonglouWalk::Point Player);
};

