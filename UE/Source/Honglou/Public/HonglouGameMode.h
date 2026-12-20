#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "HonglouGameMode.generated.h"

class ACameraActor;
class ARubyWorld;
class ARubySeason;
class ARubyDoors;
struct FRubyJourney;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FRubyPlaceEvent, const FString&, LocationId, const FString&, DisplayName, int32, Chapter, bool, FirstVisit);

UCLASS()
class HONGLOU_API AHonglouGameMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHonglouGameMode();
};

UCLASS(Blueprintable)
class HONGLOU_API AHonglouController : public APlayerController
{
    GENERATED_BODY()
public:
    AHonglouController();
    // Optional narrative adapters listen to a stable key, never a transient mesh component.
    UPROPERTY(BlueprintAssignable, Category="Honglou|Garden")
    FRubyPlaceEvent OnEnterPlace;
    UFUNCTION(BlueprintPure, Category="Honglou|Garden")
    FString CurrentLocationId() const;
    UFUNCTION(BlueprintPure, Category="Honglou|Garden")
    bool HasExplored(const FString& LocationId) const;
    UFUNCTION(BlueprintCallable, Category="Honglou|Garden")
    bool WalkToLocation(const FString& LocationId, bool Follow);
    // Return Chengjia anchors for this exact spot. Same-house context is opt-in.
    UFUNCTION(BlueprintPure, Category="Honglou|Sources")
    TArray<FString> SourcePassageIds(const FString& LocationId, bool IncludeSurroundings=false) const;
    // Candidate names are word matches in the paragraph, not assertions of presence.
    UFUNCTION(BlueprintPure, Category="Honglou|Sources")
    bool ReadSourcePassage(const FString& PassageId, int32& Chapter, FString& Quotation, TArray<FString>& CandidateNames) const;
    UFUNCTION(BlueprintPure, Category="Honglou|Sources")
    TArray<FString> IndexedCharacterIds() const;

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual void SetupInputComponent() override;

    UPROPERTY(Transient)
    TObjectPtr<ACameraActor> Eye;
    UPROPERTY(Transient)
    TObjectPtr<ARubyWorld> Land;
    UPROPERTY(Transient)
    TObjectPtr<ARubySeason> Air;
    UPROPERTY(Transient)
    TObjectPtr<ARubyDoors> Doors;
private:
    TSharedPtr<FRubyJourney> Journey;
    void Pressed(FKey Key);
};

