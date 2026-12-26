#include "RubyJourney.h"
#include "HonglouGameMode.h"
#include "RubyDoors.h"
#include "RubySeason.h"
#include "RubyWorld.h"
#include "RubyCompany.h"

void FRubyJourney::Approach()
{
    if(!Tale.Active())return;
    const int32 I=Tale.Beat().Site;
    const auto& Site=Sites[I];
    const FPoint P=Nav.State().At;
    const FPoint Location=Site.Point;
    const double D=std::hypot(P.X-Location.X,P.Z-Location.Z);
    const bool Local=Location.Level==P.Level &&
        (D<.91 || (D<=(Site.bIndoor?2.85:3.6) && Nav.Visible(P,Location) && PC.Doors->Occluder(P,Location)<0));
    if(Local && !Tale.bNear && Mode==EMode::Walk && Tale.Phase==0)
    {
        Cue(TEXT("bell"));
        Message(TEXT("到了　")+Label(I)+TEXT("　 按 E 入戲"),3.8);
    }
    Tale.bNear=Local;
    Tale.Away=D;
}

void FRubyJourney::DrawTale(ESheet Next)
{
    if ((Next==ESheet::Scene || Next==ESheet::End) && !Tale.Active())return;
    if(Nav.Following())Nav.Follow(false);
    if (Tale.Active())Approach();
    Tale.Sheet=Next;
    Shell(EPage::Drama);
    CastTick(0.f);
}
void FRubyJourney::LeaveStory()
{
    StopPose();
    Tale.Close();
    if(Cabinet.Route!=INDEX_NONE)Cabinet.UseBook(INDEX_NONE);
}

bool FRubyJourney::ShowSource()
{
    if(!Tale.Active())return false;
    const auto& B=Tale.Beat();
    StopPose();HidePanels();
    ReturnMode=EMode::Script;Mode=EMode::Reader;
    Cursor(true);Cue(TEXT("page"));
    Reader.Open(B.Ch,INDEX_NONE,INDEX_NONE,B.Offset,B.Units);
    if(!Reader.IsOpen()){DrawTale(ESheet::Scene);return false;}
    return true;
}
void FRubyJourney::StartDrama(int32 Route,int32 Step)
{
    if(!Tale.Valid(Route,Step))return;
    HidePanels();StopPose();
    PC.Doors->Stand(Nav);
    if(!Nav.Reset() || !Tale.Start(Route,Step))
    {Fail(TEXT("第一處場景無法定位。"));return;}
    Cabinet.UseBook(Route);
    Nav.SetDistanceKm(0.);
    Seen.Reset();Unlocks=0;Pin=INDEX_NONE;TourName.Reset();
    PC.Doors->Restore({},Nav);
    bNoAuto=false;bStarted=true;bDirty=true;
    Tale.Notice.Reset();
    BannerTime=ToastTime=Clock=IdleSave=0.;
    ChangeScene(true);
}
void FRubyJourney::JumpToScene()
{
    if(!Tale.Active())return;
    StopPose();
    const int32 I=Tale.Beat().Site;
    const auto G=Goal(I);
    PC.Doors->Stand(Nav);
    if(!Nav.Reset(G.At,G.Yaw,-.036))
    {
        Tale.Notice=TEXT("此處暫時無法落腳，請試著循路步行。");
        DrawTale(ESheet::Scene);return;
    }
    PC.Doors->Refresh(Nav);
    Visit(I);Scan(true);Approach();
    TourName.Reset();ToastTime=0.;
    View(0.f);
    Gate(EMode::Script,true);
    if(!bChapterPlay)Cue(TEXT("bell"));
}

void FRubyJourney::ChangeScene(bool bJump)
{
    const auto& B=Tale.Beat();
    StopPose();
    // Preserve a visitor's forecast while the new scene supplies the season and hour.
    Pref.bAmbientClock=false;
    Pref.Hour=B.Hour;Pref.Climate=B.Weather;
    PC.Air->SetTime(Pref.Hour,Pref.Climate,Pref.WeatherMode,Pref.WeatherTime);
    Clock=0.;
    Pin=B.Site;
    bDirty=true;
    TourName.Reset();
    Nav.Clear();
    Tale.Notice.Reset();
    Approach();
    if(bJump){JumpToScene();return;}
    // Always offer a walking path when the next setting changes. It never moves the
    // visitor until they choose F and can be replaced by any other destination.
    if (!Tale.bNear && !Nav.SetGoal(Goal(B.Site),false))
        Tale.Notice=TEXT("此處隔著一段路，按 M 察看輿圖，或按 E 直接到場。");
    if(!bNoAuto)Save(0);
    DrawTale(ESheet::Scene);
    Cue(TEXT("page"));
}

void FRubyJourney::Drama(ECmd Op,int32 Arg)
{
    if(bShutdown || Mode==EMode::Failure || Mode==EMode::Loading)return;
    auto& D=Tale;
    const auto RefreshSheet=[this](){Folio.Refresh();CastTick(0.f);};
    D.Notice.Reset();
    const auto ToFront=[this](){
        if(bStarted && !bNoAuto)Save(0);
        Title();
    };
    switch(Op)
    {
    case ECmd::Index:
        if(bStarted)return;
        StopPose();D.RestoreShot();D.Scan(Cabinet);DrawTale(ESheet::Index);return;
    case ECmd::Cast:
        if(bStarted)return;
        D.RestoreShot();DrawTale(ESheet::Cast);return;
    case ECmd::Chapters:
        if(bStarted)return;
        StopPose();DrawTale(ESheet::Chapters);return;
    case ECmd::Select:
    case ECmd::Turn:
        if(bStarted)return;
        if(Op==ECmd::Turn)Arg=(D.Select-1+Arg+17)%17+1;
        if(Arg>=1 && Arg<=17){D.Select=Arg;D.RestoreShot();RefreshSheet();}
        return;
    case ECmd::Rotate:
        if(Company && D.Sheet==ESheet::Cast) Company->Restart();
        return;
    case ECmd::Zoom:
        if(Company && D.Sheet==ESheet::Cast) Company->Pause();
        return;
    case ECmd::Page:
    case ECmd::Preview:
        D.Pick=FMath::Clamp(Op==ECmd::Preview?Arg:D.Pick+10*Arg,1,120);
        RefreshSheet();return;
    case ECmd::Home:
        ToFront();return;
    case ECmd::New:
        if(bStarted || !D.Tracks.IsValidIndex(Arg))return;
        D.PendingRoute=Arg;
        D.PendingStep=Arg==0 && D.Sheet==ESheet::Chapters?D.Selected().First:0;
        if(D.Recent[Arg].Slot>=0)
        {
            D.Previous=D.Sheet;StopPose();DrawTale(ESheet::Confirm);return;
        }
        StartDrama(D.PendingRoute,D.PendingStep);return;
    case ECmd::Confirm:
        if(!bStarted && D.Sheet==ESheet::Confirm)StartDrama(D.PendingRoute,D.PendingStep);
        return;
    case ECmd::Cancel:
        if(!bStarted && D.Sheet==ESheet::Confirm)DrawTale(D.Previous);
        return;
    case ECmd::Continue:
        if(bStarted || !D.Recent.IsValidIndex(Arg) || D.Recent[Arg].Slot<0)return;
        {
            const int32 Slot=D.Recent[Arg].Slot;
            StopPose();
            Cabinet.UseBook(Arg);
            Enter(Slot);
            if(!bStarted)
            {
                const FString Note=Cabinet.Issue;
                LeaveStory();
                D.Notice=Note;DrawTale(ESheet::Index);
            }
        }
        return;
    case ECmd::Back:
        if(!bStarted)
        {
            if(D.Sheet==ESheet::Confirm){DrawTale(D.Previous);return;}
            if(D.Sheet==ESheet::Index){ToFront();return;}
            StopPose();DrawTale(ESheet::Index);
        }
        else {StopPose();Shell(EPage::Pause);}
        return;
    default:break;
    }
    if(!bStarted || !D.Active())return;
    const auto& B=D.Beat();
    switch(Op)
    {
    case ECmd::Read:
        DrawTale(D.Phase==2?ESheet::End:ESheet::Scene);return;
    case ECmd::Route:
        StopPose();Map(B.Site);return;
    case ECmd::Original:
        ShowSource();return;
    case ECmd::Walk:
    case ECmd::Guide:
        StopPose();
        if (!D.Phase && !D.bNear && (Arg==1 || Op==ECmd::Guide || !Nav.HasRoute()))
        {
            if(!Target(B.Site,Sites[B.Site].Point,Op==ECmd::Guide))
            {
                D.Notice=TEXT("步道未接通，可從輿圖找路或直接到場。");
                DrawTale(ESheet::Scene);return;
            }
        }
        Resume();return;
    case ECmd::Jump:
        JumpToScene();return;
    case ECmd::Viewpoint:
        if(!D.Route && !D.Phase && B.Role(Arg))
        {D.Actor=Arg;D.RestoreShot();bDirty=true;RefreshSheet();}
        return;
    case ECmd::Act:
        Approach();
        if(!D.bNear || D.Phase!=0){RefreshSheet();return;}
        if(Nav.HasRoute() && Nav.Target().Id==B.Site)Nav.Clear();
        StartFilm(false);return;
    case ECmd::PlayFilm:
        if(D.bNear || D.Phase)StartFilm(D.Phase!=0);
        return;
    case ECmd::Next:
        if(D.Phase!=1)return;
        if(D.Last())
        {
            D.Phase=2;D.RestoreShot();DrawTale(ESheet::End);Cue(TEXT("bell"));
            if(!bNoAuto)Save(0);
            return;
        }
        if(D.Start(D.Route,D.Step+1))ChangeScene(false);
        return;
    case ECmd::Pause:
        StopPose();Shell(EPage::Pause);return;
    case ECmd::Repeat:
        if(D.Phase>0){D.Phase=1;StartFilm(true);}
        return;
    default:return;
    }
}

bool FRubyJourney::ScriptKey(FKey Key)
{
    const bool Ok=Key==EKeys::Enter || Key==EKeys::SpaceBar || Key==EKeys::E;
    const bool Prev=Key==EKeys::Left || Key==EKeys::PageUp;
    const bool Next=Key==EKeys::Right || Key==EKeys::PageDown;
    const int32 Shift=Prev?-1:1;
    switch(Tale.Sheet)
    {
    case ESheet::Index:
        if(Ok && Tale.Latest>=0)Drama(ECmd::Continue,Tale.Latest);
        else if(Ok || Key==EKeys::One)Drama(ECmd::New);
        else if(Key==EKeys::Two)Drama(ECmd::Cast);
        else if(Key==EKeys::Three)Drama(ECmd::Chapters);
        else return false;
        return true;
    case ESheet::Cast:
        if(Prev || Next)Drama(ECmd::Turn,Shift);
        else if(Key==EKeys::V)Drama(ECmd::Zoom);
        else if(Key==EKeys::R)Drama(ECmd::Rotate);
        else if(Ok)Drama(Tale.Recent[Tale.Select].Slot<0?ECmd::New:ECmd::Continue,Tale.Select);
        else return false;
        return true;
    case ESheet::Chapters:
        if(Prev || Next)Drama(ECmd::Page,Shift);
        else if(Key==EKeys::Up || Key==EKeys::Down)Drama(ECmd::Preview,Tale.Pick+(Key==EKeys::Up?-1:1));
        else if(Ok)Drama(ECmd::New);
        else return false;
        return true;
    case ESheet::Confirm:
        if(Ok){Drama(ECmd::Cancel);return true;}
        return false;
    case ESheet::Scene:
    case ESheet::End:
        if(Ok)Drama(Tale.Phase==2?ECmd::Walk:Tale.Phase==1?ECmd::Next:Tale.bNear?ECmd::Act:ECmd::Jump);
        else if(Key==EKeys::K)Drama(ECmd::Walk);
        else if(Key==EKeys::M)Drama(ECmd::Route);
        else if(Key==EKeys::J)Drama(ECmd::Original);
        else if(Key==EKeys::R && Tale.Phase==1)Drama(ECmd::Repeat);
        else if(Key==EKeys::F && !Tale.bNear)Drama(ECmd::Guide);
        else return false;
        return true;
    }
    return false;
}
