#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RubyWorld.generated.h"

class FJsonObject;
class UStaticMesh;
struct FRubyWorldRuntime;

// The editor and packaged game share the same native mesh package layout.
// One actor per world, at identity. Gating gameplay on IsReady is only necessary
// on first entry and long-distance travel, not while streaming a normal walk.
UCLASS(NotBlueprintable)
class HONGLOU_API ARubyWorld : public AActor
{
    GENERATED_BODY()
public:
    ARubyWorld();
    static FString AssetPackage(int32 Id);
    bool Initialize(const TSharedPtr<FJsonObject>& Garden);
    const TMap<FString,UStaticMesh*>& Models() const;
    void SetView(double East,double South,int32 Quality,bool bImmediate=false);
    bool IsValidWorld() const;
    bool IsReady() const;
    float Progress() const;
    int32 LoadedSectors() const;
    int32 TargetSectors() const;
    const FString& Error() const;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMesh>> DynamicMeshes;
    TSharedPtr<FRubyWorldRuntime> StreamState;
    FString Failure;

    bool Fail(FString Message);
    void Pump(bool bImmediate);
    bool Mount(int32 Tile);
    void Release(bool bAll,bool bImmediate=false);
};

