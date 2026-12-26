#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class FJsonObject;
class FRubyCabinet;
struct FRubyFolioState;
struct FRubyTale;

class HONGLOU_API FRubyFolio final
{
public:
    enum class EPage : uint8 { Front, Pause, Options, Help, About, Save, Load, Tours, Drama, Language, Weather };
    enum class EAction : uint8 { Back, Resume, Begin, Load, Front, Quit, Atlas, Reader, Photo, Tour };

    struct FContext
    {
        bool bStarted=false;
        FString Place, District, Scene;
        double Km=0.;
        int32 Hour=INDEX_NONE, Climate=INDEX_NONE; // if omitted, use Cabinet.Settings
    };

    FRubyFolio();
    ~FRubyFolio();
    FRubyFolio(const FRubyFolio&)=delete;
    FRubyFolio& operator=(const FRubyFolio&)=delete;

    // Cabinet is owned by the controller, which must outlive the folio.
    bool Initialize(FRubyCabinet& Cabinet,const TSharedPtr<FJsonObject>& Garden);
    void Open(EPage Page=EPage::Front);
    void Close();    // silent, including on shutdown
    void Shutdown();
    bool IsOpen() const;
    EPage CurrentPage() const;
    bool HandleKey(const FKey& Key);
    void Refresh();  // optional, for external changes to the current page
    void ConfirmQuit();

    int32 TourCount() const;
    FString TourName(int32 Index) const;
    const TArray<int32>& TourStops(int32 Index) const; // absolute landmark + room ids

    FRubyTale* Tale=nullptr;
    TFunction<void(int32,int32)> OnDrama;
    TFunction<bool(FKey)> OnScriptKey;
    TFunction<FString(int32)> PlaceLabel;
    TFunction<FContext()> GetContext;
    TFunction<bool(int32)> Visited;
    // Outbound commands automatically close the folio before dispatch.
    // Load -> slot, Atlas -> global id or INDEX_NONE, Tour -> index and auto-follow.
    // Back means leaving the externally opened root page.
    TFunction<void(EAction,int32,bool)> OnAction;
    // These callbacks stay in the current panel.
    TFunction<bool(int32)> OnSave;   // hand-written slots 1..3
    TFunction<void(int32)> OnScene;  // advance title scene by +/-1
    TFunction<void()> OnSettings;    // apply Cabinet.Settings, folio handles persistence
    TFunction<void(const FString&)> OnSound; // mark, save, page
private:
    TSharedPtr<FRubyFolioState> State;
};
