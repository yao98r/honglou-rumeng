#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HonglouVista.generated.h"

struct FRubyStudio;

/** Editor guide. Preview meshes stay transient and the guide itself is stripped at cook.
 * Normal native actors placed alongside this guide belong to the level and are kept. */
UCLASS(NotBlueprintable)
class HONGLOU_API AHonglouVista final : public AActor
{
    GENERATED_BODY()
public:
    AHonglouVista();

#if WITH_EDITORONLY_DATA
    UPROPERTY(EditAnywhere, Category="Honglou", meta=(DisplayName="顯示宅園"))
    bool bPreview=true;
    UPROPERTY(EditAnywhere, Category="Honglou", meta=(DisplayName="預覽畫質", ClampMin="0", ClampMax="3"))
    int32 PreviewQuality=0;
    UPROPERTY(EditAnywhere, Category="Honglou", meta=(DisplayName="時辰　晨／晝／暮／夜", ClampMin="0", ClampMax="3"))
    int32 Hour=1;
    UPROPERTY(EditAnywhere, Category="Honglou", meta=(DisplayName="景候　春／夏／秋／雪／雨", ClampMin="0", ClampMax="4"))
    int32 Climate=0;
    UPROPERTY(EditAnywhere, Category="Honglou", meta=(DisplayName="目的地　全名或地點編號"))
    FString Destination=TEXT("大觀園");
    UPROPERTY(VisibleAnywhere, Transient, Category="Honglou", meta=(DisplayName="狀態"))
    FString Report;
#endif
#if WITH_EDITOR
    UFUNCTION(CallInEditor, Category="Honglou", meta=(DisplayName="前往目的地"))
    void Visit();
    UFUNCTION(CallInEditor, Category="Honglou", meta=(DisplayName="更新預覽"))
    void RefreshPreview();

    virtual bool IsEditorOnly() const override {return true;}
    virtual void Destroyed() override;
    void ClearPreview();
    void PreviewAt(FVector Position,float Dt);
    bool TakeView(FVector& Position,FRotator& Rotation);
private:
    TSharedPtr<FRubyStudio> Studio;
    bool bJump=false;
    bool bBroken=false;
#endif
};
