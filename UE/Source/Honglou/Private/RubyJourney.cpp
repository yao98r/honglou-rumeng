#include "RubyJourney.h"
#include "RubyWeather.h"
#include "RubyLanguage.h"
#include "RubyCompany.h"
#include "HonglouGameMode.h"
#include "RubyDoors.h"
#include "RubySeason.h"
#include "RubyTypography.h"
#include "RubyWorld.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Compression.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"
#include "Widgets/SWidget.h"
#include <cmath>

namespace RubyPlayer
{
struct FProspect
{
    FVector View;
    FVector Aim;
    int32 Hour,Climate;
    FString Place;
};
static const FProspect Scenes[]={
    {{200.,-1000.,172.},{1900.,300.,215.},1,1,TEXT("滴翠亭")},
    {{-5600.,-1200.,168.},{-4000.,0.,300.},0,0,TEXT("沁芳亭")},
    {{-1700.,-4142.,168.5},{-600.,-4800.,234.},1,0,TEXT("瀟湘館")},
    {{-10069.,0.,164.},{-8800.,0.,344.},3,4,TEXT("大觀園")}
};
static bool Read(const FString& File,TSharedPtr<FJsonObject>& Result)
{
    FString S;
    if (!FFileHelper::LoadFileToString(S,*File)) return false;
    auto In=TJsonReaderFactory<>::Create(S);
    return FJsonSerializer::Deserialize(In,Result) && Result.IsValid();
}
static double Factor(double Fov)
{
    return std::tan(FMath::DegreesToRadians(.5*Fov));
}
static const TCHAR* Hours[]={TEXT("清晨"),TEXT("晴晝"),TEXT("斜陽"),TEXT("月夜")};
}

FRubyJourney::FRubyJourney(AHonglouController& In) : PC(In), Pref(Cabinet.Settings)
{
    DataDir=FPaths::ProjectContentDir()/TEXT("Honglou/Data");
    FontDir=FPaths::ProjectContentDir()/TEXT("Honglou/Fonts");
}

void FRubyJourney::Begin()
{
#if !UE_BUILD_SHIPPING
    bTesting=FParse::Param(FCommandLine::Get(),TEXT("RubyQA"));
#else
    FString PrivateProfile;
    bTesting=FParse::Param(FCommandLine::Get(),TEXT("StoryProbe")) &&
             FParse::Value(FCommandLine::Get(),TEXT("-UserDir="),PrivateProfile) && !PrivateProfile.IsEmpty();
#endif
    Cabinet.Open(bTesting?FPaths::ProjectSavedDir()/TEXT("RubyTests/Isolated"):FString());
    // Optional shortcut for a walk at eye height. Existing saves remain untouched.
    if (!bTesting && FParse::Param(FCommandLine::Get(),TEXT("FirstPerson")))
        Pref.bFirstPerson=true;
    if (bTesting)
    {
        Pref=FRubyPreferences{};
        Pref.Cap=0;
        Pref.bFullscreen=false;
        Pref.Quality=2;
        Pref.Master=0.;
        int32 Q=2;
        if (FParse::Value(FCommandLine::Get(),TEXT("-RubyQuality="),Q))
            Pref.Quality=FMath::Clamp(Q,0,3);
    }
    if(bTesting && FParse::Param(FCommandLine::Get(),TEXT("RubyEnglish")))
    {
        Pref.bEnglish=Pref.bEnglishSubs=true;
        Pref.BookLanguage=1;
    }
    bFirstRun=Cabinet.bFirst;
    const bool bFonts=FRubyTypography::Initialize(FontDir);
    if (UGameViewportClient* Viewport=PC.GetWorld()->GetGameViewport())
    {
        HUD=MakeOverlay();
        Viewport->AddViewportWidgetContent(HUD.ToSharedRef(),5);
    }
    if (!PC.Eye || !PC.Doors || !PC.Land || !PC.Air || !HUD)
    {
        Fail(TEXT("無法開啟園景與視窗。"));
        return;
    }
    if (!bFonts)
    {
        Fail(TEXT("書法字庫未能載入，請檢查字型資料夾。"));
        return;
    }
    ExitHandle=FCoreDelegates::OnPreExit.AddSP(AsShared(),&FRubyJourney::BeforeExit);
    Deactivated=FCoreDelegates::ApplicationWillDeactivateDelegate.AddSP(AsShared(),&FRubyJourney::LostFocus);
    Cursor(true);
    UE_LOG(LogTemp,Display,TEXT("HL_BEGIN build=UE mode=%s"),bTesting?TEXT("TEST"):TEXT("PLAY"));
}

void FRubyJourney::AdvanceSetup()
{
    switch (Stage)
    {
    case 0: ++Stage; return;
    case 1:
        if (!RubyPlayer::Read(DataDir/TEXT("garden.json"),Garden) ||
            !RubyPlayer::Read(DataDir/TEXT("plan.json"),Plan) ||
            !RubyPlayer::Read(DataDir/TEXT("literature.json"),Literature) ||
            !RubyPlayer::Read(DataDir/TEXT("Concordance.json"),Concordance))
        {Fail(TEXT("宅園與原文資料讀取失敗。"));return;}
        break;
    case 2:
    {
        TArray<uint8> Buffer;
        if (!FFileHelper::LoadFileToArray(Buffer,*(DataDir/TEXT("paths.hb"))) ||
            !Nav.Load(Buffer.GetData(),size_t(Buffer.Num()),
                [](uint8* Dst,size_t Out,const uint8* Src,size_t In) {
                    return Out<=MAX_int32 && In<=MAX_int32 &&
                        FCompression::UncompressMemory(NAME_Zlib,Dst,int32(Out),Src,int32(In));}) ||
            !Nav.Reset() || !Catalogue())
        {Fail(TEXT("步道、樓梯或地名索引無法通過核對。"));return;}
        break;
    }
    case 3:
        if (!PC.Land->Initialize(Garden))
        {Fail(TEXT("未能載入宅園模型。　")+PC.Land->Error());return;}
        break;
    case 4:
        if (!PC.Air->Initialize(Garden,PC.Land->Models()))
        {Fail(TEXT("時令環境未能啟用，請核實天空、聲音與草木素材。"));return;}
        PC.Doors->OnCue=[this](const FString& S){Cue(S);};
        PC.Doors->OnWindow=[this](int32 I,float V){if (IsValid(PC.Air)) PC.Air->SetWindow(I,V);};
        if (!PC.Doors->Initialize(Garden,PC.Land->Models(),Nav))
        {Fail(TEXT("門窗、坐具與通道資料不完整。"));return;}
        break;
    case 5:
    {
        TSharedPtr<FJsonObject> Terms;
        if(!RubyPlayer::Read(DataDir/TEXT("GlossaryEN.json"),Terms) || !RubyLex::Install(Terms))
        {Fail(TEXT("Could not load the local language files."));return;}
        RubyLex::SetEnglish(Pref.bEnglish);
        TSharedPtr<FJsonObject> Doc,CastData;
        TSharedPtr<FJsonObject> English;
        if(!RubyPlayer::Read(DataDir/TEXT("RedThreads.json"),Doc) ||
           !RubyPlayer::Read(DataDir/TEXT("Costume.json"),CastData) ||
           !Tale.Bind(Doc,CastData,*this) ||
           !RubyPlayer::Read(DataDir/TEXT("RedThreadsEN.json"),English) || !Tale.LoadEnglish(English) ||
           !RubyPlayer::Read(DataDir/TEXT("ReelsEN.json"),ReelsEN) || !PrepareCast())
        {Fail(TEXT("情榜、人物或章回書證未能通過核對。"));return;}
        if (!Atlas.Initialize(Garden,Plan,Literature) || !Reader.Initialize(DataDir,FontDir) ||
            !Folio.Initialize(Cabinet,Garden))
        {Fail(TEXT("輿圖、原文或遊園選單未能展開。"));return;}
        Atlas.BindPassages([this](int32 I){return Reader.EnglishPassage(I);});
        Connect();
        Apply(true);
        ++Stage;
        Title();
        return;
    }
    default: return;
    }
    ++Stage;
}

void FRubyJourney::Connect()
{
    Atlas.GetPose=[this](){return Nav.State();};
    Atlas.Nearest=[this](FPoint P,double R){return Nav.Nearest(P,R);};
    Atlas.Route=[this](FPoint A,FPoint B){return Nav.Route(A,B);};
    Atlas.StartWalk=[this](int32 I,FPoint P,bool Auto){return Target(I,P,Auto);};
    Atlas.ClearRoute=[this](){Nav.Clear();TourName.Reset();bDirty=true;};
    Atlas.Visited=[this](int32 I){return Know(I);};
    Atlas.CanTeleport=[this](int32 I,FPoint P){return CanTravel(I,P);};
    Atlas.Teleport=[this](int32 I,FPoint P){return Travel(I,P);};
    Atlas.GetPin=[this](){return Pin;};
    Atlas.SetPin=[this](int32 I){Pin=I;bDirty=true;};
    Atlas.GetRoute=[this](){return Nav.HasRoute()?Nav.Trail():FRubyAtlas::FTrace{};};
    Atlas.GetGoal=[this](){return Nav.HasRoute()?Nav.Target().Id:INDEX_NONE;};
    Atlas.DoorOpen=[this](int32 I){return PC.Doors->IsOpen(I);};
    Atlas.OnClosed=[this](){PanelClosed();};
    Atlas.OnRead=[this](int32 I){ReturnSite=I;Book(I);ReturnMode=EMode::Atlas;};
    Atlas.OnTours=[this](){Shell(EPage::Tours);ReturnMode=EMode::Atlas;};
    Reader.BookMode=[this](){return Pref.BookLanguage;};
    Reader.SwitchBook=[this](int32 Which){Pref.BookLanguage=FMath::Clamp(Which,0,2);Cabinet.SaveSettings();};
    Reader.OnClosed=[this](){PanelClosed();};
    Reader.OnLocationSelected=[this](int32 I){Map(I);};
    Folio.GetContext=[this]()
    {
        FRubyFolio::FContext Info;
        Info.bStarted=bStarted;
        Info.Place=Place();
        Info.District=District;
        Info.Scene=RubyPlayer::Scenes[TitleView].Place;
        Info.Km=Nav.State().DistanceKm;
        Info.Hour=bStarted?Pref.Hour:RubyPlayer::Scenes[TitleView].Hour;
        Info.Climate=bStarted?Pref.Climate:RubyPlayer::Scenes[TitleView].Climate;
        return Info;
    };
    Folio.Tale=&Tale;
    Folio.PlaceLabel=[this](int32 I){return Label(I);};
    Folio.OnDrama=[this](int32 Op,int32 Arg){Drama(ECmd(Op),Arg);};
    Folio.OnScriptKey=[this](FKey K){return ScriptKey(K);};
    Folio.Visited=Atlas.Visited;
    Folio.OnAction=[this](EAction Act,int32 I,bool Auto){PageAction(Act,I,Auto);};
    Folio.OnSave=[this](int32 I){return Save(I);};
    Folio.OnScene=[this](int32 Delta){Title(Delta);};
    Folio.OnSettings=[this](){Apply();};
    Folio.OnSound=[this](const FString& What){Cue(What);};
}

void FRubyJourney::SetLanguage(bool bAll)
{
    if(bAll)
    {
        Pref.bEnglish=!Pref.bEnglish;
        Pref.bEnglishSubs=Pref.bEnglish;
        if(Pref.BookLanguage!=2)Pref.BookLanguage=Pref.bEnglish?1:0;
    }
    RubyLex::SetEnglish(Pref.bEnglish);
    Tale.Language(Pref.bEnglish);
    if(bAll)
    {
        Cabinet.SaveSettings();
        if(Folio.IsOpen())Folio.Refresh();
        if(bPlaying())Message(Pref.bEnglish?TEXT("English    L  /  繁體中文"):TEXT("繁體中文    L  /  English"),2.);
    }
}
void FRubyJourney::Apply(bool bInit)
{
    Pref.Clamp();
    SetLanguage(false);
    PC.Air->SetQuality(Pref.Quality);
    PC.Doors->SetQuality(Pref.Quality);
    PC.Air->ConfigureSound(float(Pref.Master),float(Pref.Music),float(Pref.Ambient),float(Pref.FX));
    if (bStarted)
    {
        PC.Air->SetTime(Pref.Hour,Pref.Climate,Pref.WeatherMode,Pref.WeatherTime);
        Desired=Pref.Fov;
        SetLens(Desired);
        View(0.f);
    }
    else if (!bInit)
    {
        const auto& P=RubyPlayer::Scenes[TitleView];
        PC.Land->SetView(P.View.Y*.01,-P.View.X*.01,Pref.Quality);
    }
    if (!bTesting && GEngine && !GIsEditor)
    {
        const float Caps[]={0.f,60.f,90.f,120.f};
        GEngine->SetMaxFPS(Caps[Pref.Cap]);
        if (auto* Options=GEngine->GetGameUserSettings())
        {
            const auto Wanted=Pref.bFullscreen?EWindowMode::WindowedFullscreen:EWindowMode::Windowed;
            if (Options->GetFullscreenMode()!=Wanted)
            {
                Options->SetFullscreenMode(Wanted);
                Options->ApplyResolutionSettings(false);
            }
        }
    }
}

void FRubyJourney::Cursor(bool bMenu)
{
    BlockInput=.18;
    bZoom=false;
    if (PC.PlayerInput) PC.PlayerInput->FlushPressedKeys();
    PC.bShowMouseCursor=bMenu;
    if (bMenu)
    {
        FInputModeGameAndUI M;
        M.SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC.SetInputMode(M);
    }
    else
    {
        FInputModeGameOnly M;
        M.SetConsumeCaptureMouseDown(true);
        PC.SetInputMode(M);
        if (FSlateApplication::IsInitialized())
            FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
    }
}

void FRubyJourney::SetLens(double Angle)
{
    Lens=Angle;
    auto* Camera=PC.Eye->GetCameraComponent();
    int32 W=0,H=0;
    PC.GetViewportSize(W,H);
    const double Aspect=(W>0 && H>0)?double(W)/H:16./9.;
    const double Horizontal=FMath::RadiansToDegrees(2.*std::atan(Aspect*RubyPlayer::Factor(Angle)));
    Camera->SetFieldOfView(float(FMath::Clamp(Horizontal,3.,155.)));
}


void FRubyJourney::HidePanels()
{
    TGuardValue<bool> Guard(bChanging,true);
    if (Folio.IsOpen()) Folio.Close();
    if (Atlas.IsOpen()) Atlas.Close();
    if (Reader.IsOpen()) Reader.Close();
}
void FRubyJourney::PanelClosed()
{
    if (bChanging || bShutdown || Mode==EMode::Loading || Mode==EMode::Failure) return;
    const EMode Back=ReturnMode;
    ReturnMode=EMode::Walk;
    if (Back==EMode::Script && Tale.Active()) DrawTale(Tale.Sheet);
    else if (Back==EMode::Atlas) Map(ReturnSite);
    else if (!bStarted) Shell(EPage::Front);
    else if (Back==EMode::Folio) Shell(EPage::Pause);
    else Resume(Back==EMode::Photo);
}
void FRubyJourney::Map(int32 Id)
{
    if (!bStarted) {Enter();if (!bStarted) return;}
    HidePanels();
    ReturnSite=Id;
    ReturnMode=EMode::Walk;
    Mode=EMode::Atlas;
    Cursor(true);
    Cue(TEXT("page"));
    Atlas.Open(Id);
    if (!Atlas.IsOpen()) Fail(TEXT("無法展開輿圖。"));
}
void FRubyJourney::Book(int32 Id)
{
    const EMode Prev=Mode;
    HidePanels();
    ReturnMode=Prev==EMode::Folio?EMode::Folio:EMode::Walk;
    Mode=EMode::Reader;
    Cursor(true);
    Cue(TEXT("page"));
    const int32 I=Sites.IsValidIndex(Id)?Id:(bStarted?NearestSite(Nav.State().At):INDEX_NONE);
    const int32 R=I>=PlaceCount?I-PlaceCount:INDEX_NONE;
    const int32 PlaceId=I>=0?Sites[I].Match:INDEX_NONE;
    Reader.Open(I>=0?FMath::Max(1,Sites[I].Chapter):1,R,PlaceId);
    if (!Reader.IsOpen()) Fail(TEXT("無法開啟原文。"));
}
void FRubyJourney::Shell(EPage Next)
{
    HidePanels();
    ReturnMode=EMode::Walk;
    Page=Next;
    Mode=Next==EPage::Front?EMode::Front:EMode::Folio;
    Cursor(true);
    Folio.Open(Next);
    if (!Folio.IsOpen()) Fail(TEXT("無法展開遊園選單。"));
}
void FRubyJourney::PageAction(EAction Act,int32 Arg,bool bAuto)
{
    switch (Act)
    {
    case EAction::Begin: LeaveStory(); Enter(); break;
    case EAction::Load: Enter(Arg); break;
    case EAction::Resume: Resume(); break;
    case EAction::Back: PanelClosed(); break;
    case EAction::Reader: Book(bStarted?Here:INDEX_NONE); break;
    case EAction::Atlas: Map(Arg); break;
    case EAction::Photo: Resume(true); break;
    case EAction::Front:
        if (bStarted && !bNoAuto) Save(0);
        Title(); break;
    case EAction::Quit: Quit(); break;
    case EAction::Tour: Tour(Arg,bAuto); break;
    }
}

void FRubyJourney::Gate(EMode After,bool bSave)
{
    HidePanels();
    if(Company)Company->Show(false);
    ChaseCm=-1.;ShoulderCm=0.;
    Nav.CameraMode(false,false,false);
    bWaitSave=bSave;
    Pending=After;
    Mode=EMode::Loading;
    Waiting=0.;
    Cursor(true);
}
void FRubyJourney::Title(int32 Delta)
{
    LeaveStory();
    TitleView=(TitleView+Delta+int32(UE_ARRAY_COUNT(RubyPlayer::Scenes)))%int32(UE_ARRAY_COUNT(RubyPlayer::Scenes));
    const auto& S=RubyPlayer::Scenes[TitleView];
    if (bStarted)
    {
        PC.Doors->Stand(Nav);
        Seen.Reset();
        TourName.Reset();
        Present.Reset();
        Here=Room=Landmark=Pin=INDEX_NONE;
        District.Reset();
        bInside=false;
        bStarted=false;
        PC.Doors->Restore({},Nav);
    }
    FPoint Focus{S.View.Y*.01,-S.View.X*.01,0};
    if (auto P=Nav.Nearest(Focus,12.)) Nav.Reset(*P);
    PC.Doors->Refresh(Nav);
    PC.Air->SetTime(S.Hour,S.Climate);
    PC.Air->SetView(S.View,false,true);
    TitleTime=0.;
    BannerTime=ToastTime=0.;
    Scene(0.f);
    PC.Land->SetView(Focus.X,Focus.Z,Pref.Quality);
    if (Delta && Folio.IsOpen()) Folio.Refresh();
    else Gate(EMode::Front);
}
void FRubyJourney::Scene(float Dt)
{
    TitleTime+=Dt;
    const auto& S=RubyPlayer::Scenes[TitleView];
    FVector Target=S.Aim;
    const double Len=(S.Aim-S.View).Size();
    Target.Y+=std::sin(TitleTime*.145)*.022*Len;
    Target.Z+=std::sin(TitleTime*.123)*.008*Len;
    PC.Eye->SetActorLocationAndRotation(S.View,(Target-S.View).Rotation());
    PC.Air->SetView(S.View,false,true);
    SetLens(50.);
}

void FRubyJourney::Enter(int32 Slot)
{
    HidePanels();
    if (Slot<0)
    {
        PC.Doors->Stand(Nav);
        if (!Nav.Reset())
        {
            Fail(TEXT("未能在園門口找到落腳處。"));
            return;
        }
        Nav.SetDistanceKm(0.);
        Seen.Reset();
        Unlocks=0;
        Pin=INDEX_NONE;
        TourName.Reset();
        PC.Doors->Restore({},Nav);
        Visit(0);
        bNoAuto=false;
    }
    else if (!Load(Slot))
    {
        const FString Note=Cabinet.Issue.IsEmpty()?TEXT("未能讀取這卷記錄。"):Cabinet.Issue;
        Shell(bStarted?EPage::Pause:EPage::Front);
        Message(Note);
        UE_LOG(LogTemp,Warning,TEXT("HL_LOAD_REJECTED %d %s"),Slot,*Note);
        return;
    }
    bStarted=true;
    BannerTime=0.;
    Clock=IdleSave=0.;
    Scan(true);
    if(Tale.Active())
    {
        Approach();
        if(!Tale.Phase && !Tale.bNear && !Nav.HasRoute())Nav.SetGoal(Goal(Tale.Beat().Site),false);
    }
    Apply();
    Gate(Tale.Active() && Tale.Phase!=0?EMode::Script:EMode::Walk,Slot<0 || !bNoAuto);
    if (Slot<0)
        Message(TEXT("E 開門　M 輿圖　V 切換第一、第三人稱　F1 指南"),7.);
    else if (bNoAuto)
        Message(!Cabinet.Issue.IsEmpty()?Cabinet.Issue:FString(TEXT("已從備援記錄歸來，請另存一卷。")),6.);
    else Message(TEXT("重遊　")+Place(),4.);
}
void FRubyJourney::Resume(bool bPhoto)
{
    if (!bStarted) {Shell(EPage::Front);return;}
    HidePanels();
    Mode=bPhoto?EMode::Photo:EMode::Walk;
    ReturnMode=EMode::Walk;
    Cursor(false);
    SetLens(Pref.Fov);
    Desired=Lens;
    Nav.CameraMode(!bPhoto && !PC.Doors->IsSeated(),Pref.bAssistCamera,bInside,Pref.bFirstPerson);
    if (bPhoto)
    {
        if (Nav.Following()) Nav.Follow(false);
        Message(TEXT("滾輪調視角　Enter 留景　P 返回"),3.);
    }
    View(0.f);
    if(Company)Company->Walk(0.f);
}

bool FRubyJourney::CanTravel(int32 I,FPoint P) const
{
    if (!bStarted || bShutdown || Mode!=EMode::Atlas || !IsValid(PC.Doors) || !Nav.Walkable(P)) return false;
    // A registered destination must match its surveyed point, including floor.
    // Refresh opens a door when a registered entrance sits on its threshold.
    if (I!=INDEX_NONE) return Sites.IsValidIndex(I) && Sites[I].Point==P && std::isfinite(Sites[I].Yaw);
    // A free pick must already be clear of both shut and swinging door panels.
    return PC.Doors->Blocking(P)<0 && !PC.Doors->PanelBetween(P,P,.19);
}

bool FRubyJourney::Travel(int32 I,FPoint P)
{
    if (!CanTravel(I,P)) return false;
    const double Yaw=I==INDEX_NONE?Nav.State().Yaw:Sites[I].Yaw;
    PC.Doors->Stand(Nav);
    // Reset clears the old itinerary and motion while retaining walked km.
    if (!Nav.Reset(P,Yaw,-.022)) return false;
    TourName.Reset();
    bDirty=true;
    BannerTime=0.;
    ChaseCm=-1.;ShoulderCm=0.;
    if (Company) Company->Show(false);
    PC.Doors->Refresh(Nav);
    Scan(true);
    if (I!=INDEX_NONE) Visit(I);
    View(0.f);
    // Atlas removes itself as soon as this callback succeeds.
    Mode=EMode::Loading;
    Pending=EMode::Walk;
    Waiting=0.;
    bWaitSave=true;
    if(Tale.Active())
    {
        Approach();
        if(!Tale.Phase && !Tale.bNear)Nav.SetGoal(Goal(Tale.Beat().Site),false);
    }
    Cue(TEXT("bell"));
    Message(RubyLex::English()?TEXT("Arrived at ")+RubyLex::Text(Label(I)):TEXT("抵達　")+Label(I));
    return true;
}
bool FRubyJourney::Target(int32 I,FPoint P,bool bAuto)
{
    if (!bStarted) return false;
    const FGoal G=Sites.IsValidIndex(I)?Goal(I):FGoal{P,INDEX_NONE,Nav.State().Yaw};
    if (!Nav.SetGoal(G,bAuto)) return false;
    PC.Doors->Stand(Nav);
    bDirty=true;
    TourName.Reset();
    ReturnMode=EMode::Walk;
    Message((bAuto?FString(TEXT("循路前往　")):FString(TEXT("步行至　")))+Label(I));
    Cue(TEXT("mark"));
    return true;
}
bool FRubyJourney::ExternalTarget(const FString& Id,bool bFollow)
{
    const int32* Index=Indices.Find(Id);
    if (!Index || !bStarted || !bPlaying()) return false;
    return Target(*Index,Sites[*Index].Point,bFollow);
}
void FRubyJourney::Tour(int32 Index,bool bFollow)
{
    if (Index<0 || Index>=Folio.TourCount()) {PanelClosed();return;}
    const auto& Stops=Folio.TourStops(Index);
    if (Stops.IsEmpty()) {PanelClosed();return;}
    if (!bStarted) Enter();
    if (!bStarted) return;
    PC.Doors->Stand(Nav);
    std::vector<FGoal> List;
    for (int32 I:Stops) if (Sites.IsValidIndex(I)) List.push_back(Goal(I));
    if (!Nav.SetTour(std::move(List),bFollow))
    {
        Message(TEXT("此處暫時無法通往旅程起點。"));
    }
    else
    {
        TourName=Folio.TourName(Index);
        Message(TourName+(bFollow?TEXT("　循路啟程"):TEXT("　按 F 循路前往")),4.);
        bDirty=true;
    }
    if (Mode!=EMode::Loading) Resume();
}


bool FRubyJourney::Save(int32 Slot,bool bTell)
{
    if (!bStarted || !IsValid(PC.Doors) || !Nav.Ready() || (!bTell && Slot==0 && bNoAuto)) return false;
    FRubyEntry E;
    const auto& Pose=Nav.State();
    E.At=Pose.At;
    E.Name=Place();
    E.District=District;
    E.World=TEXT("honglou-garden");
    E.Version=TEXT("2.0.0");
    E.Height=Nav.Height(E.At);
    E.bHasHeight=true;
    E.Km=Pose.DistanceKm;
    E.Yaw=Pose.Yaw;
    E.Pitch=Pose.Pitch;
    E.Seat=PC.Doors->CaptureSeat();
    E.Doors=PC.Doors->Snapshot();
    E.Marker=Key(Pin);
    E.Visited=Seen.Array();
    E.Visited.Sort();
    E.Hour=Pref.Hour;
    E.Climate=Pref.Climate;
    E.WeatherMode=Pref.WeatherMode;
    E.WeatherTime=Pref.WeatherTime;
    E.bGuide=Pref.bGuide;
    E.bAmbientClock=Pref.bAmbientClock;
    if (Nav.HasRoute())
    {
        const auto& G=Nav.Target();
        E.bHasMark=true;
        E.Mark=G.At;
        E.MarkKey=Key(G.Id);
        E.TourName=TourName;
        for (const auto& Stop:Nav.Stops())
            if (Sites.IsValidIndex(Stop.Id)) E.Tour.Add(Key(Stop.Id));
    }
    Tale.Record(E);
    const bool bOk=Cabinet.Write(Slot,E);
    IdleSave=0.;
    if (bOk)
    {
        bDirty=false;
        bNoAuto=false;
        if (bTell) Message(TEXT("已寫入自動記錄。"));
    }
    else Message(Cabinet.Issue);
    return bOk;
}

bool FRubyJourney::Load(int32 Slot)
{
    FRubyEntry E;
    if (!Cabinet.Read(Slot,E)) return false;
    if (!Tale.Restore(E,false))
    {Cabinet.Issue=TEXT("此卷的角色與章回未能對上，已保留原有記錄。");return false;}
    FPoint P=E.At;
    bool bRepair=false;
    if (!Nav.Walkable(P) || (E.bHasHeight && FMath::Abs(Nav.Height(P)-E.Height)>.64))
    {
        bRepair=true;
        double Best=1.e15;
        FPoint At{0.,100.,0};
        // Recover on the accessible side of an exterior doorway if a floor has moved.
        for (const auto& V:Garden->GetArrayField(TEXT("doors")))
        {
            const auto& D=V->AsObject();
            if (D->GetNumberField(TEXT("level"))!=0.) continue;
            const double A=D->GetNumberField(TEXT("r"));
            const double X=D->GetNumberField(TEXT("x"))+1.65*std::sin(A);
            const double Z=D->GetNumberField(TEXT("z"))+1.65*std::cos(A);
            const double R=FMath::Square(X-E.At.X)+FMath::Square(Z-E.At.Z);
            if (R>=Best) continue;
            auto Free=Nav.Nearest({X,Z,0},1.25);
            if (Free && Nav.Walkable(*Free)) {At=*Free;Best=R;}
        }
        P=At;
    }
    if (!Nav.Walkable(P)) return false;
    PC.Doors->Stand(Nav);
    if (!Nav.Reset(P,E.Yaw,E.Pitch)) return false;
    Nav.SetDistanceKm(E.Km);
    PC.Doors->Restore(E.Doors,Nav);
    if (!bRepair) PC.Doors->RestoreSeat(E.Seat,Nav);
    Pref.Hour=E.Hour;
    Pref.Climate=E.Climate;
    Pref.WeatherMode=E.WeatherMode;
    Pref.WeatherTime=E.WeatherTime;
    Pref.bGuide=E.bGuide;
    Pref.bAmbientClock=E.bAmbientClock;
    Pref.Clamp();
    Seen.Reset();
    Unlocks=0;
    for (const FString& S:E.Visited)
    {
        if (const int32* I=Indices.Find(S)) Visit(*I);
    }
    const int32* Found=Indices.Find(E.Marker);
    Pin=Found?*Found:INDEX_NONE;
    TourName.Reset();
    if (E.bHasMark)
    {
        std::vector<FGoal> Goals;
        if (const int32* I=Indices.Find(E.MarkKey)) Goals.push_back(Goal(*I));
        else if (Nav.Walkable(E.Mark)) Goals.push_back({E.Mark,INDEX_NONE,E.Yaw});
        for (const FString& Id:E.Tour)
            if (const int32* I=Indices.Find(Id)) Goals.push_back(Goal(*I));
        if (!Goals.empty() && Nav.SetTour(std::move(Goals),false))
            TourName=E.TourName;
    }
    if (!Tale.Restore(E,true))return false;
    bNoAuto=Cabinet.bUsedBackup || Cabinet.bUsedTemporary || bRepair;
    if (bRepair) Cabinet.Issue=TEXT("原樓面已變動，已移至附近門外。請另存一卷。");
    return true;
}

void FRubyJourney::Message(const FString& Text,double Time)
{
    Toast=Text;
    ToastTime=Time;
}
void FRubyJourney::Announce(const FString& Name,const FString& Sub)
{
    Caption=Sub;
    Banner=Name;
    BannerTime=3.65;
}
void FRubyJourney::Cue(const FString& What)
{
    if (IsValid(PC.Air)) PC.Air->PlayCue(What);
}
void FRubyJourney::Fail(const FString& Reason)
{
    UE_LOG(LogTemp,Error,TEXT("HL_RUNTIME_FAILED %s"),*Reason);
    Failure=Reason;
    Mode=EMode::Failure;
    HidePanels();
    Cursor(true);
    if (bTesting) FPlatformMisc::RequestExitWithStatus(false,7);
}
void FRubyJourney::BeforeExit()
{
    if (!bShutdown && bStarted && !bNoAuto && !bTesting && IsValid(PC.Doors)) Save(0);
    if (!bShutdown && Stage>=6 && !bTesting) Cabinet.SaveSettings();
    bShutdown=true;
}
void FRubyJourney::LostFocus()
{
    if (bTesting || bShutdown || !bStarted) return;
    if (Mode==EMode::Film)
    {
        if(Company && Company->bReady && !Company->bPaused)Company->Pause();
        return;
    }
    if(!bPlaying())return;
    if (Nav.Following()) Nav.Follow(false);
    Shell(EPage::Pause);
}
void FRubyJourney::Close()
{
    if (ExitHandle.IsValid()) FCoreDelegates::OnPreExit.Remove(ExitHandle);
    if (Deactivated.IsValid()) FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(Deactivated);
    BeforeExit();
    Mode=EMode::Stopping;
    bChanging=true;
    Company.Reset();
    Folio.Shutdown();
    Reader.Shutdown();
    Atlas.Shutdown();
    if (IsValid(PC.Doors)) {PC.Doors->OnCue=nullptr;PC.Doors->OnWindow=nullptr;}
    if (HUD && PC.GetWorld() && FSlateApplication::IsInitialized())
    {
        if (UGameViewportClient* V=PC.GetWorld()->GetGameViewport()) V->RemoveViewportWidgetContent(HUD.ToSharedRef());
    }
    HUD.Reset();
}
void FRubyJourney::Quit()
{
    BeforeExit();
    Mode=EMode::Stopping;
    UKismetSystemLibrary::QuitGame(&PC,&PC,EQuitPreference::Quit,false);
}
void FRubyJourney::RequestPhoto(const FString& File,bool bInterface)
{
    if (FScreenshotRequest::IsScreenshotRequested() || !PhotoFile.IsEmpty()) return;
    const FString Folder=Cabinet.Folder/TEXT("留景");
    if (File.IsEmpty())
    {
        if (!IFileManager::Get().MakeDirectory(*Folder,true))
        {Message(TEXT("無法建立留景資料夾。"));return;}
        PhotoFile=Folder/(TEXT("紅樓入夢-")+FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-%s"))+TEXT(".png"));
    }
    else PhotoFile=File;
    Shutter=0.;
    FScreenshotRequest::RequestScreenshot(PhotoFile,bInterface,false);
}

void FRubyJourney::Press(FKey K)
{
    if (Mode==EMode::Failure)
    {
        if (K==EKeys::Escape || K==EKeys::Enter) Quit();
        return;
    }
    if (bShutdown || Mode==EMode::Loading || Mode==EMode::Stopping) return;
    if(K==EKeys::L && (Mode==EMode::Film || bPlaying())){SetLanguage(true);return;}
    if (K==EKeys::F11)
    {
        Pref.bFullscreen=!Pref.bFullscreen;
        Apply();
        Cabinet.SaveSettings();
        return;
    }
    if (Mode==EMode::Film)
    {
        if(K==EKeys::U){Pref.bEnglishSubs=!Pref.bEnglishSubs;Cabinet.SaveSettings();return;}
        if(K==EKeys::Escape || K==EKeys::Enter)EndFilm();
        else if(Company && (K==EKeys::SpaceBar || K==EKeys::LeftMouseButton))Company->Pause();
        else if(K==EKeys::R && Company){if(!PlayRoll(false))EndFilm();}
        else if(K==EKeys::C && (bChapterPlay || HasNextFilm()))
        {
            bChapterPlay=!bChapterPlay;
            UE_LOG(LogTemp,Display,TEXT("HL_CHAPTER mode=%d"),int32(bChapterPlay));
        }
        return;
    }
    if (!bPlaying() || !bStarted) return;
    const bool bCameraKey=Mode==EMode::Walk && (K==EKeys::C || K==EKeys::MiddleMouseButton || K==EKeys::Home || K==EKeys::X || K==EKeys::V);
    // Protect the first pointer release when leaving a menu. A keyboard
    // shortcut to another page is intentional, even on the same frame.
    const bool bPageKey=Mode==EMode::Walk && (K==EKeys::J || K==EKeys::M || K==EKeys::T || K==EKeys::Y || K==EKeys::F1);
    if (BlockInput>.12 && !bCameraKey && !bPageKey) return;
    if (K==EKeys::MouseScrollUp || K==EKeys::MouseScrollDown)
    {
        const double Step=K==EKeys::MouseScrollDown?1.:-1.;
        if (Mode==EMode::Photo) Desired=FMath::Clamp(Desired*std::pow(1.109,Step),6.5,98.);
        else if (bZoom) CloseLens=FMath::Clamp(CloseLens*std::pow(1.157,Step),5.8,53.);
        return;
    }
    if (K==EKeys::F12) { RequestPhoto();return; }
    if (Mode==EMode::Photo)
    {
        if (K==EKeys::Escape || K==EKeys::P) Resume();
        else if (K==EKeys::Enter) RequestPhoto();
        return;
    }
    if(Tale.Active() && (K==EKeys::K || K==EKeys::Enter || (K==EKeys::E && Tale.bNear && Tale.Phase==0)))
    {
        if(K==EKeys::E && Tale.bNear && !Tale.Phase) Drama(ECmd::Act);
        else Drama(ECmd::Read);
        return;
    }
    if(K==EKeys::V)
    {
        Pref.bFirstPerson=!Pref.bFirstPerson;
        Nav.CameraMode(!bZoom && !PC.Doors->IsSeated(),Pref.bAssistCamera,bInside,Pref.bFirstPerson);
        ChaseCm=-1.;ShoulderCm=0.;
        View(0.f);
        if(Company)Company->Walk(0.f);
        Cabinet.SaveSettings();
        Message(Pref.bFirstPerson?TEXT("第一人稱　V 切回第三人稱"):TEXT("第三人稱　V 切回第一人稱"),1.9);
        return;
    }
    if(Tale.Active() && K==EKeys::M) {Drama(ECmd::Route);return;}
    if(Tale.Active() && K==EKeys::J && !bZoom)
    {
        if(ShowSource())ReturnMode=EMode::Walk;
        return;
    }
    if(Tale.Active() && K==EKeys::F && !Tale.bNear && !Tale.Phase &&
        (!Nav.HasRoute() || Nav.Target().Id!=Tale.Beat().Site)) {Drama(ECmd::Guide);return;}
    if (K==EKeys::Escape) Shell(EPage::Pause);
    else if (K==EKeys::M) Map();
    else if (K==EKeys::J) Book(Here);
    else if (K==EKeys::T) Shell(EPage::Options);
    else if (K==EKeys::Y) Shell(EPage::Weather);
    else if (K==EKeys::P) Resume(true);
    else if (K==EKeys::F1) Shell(EPage::Help);
    else if (K==EKeys::F3) bStats=!bStats;
    else if (K==EKeys::F5) Save(0,true);
    else if (K==EKeys::F6) Shell(EPage::Save);
    else if (K==EKeys::F9) Shell(EPage::Load);
    else if (K==EKeys::E || K==EKeys::LeftMouseButton)
    {
        if (PC.Doors->Interact(Nav)) bDirty=true;
        else if (K==EKeys::E) Message(PC.Doors->Prompt().IsEmpty()?TEXT("靠近門窗或坐具，再對準它。"):TEXT("稍退半步，讓門扇合上。"));
    }
    else if (K==EKeys::C || K==EKeys::MiddleMouseButton || K==EKeys::Home)
    {
        if (!bZoom && !PC.Doors->IsSeated())
        {
            Nav.CameraMode(true,Pref.bAssistCamera,bInside,Pref.bFirstPerson);
            Nav.CentreView();
            Message(TEXT("視角回正"),1.1);
        }
    }
    else if (K==EKeys::X)
    {
        Pref.bAssistCamera=!Pref.bAssistCamera;
        Nav.CameraMode(!bZoom && !PC.Doors->IsSeated(),Pref.bAssistCamera,bInside,Pref.bFirstPerson);
        Cabinet.SaveSettings();
        Message(Pref.bAssistCamera?TEXT("自動視角　開　　C 回正"):TEXT("自動視角　關　　X 恢復跟隨"),2.2);
    }
    else if (K==EKeys::H)
    {
        Pref.bHud=!Pref.bHud;
        Cabinet.SaveSettings();
    }
    else if (K==EKeys::G)
    {
        Pref.bGuide=!Pref.bGuide;
        Cabinet.SaveSettings();
        Message(Pref.bGuide?TEXT("步行指引已顯示"):TEXT("步行指引已收起"));
    }
    else if (K==EKeys::F)
    {
        if (!Nav.HasRoute() && Tale.Active() && !Tale.Phase && !Tale.bNear)
        {
            const int32 Id=Tale.Beat().Site;
            if (!Target(Id,Sites[Id].Point,true)) Message(TEXT("步道不通，按 K 查看劇情去處。"));
        }
        else if (!Nav.HasRoute()) Message(TEXT("先按 M 展開輿圖，選一處想去的地方。"));
        else
        {
            PC.Doors->Stand(Nav);
            if (!Nav.Follow(!Nav.Following())) Message(TEXT("無法接上下段步道。"));
            else Message(Nav.Following()?TEXT("循路漫遊　按方向鍵環視"):TEXT("已停步　按 F 繼續"));
        }
    }
}

void FRubyJourney::View(float Dt)
{
    const auto& Pose=Nav.State();
    const FVector Eye=PC.Doors->EyeCm(Pose);
    const FRotator Orientation(FMath::RadiansToDegrees(Pose.Pitch),-FMath::RadiansToDegrees(Pose.Yaw),0.);
    const bool Free=Mode==EMode::Walk && !bZoom && !PC.Doors->IsSeated();
    if (Free && !Pref.bFirstPerson)Chase(Dt);
    else
    {
        if(Pref.bFirstPerson){ChaseCm=0.;ShoulderCm=0.;}
        PC.Eye->SetActorLocationAndRotation(Eye,Orientation);
        PC.Air->SetView(Eye,bInside,!bPlaying());
    }
    PC.Land->SetView(Pose.At.X,Pose.At.Z,Pref.Quality);
    if (Dt>0. && Pose.Moved>0. && !PC.Doors->IsSeated())
        PC.Air->Stride(float(Pose.Moved*100.),Pose.Surface,Pose.Running);
}
void FRubyJourney::Wander(float Dt)
{
    const bool bInput=BlockInput<=0.;
    const auto Held=[this,bInput](const FKey& K){return bInput && PC.IsInputKeyDown(K);};
    const bool bPhoto=Mode==EMode::Photo;
    const bool bFocus=!bPhoto && (Held(EKeys::Q) || Held(EKeys::RightMouseButton));
    if (bFocus && !bZoom && Nav.Following()) Nav.Follow(false);
    bZoom=bFocus;
    if (!bPhoto) Desired=bZoom?CloseLens:Pref.Fov;
    const double Angle=FMath::Lerp(Lens,Desired,1.-std::exp(-19.5*Dt));
    SetLens(FMath::Abs(Angle-Desired)<.01?Desired:Angle);
    const double Precision=FMath::Clamp(RubyPlayer::Factor(Lens)/RubyPlayer::Factor(Pref.Fov),.025,1.32);
    float DX=0.f,DY=0.f;
    if (bInput && !bTesting) PC.GetInputMouseDelta(DX,DY);
    const double Mult=(.000515+.00356*Pref.Sensitivity)*Precision;
    const double Horizontal=(int(Held(EKeys::Right))-int(Held(EKeys::Left)))*Dt*1.76*Precision;
    const double Vertical=(int(Held(EKeys::Down))-int(Held(EKeys::Up)))*Dt*1.32*Precision;
    Nav.CameraMode(!bPhoto && !bZoom && !PC.Doors->IsSeated(),Pref.bAssistCamera,bInside,Pref.bFirstPerson);
    Nav.Look(DX*Mult+Horizontal,DY*Mult*(Pref.bReverse?1.:-1.)+Vertical);
    const double Forward=int(Held(EKeys::W))-int(Held(EKeys::S));
    const double Right=int(Held(EKeys::D))-int(Held(EKeys::A));
    if (PC.Doors->IsSeated() && (Forward!=0. || Right!=0.)) PC.Doors->Stand(Nav);
    Nav.Tick(Dt,Right,Forward,Held(EKeys::LeftShift) || Held(EKeys::RightShift),
        (bPhoto || bZoom || PC.Doors->IsSeated() || Pref.bFirstPerson || !Tale.Active() || Tale.bOverShoulder)?0.:Precision*Pref.Sway);
    PC.Doors->Advance(Nav,Dt);
    Scan();
    if(Tale.Active())Approach();
    FGoal Arrived;
    while (Nav.PopArrival(Arrived))
    {
        Visit(Arrived.Id);
        if (bTesting) TestArrival(Arrived.Id);
        Message(TEXT("已抵達　")+Label(Arrived.Id));
        Cue(TEXT("mark"));
        if (!Nav.HasRoute()) TourName.Reset();
    }
    View(Dt);
    // Count only time spent walking. The book, map, camera and films hold the forecast.
    if (Mode==EMode::Walk && Pref.WeatherMode==RubyWeather::Variable)
    {
        Pref.WeatherTime=RubyWeather::Wrap(Pref.WeatherTime+Dt);
        PC.Air->SetTime(Pref.Hour,Pref.Climate,Pref.WeatherMode,Pref.WeatherTime);
    }
    if (bTesting) return;
    IdleSave+=Dt;
    if (!bNoAuto && (IdleSave>75. || (bDirty && IdleSave>12.))) Save(0);
    if (Pref.bAmbientClock)
    {
        Clock+=Dt;
        if (Clock>=324.)
        {
            Clock-=324.;
            Pref.Hour=(Pref.Hour+1)%4;
            PC.Air->SetTime(Pref.Hour,Pref.Climate,Pref.WeatherMode,Pref.WeatherTime);
            Message(RubyPlayer::Hours[Pref.Hour]);
            bDirty=true;
        }
    }
}
void FRubyJourney::Tick(float Dt)
{
    if (bShutdown || Mode==EMode::Failure || Mode==EMode::Stopping) return;
    if (Stage<6){AdvanceSetup();return;}
    if (!PC.Land->IsValidWorld())
    {
        Fail(PC.Land->Error());
        return;
    }
    Fps=FMath::Lerp(Fps,1./FMath::Max(.001,double(Dt)),FMath::Clamp(double(Dt)*3.,.001,1.));
    Elapsed+=Dt;
    BlockInput-=Dt;
    if (Mode==EMode::Loading)
    {
        Waiting+=Dt;
        if (PC.Land->IsReady() && Waiting>.12)
        {
            UE_LOG(LogTemp,Display,TEXT("HL_VIEW_READY location=%s tiles=%d elapsed=%.2f"),
                bStarted?*Place():*RubyPlayer::Scenes[TitleView].Place,PC.Land->LoadedSectors(),Waiting);
            if (Pending==EMode::Front) Shell(EPage::Front);
            else if(Pending==EMode::Script && Tale.Active())
            {
                Approach();
                const bool bNext=bChapterPlay && !Tale.Phase && Tale.bNear;
                if(!bNext){bChapterPlay=false;DrawTale(Tale.Phase==2?ESheet::End:ESheet::Scene);}
                if (bWaitSave && !bTesting && !bNoAuto) Save(0);
                bWaitSave=false;
                if(bNext)StartFilm(false);
            }
            else
            {
                Resume();
                if (bWaitSave && !bTesting && !bNoAuto) Save(0);
                bWaitSave=false;
            }
        }
        return;
    }
    if (!PhotoFile.IsEmpty())
    {
        Shutter+=Dt;
        if (!FScreenshotRequest::IsScreenshotRequested() && Shutter>.12)
        {
            if (IFileManager::Get().FileSize(*PhotoFile)>16)
            {
                UE_LOG(LogTemp,Display,TEXT("HL_FRAME_SAVED %s"),*PhotoFile);
                if (!bTesting){Cue(TEXT("mark"));Message(TEXT("已保存到「留景」"));}
                PhotoFile.Reset();
            }
            else if (Shutter>7.)
            {
                UE_LOG(LogTemp,Warning,TEXT("HL_FRAME_FAILED %s"),*PhotoFile);
                Message(TEXT("無法保存這張留景。"));
                PhotoFile.Reset();
            }
        }
    }
    if(Mode==EMode::Film)Shoot(Dt);
    else if (bPlaying())
    {
        BannerTime=FMath::Max(0.,BannerTime-Dt);
        ToastTime=FMath::Max(0.,ToastTime-Dt);
        Wander(Dt);
    }
    else if (Mode==EMode::Capture) PC.Air->SetView(PC.Eye->GetActorLocation(),bInside,false);
    else if (!bStarted) Scene(Dt);
    else PC.Air->SetView(PC.Eye->GetActorLocation(),bInside,true);
    if (Mode!=EMode::Film && Company) CastTick(Dt);
    if (bTesting) TestTick(Dt);
}


// The rendered garden has no per-prop collision components. Sweep through its
// surveyed walk grid and the actual moving door panels, in the same world frame.
void FRubyJourney::Chase(float Dt)
{
    const auto& Pose=Nav.State();
    const FPoint At=Pose.At;
    const FVector Eye=PC.Doors->EyeCm(Pose);
    const double Yaw=-FMath::RadiansToDegrees(Pose.Yaw);
    const double Tilt=FMath::RadiansToDegrees(Pose.Pitch);
    const FVector Forward=FRotator(0.,Yaw,0.).Vector();
    const FVector Right=FRotator(0.,Yaw+90.,0.).Vector();
    const double Normal=bInside?198.:311.;
    const bool Guided=Nav.Following() && Nav.Tracking();
    const auto PointAt=[&](const FVector& V)->FPoint{return {V.Y*.01,-V.X*.01,At.Level};};
    const auto Line=[&](FPoint A,FPoint B,double Radius)
    {
        return Nav.Visible(A,B) && !PC.Doors->PanelBetween(A,B,Radius);
    };

    // Aim down the next *visible* run of path. A tight blind bend can hide the
    // route from the shoulder even when a ray to the heel alone would be clear.
    FPoint Ahead=At;
    if(Guided)Ahead=Nav.Sight(Pose.Running?2.85:2.05);
    else if(Pose.Moving && Nav.Tracking())Ahead=PointAt(Eye+Forward*(bInside?134.:195.));
    for(int32 I=0;I<5 && !Line(At,Ahead,.035);++I)
    {
        Ahead.X=FMath::Lerp(At.X,Ahead.X,.62);
        Ahead.Z=FMath::Lerp(At.Z,Ahead.Z,.62);
    }
    const bool Sight=FMath::Square(At.X-Ahead.X)+FMath::Square(At.Z-Ahead.Z)>.075
        && Line(At,Ahead,.035);
    double Space=1.,CornerArm=Normal;
    if(Nav.Tracking())
    {
        // Predict the entrance before the back of the camera reaches the jamb.
        for(int32 I=1;I<=4;++I)
        {
            const FVector P=Eye+Forward*(I*42.);
            const FVector Out=Right*(47.+I*6.);
            if(!Line(At,PointAt(P-Out),.06) || !Line(At,PointAt(P+Out),.06))
                Space=FMath::Min(Space,(I-1)*.18);
        }
        if(Guided && Nav.Cursor()+1<Nav.Waypoints().size())
        {
            const auto& B=Nav.Waypoints()[Nav.Cursor()];
            const auto& C=Nav.Waypoints()[Nav.Cursor()+1];
            FVector D(B.Z-C.Z,C.X-B.X,0.);
            if(B.Level==At.Level && C.Level==At.Level && D.Normalize())
            {
                const double Bend=FMath::Clamp((1.-FVector::DotProduct(D,Forward))/.75,0.,1.);
                const double ToBend=FMath::Sqrt(FMath::Square(At.X-B.X)+FMath::Square(At.Z-B.Z));
                Space=FMath::Min(Space,1.-Bend*(1.-FMath::SmoothStep(.25,Pose.Running?4.4:2.9,ToBend)));
                // Give the lens room to turn inside a room, before it would
                // otherwise hit the jamb in a single frame.
                if(bInside)
                {
                    const double Tight=Bend*(1.-FMath::SmoothStep(1.05,Pose.Running?3.7:2.72,ToBend));
                    CornerArm=FMath::Lerp(Normal,36.,Tight);
                }
            }
        }
    }
    const double Pitch=FMath::Clamp(Tilt-(bInside?5.4:7.7),-60.,34.);
    const FVector Back=-FRotator(Pitch,Yaw,0.).Vector();
    const auto CameraAt=[&](double Distance)
    {
        const double Weight=FMath::SmoothStep(0.,140.,Distance);
        // Ease into eye height as the boom folds. No floor jump on steps.
        return Eye+Back*Distance-FVector(0.,0.,22.*Weight);
    };
    const auto Fits=[&](FVector V,double Radius)
    {
        const FPoint P=PointAt(V);
        if(!Line(At,P,.075))return false;
        const double Rise=V.Z-Nav.Height(P)*100.;
        if(Rise<48. || (bInside && Rise>259.))return false;
        if(Sight && !Line(P,Ahead,.035))return false;
        const FVector Rim=Right*Radius;
        for(double Sign:{-1.,1.})
        {
            const FPoint Side=PointAt(V+Sign*Rim);
            if(!Line(At,Side,.045) || !Nav.Visible(P,Side))return false;
        }
        return true;
    };
    double Safe=0.;
    for(int32 I=1;I<=24;++I)
    {
        const double D=Normal*I/24.;
        if(!Fits(CameraAt(D),FMath::Min(16.,D*.24)))
        {
            double Hit=D;
            for(int32 N=0;N<4;++N)
            {
                const double Mid=(Safe+Hit)*.5;
                if(Fits(CameraAt(Mid),FMath::Min(16.,Mid*.24)))Safe=Mid;else Hit=Mid;
            }
            Safe=FMath::Max(0.,Safe-12.);
            break;
        }
        Safe=D;
    }
    const double TargetArm=FMath::Min3(Safe,CornerArm,FMath::Lerp(bInside?113.:152.,Normal,Space));
    const bool Snap=ChaseCm<0. || Dt<=0.;
    if(Snap)ChaseCm=TargetArm;
    else
    {
        const double K=TargetArm<ChaseCm?10.2:3.75;
        ChaseCm=FMath::Min(Safe,FMath::Lerp(ChaseCm,TargetArm,1.-std::exp(-K*Dt)));
    }
    if(ChaseCm<.5 || !Fits(CameraAt(ChaseCm),FMath::Min(16.,ChaseCm*.24)))ChaseCm=0.;
    const FVector Base=CameraAt(ChaseCm);
    const double Limit=FMath::Min(bInside?29.:53.,.315*ChaseCm*RubyPlayer::Factor(Lens))
        *FMath::SmoothStep(95.,215.,ChaseCm);
    double Across=0.;
    for(int32 N=1;N<=6 && Limit>.1;++N)
    {
        const double Offset=Limit*N/6.;
        if(!Fits(Base+Right*Offset,16.) || !Line(PointAt(Base),PointAt(Base+Right*Offset),.06))break;
        Across=Offset;
    }
    const double Want=Across*Space;
    if(Snap)ShoulderCm=Want;
    else ShoulderCm=FMath::Min(Across,FMath::Lerp(ShoulderCm,Want,1.-std::exp(-(Want<ShoulderCm?11.:4.2)*Dt)));
    if(ShoulderCm<.1 || !Fits(Base+Right*ShoulderCm,16.))ShoulderCm=0.;
    const FVector Camera=Base+Right*ShoulderCm;
    const FRotator Facing(FMath::Lerp(Tilt,Pitch,FMath::SmoothStep(0.,152.,ChaseCm)),Yaw,0.);
    PC.Eye->SetActorLocationAndRotation(Camera,Facing);
    PC.Air->SetView(Camera,bInside,false);
}
