#include "HonglouGameMode.h"
#include "RubyJourney.h"
#include "RubyDoors.h"
#include "RubySeason.h"
#include "RubyWorld.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerInput.h"

AHonglouGameMode::AHonglouGameMode()
{
    DefaultPawnClass=nullptr;
    PlayerControllerClass=AHonglouController::StaticClass();
    HUDClass=nullptr;
    SpectatorClass=nullptr;
    bStartPlayersAsSpectators=false;
}

AHonglouController::AHonglouController()
{
    bAutoManageActiveCameraTarget=false;
    bShowMouseCursor=true;
    bEnableClickEvents=false;
    bEnableMouseOverEvents=false;
}

void AHonglouController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetWorld() || IsRunningCommandlet()) return;
    Eye=GetWorld()->SpawnActor<ACameraActor>();
    Land=GetWorld()->SpawnActor<ARubyWorld>();
    Air=GetWorld()->SpawnActor<ARubySeason>();
    Doors=GetWorld()->SpawnActor<ARubyDoors>();
    if (Eye)
    {
        Eye->GetCameraComponent()->bConstrainAspectRatio=false;
        SetViewTarget(Eye);
    }
    Journey=MakeShared<FRubyJourney>(*this);
    Journey->Begin();
}

void AHonglouController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!InputComponent) return;
    const FKey Keys[]={
        EKeys::Escape,EKeys::M,EKeys::E,EKeys::F,EKeys::H,EKeys::G,EKeys::J,EKeys::T,EKeys::Y,
        EKeys::Enter,EKeys::F1,EKeys::F3,EKeys::F5,EKeys::F6,EKeys::F9,EKeys::F11,EKeys::F12,
        EKeys::P,EKeys::K,EKeys::V,EKeys::R,EKeys::C,EKeys::X,EKeys::L,EKeys::U,EKeys::Home,EKeys::MiddleMouseButton,EKeys::SpaceBar,EKeys::LeftMouseButton,EKeys::MouseScrollUp,EKeys::MouseScrollDown
    };
    for (const FKey& K:Keys)
    {
        FInputKeyBinding B(FInputChord(K),IE_Pressed);
        B.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&AHonglouController::Pressed,K);
        B.bConsumeInput=true;
        InputComponent->KeyBindings.Add(MoveTemp(B));
    }
}

void AHonglouController::Pressed(FKey Key)
{
    if (Journey) Journey->Press(Key);
}
void AHonglouController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (Journey) Journey->Tick(Dt);
}
void AHonglouController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Journey) Journey->Close();
    Journey.Reset();
    Super::EndPlay(Reason);
}
FString AHonglouController::CurrentLocationId() const
{
    return Journey?Journey->Key(Journey->Here):FString();
}
bool AHonglouController::HasExplored(const FString& LocationId) const
{
    return Journey && Journey->Seen.Contains(LocationId);
}
bool AHonglouController::WalkToLocation(const FString& LocationId,bool Follow)
{
    return Journey && Journey->ExternalTarget(LocationId,Follow);
}
