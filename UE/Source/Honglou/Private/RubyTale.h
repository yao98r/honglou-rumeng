#pragma once
#include "CoreMinimal.h"

class FJsonObject;
class FRubyCabinet;
struct FRubyEntry;
struct FRubyJourney;

// Immutable source text is kept apart from rewritten dialogue at every stage.
struct FRubyTale
{
    enum class ESheet : uint8 { Index, Cast, Chapters, Confirm, Scene, End };
    enum class ECmd : uint8 {
        Index, Cast, Chapters, Select, Turn, Rotate, Zoom, Page, Preview, Home, New, Continue,
        Confirm, Load, Cancel, Read, Route, Walk, Guide, Jump, Act, Next, Viewpoint, Original,
        Back, Pause, PlayFilm, Repeat, Finish, EndBook, Last, Fast, All, Role
    };
    struct FPlayer {
        FString Name,Byname,Color,Token,Invitation;
    };
    struct FBody {
        int32 Person=0;
        FString Name,Variant;
        double Eyes=149.,Attitude=0.;
    };
    struct FPart {
        int32 Number=1,First=0,Count=0;
        FString Title,Lead;
    };
    struct FVoice {
        int32 Id=0;
        FString Want,Act,Reply;
    };
    struct FBeat {
        int32 Ch=1,Ordinal=1,Site=-1,Offset=0,Units=0;
        int32 Hour=1,Weather=0,Mood=0,Feature=0,Light=0;
        bool bStaged=false;
        TArray<int32> OnStage;
        FString Note;
        FString Key,Location,Title,Setup,Quote,Speaker,After,Cue,Limit;
        TArray<FVoice> Roles;
        const FVoice* Role(int32 Id) const { return Roles.FindByPredicate([Id](const FVoice& V){return V.Id==Id;}); }
    };
    struct FRecent {
        int32 Slot=INDEX_NONE;
        double Stamp=0.;
        FString Name,Date;
    };
    TArray<FPlayer> Players;
    TArray<FBody> Bodies;
    TArray<FPlayer> OtherPlayers;
    TArray<FPart> OtherChapters;
    TArray<FBeat> OtherBeats;
    bool bEnglish=false;
    bool LoadEnglish(const TSharedPtr<FJsonObject>& Doc);
    void Language(bool bWanted);
    const FString& CastCaption(bool bEnglishSubs) const
    {
        const auto& Cast=(bEnglishSubs!=bEnglish && OtherPlayers.IsValidIndex(Select))?OtherPlayers:Players;
        return Cast[Select].Invitation;
    }
    const FBeat& Original(int32 I) const {return bEnglish?OtherBeats[I]:Beats[I];}
    TArray<FPart> Chapters;
    TArray<FBeat> Beats;
    TArray<TArray<int32>> Tracks;
    TMap<FString,int32> Keys,Names;
    TArray<FRecent> Recent;
    ESheet Sheet=ESheet::Index,Previous=ESheet::Index;
    int32 Latest=INDEX_NONE,Select=1,Pick=1,PendingRoute=0,PendingStep=0;
    int32 Route=INDEX_NONE,Step=0,Actor=0,Phase=0;
    bool bNear=false,bOverShoulder=true,bFull=false,bLongShot=false;
    FString Notice;
    double Angle=0.,Away=0.;
    bool Active() const {return Route>=0;}
    bool Valid(int32 Line,int32 Index) const {return Tracks.IsValidIndex(Line) && Tracks[Line].IsValidIndex(Index);}
    int32 Id() const {return Valid(Route,Step)?Tracks[Route][Step]:INDEX_NONE;}
    int32 Count() const {return Tracks.IsValidIndex(Route)?Tracks[Route].Num():0;}
    bool Last() const {return Step+1>=Count();}
    const FBeat& Beat() const {return Beats[Id()];}
    const FPart& Part() const {return Chapters[Beat().Ch-1];}
    const FVoice* Voice() const {return Beat().Role(Actor);}
    const FVoice* FirstVoice() const {return Beat().Roles.IsEmpty()?nullptr:&Beat().Roles[0];}
    const FPart& Selected() const {return Chapters[Pick-1];}
    bool FirstInChapter() const {return Step==0 || Beats[Tracks[Route][Step-1]].Ch!=Beat().Ch;}
    FString TrackName(int32 Index) const;
    FString CurrentTitle() const;
    FString ActionName() const;
    int32 StagePerson() const;
    int32 DressOf(int32 Person) const;
    bool HasPrelude() const {return Active() && Beat().Ch==1 && Beat().Ordinal==6;}
    bool Bind(const TSharedPtr<FJsonObject>& Doc,const TSharedPtr<FJsonObject>& Cast,FRubyJourney& World);
    void Scan(FRubyCabinet& Cabinet);
    void Close();
    bool Start(int32 Line,int32 Pos);
    void Record(FRubyEntry& E) const;
    bool Restore(const FRubyEntry& E,bool bApply);
    void RestoreShot();
};
