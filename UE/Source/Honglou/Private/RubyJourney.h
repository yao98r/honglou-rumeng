#pragma once
#include "CoreMinimal.h"
#include "RubyAtlas.h"
#include "RubyCabinet.h"
#include "RubyFolio.h"
#include "RubyReader.h"
#include "RubyWalk.h"
#include "RubyTale.h"

struct FRubyCompany;

class AHonglouController;
class FJsonObject;
class SWidget;
struct FRubyPhotoTest;
struct FRubySite
{
    FString Name,Key,District,Kind,Building;
    HonglouWalk::Point Point{};
    double X=0.,Z=0.,HalfDepth=0.,HalfWidth=0.,Yaw=0.,C=1.,S=0.;
    int32 Chapter=1,Match=INDEX_NONE;
    bool bIndoor=false,bFast=false;
};
struct FRubyJourney : TSharedFromThis<FRubyJourney>
{
    using FPoint=HonglouWalk::Point;
    using FGoal=HonglouWalk::Goal;
    using EPage=FRubyFolio::EPage;
    using EAction=FRubyFolio::EAction;
    using ECmd=FRubyTale::ECmd;
    using ESheet=FRubyTale::ESheet;
    enum class EMode:uint8 { Loading, Front, Walk, Photo, Capture, Folio, Atlas, Reader, Script, Film, Failure, Stopping };
    AHonglouController& PC;
    TSharedPtr<FJsonObject> Garden,Plan,Literature,Concordance;
    FRubyCabinet Cabinet;
    FRubyPreferences& Pref;
    HonglouWalk::Navigator Nav;
    FRubyAtlas Atlas;
    FRubyReader Reader;
    FRubyFolio Folio;
    FRubyTale Tale;
    TSharedPtr<FRubyCompany> Company;
    double FilmClock=0.;
    double FilmLength=1.;
    bool bFilmReturn=false,bReprise=false,bBranch=false,bChapterPlay=false;
    int32 FilmTicket=0;
    TSharedPtr<FJsonObject> Reels,ReelsEN;
    void SetLanguage(bool bAll);
    void StartFilm(bool Reprise=false);
    bool HasNextFilm() const;
    bool ContinueFilm();
    bool PlayRoll(bool Reply);
    FString RollName(bool Reply) const;
    FString FilmWho() const;
    bool bRestoring=false;
    bool DramaUI() const {return Mode==EMode::Folio && Page==EPage::Drama;}
    void Drama(ECmd Op,int32 Arg=0);
    bool ScriptKey(FKey Key);
    void DrawTale(ESheet Next);
    void LeaveStory();
    bool ShowSource();
    void Approach();
    void ChangeScene(bool bJump);
    void JumpToScene();
    void StartDrama(int32 Route,int32 Step);
    bool PrepareCast();
    void CastTick(float Dt);
    void StopPose();
    void EndFilm();
    void Shoot(float Dt);
    void FocusStory(bool bShoot);
    FString Lyric() const;
    TArray<FRubySite> Sites;
    TMap<FString,int32> Indices;
    TMap<FIntPoint,TArray<int32>> Bins;
    TSet<FString> Seen;
    TArray<int32,TInlineAllocator<12>> Present;
    TSharedPtr<SWidget> HUD;
    TSharedPtr<FRubyPhotoTest> QA;
    FDelegateHandle ExitHandle,Deactivated;
    EMode Mode=EMode::Loading;
    EMode ReturnMode=EMode::Walk;
    EMode Pending=EMode::Front;
    EPage Page=EPage::Pause;
    FString DataDir,FontDir,Failure,District,Toast,Banner,Caption,TourName,PhotoFile;
    int32 PlaceCount=0,Here=INDEX_NONE,Room=INDEX_NONE,Landmark=INDEX_NONE;
    int32 TitleView=0,Pin=INDEX_NONE,NumFast=0,Unlocks=0,ReturnSite=INDEX_NONE;
    int32 Stage=0;
    FPoint LastScan{-1.e8,-1.e8,0};
    double Lens=68.,CloseLens=21.,Desired=68.,Clock=0.,Elapsed=0.,IdleSave=0.,BlockInput=0.;
    double ToastTime=0.,BannerTime=0.,Fps=60.,TitleTime=0.,Waiting=0.,Shutter=0.;
    double DayTransition=0.;
    bool bStarted=false,bInside=false,bZoom=false,bStats=false,bDirty=false,bChanging=false,bTesting=false;
    bool bWaitSave=false,bFirstRun=false,bShutdown=false,bNoAuto=false;
    bool bPlaying() const {return Mode==EMode::Walk || Mode==EMode::Photo;}

    explicit FRubyJourney(AHonglouController& In);
    void Begin();
    void Close();
    void BeforeExit();
    void LostFocus();
    void Tick(float Dt);
    void Press(FKey Key);
    void AdvanceSetup();
    bool Catalogue();
    void Connect();
    void Apply(bool bInit=false);
    void Scan(bool bForce=false);
    bool Know(int32 Id) const;
    bool Visit(int32 Id);
    int32 NearestSite(FPoint P) const;
    FString Key(int32 Id) const;
    FString Label(int32 Id) const;
    FString Place() const;
    FGoal Goal(int32 Id) const;
    void Cue(const FString& Key);
    void Message(const FString& Text,double Time=3.);
    void Announce(const FString& Name,const FString& Sub);
    void Fail(const FString& Reason);
    void Cursor(bool bMenu);
    void SetLens(double Angle);
    void Title(int32 Delta=0);
    void Enter(int32 Slot=-1);
    bool Load(int32 Slot);
    bool Save(int32 Slot,bool bTell=false);
    void Gate(EMode After,bool bSave=false);
    void Resume(bool bPhoto=false);
    void Shell(EPage Next);
    void PageAction(EAction Act,int32 Arg,bool bAuto);
    void Map(int32 Id=INDEX_NONE);
    void Book(int32 Id);
    void PanelClosed();
    void HidePanels();
    void Quit();
    void RequestPhoto(const FString& File=FString(),bool bInterface=false);
    bool CanTravel(int32 Id,FPoint Destination) const;
    bool Travel(int32 Id,FPoint Destination);
    bool Target(int32 Id,FPoint Destination,bool bAuto);
    bool ExternalTarget(const FString& Id,bool bFollow);
    void Tour(int32 Index,bool bFollow);
    void Wander(float Dt);
    void View(float Dt);
    // The anchor is a navigation point, independent of the visibility of any character.
    double ChaseCm=-1.,ShoulderCm=0.;
    void Chase(float Dt);
    void Scene(float Dt);
    void TestTick(float Dt);
    void TestArrival(int32 Id);
    TSharedRef<SWidget> MakeOverlay();
};
