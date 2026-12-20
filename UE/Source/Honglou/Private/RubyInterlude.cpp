#include "RubyCompany.h"
#include "RubyJourney.h"
#include "HonglouGameMode.h"
#include "RubySeason.h"
#include "Camera/CameraActor.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

FString FRubyJourney::RollName(bool Reply) const
{
    if(!Tale.Active())return FString();
    const auto& B=Tale.Beat();
    return Reply?FString::Printf(TEXT("C%03d/%02d-P%02d.mp4"),B.Ch,B.Ordinal,Tale.Actor):
        FString::Printf(TEXT("C%03d/%02d.mp4"),B.Ch,B.Ordinal);
}
bool FRubyJourney::PlayRoll(bool Reply)
{
    FilmClock=0.;FilmLength=1.;bBranch=Reply;
    if(!Company || (Reply && !Tale.Voice()))return false;
    const FString Key=RollName(Reply);
    return Company->Open(Key,false);
}
void FRubyJourney::StartFilm(bool Reprise)
{
    if(!Tale.Active() || !Company)return;
    if(!Reels)
    {
        FString Content;
        if(FFileHelper::LoadFileToString(Content,*(DataDir/TEXT("Reels.json"))))
            FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Content),Reels);
    }
    StopPose();HidePanels();
    Mode=EMode::Film;Cursor(false);
    bReprise=Reprise;bFilmReturn=!Reprise;
    ++FilmTicket;
    if(Nav.Following())Nav.Follow(false);
    if(!PlayRoll(false))EndFilm();
}
namespace RubySubtitles
{
static const TArray<TSharedPtr<FJsonValue>>* Line(const FRubyJourney& J)
{
    const TArray<TSharedPtr<FJsonValue>>* Found=nullptr;
    const auto& Active=(J.Pref.bEnglishSubs && J.ReelsEN)?J.ReelsEN:J.Reels;
    if(!Active || !Active->TryGetArrayField(J.RollName(J.bBranch),Found) || !Found)return nullptr;
    for(const auto& V:*Found)
    {
        const auto& Seq=V->AsArray();
        if(Seq.Num()>=4 && J.FilmClock>=Seq[0]->AsNumber() && J.FilmClock<Seq[1]->AsNumber())return &Seq;
    }
    return nullptr;
}
}
FString FRubyJourney::Lyric() const
{
    if(const auto* Slice=RubySubtitles::Line(*this))return (*Slice)[3]->AsString();
    return FString();
}
FString FRubyJourney::FilmWho() const
{
    if(const auto* Slice=RubySubtitles::Line(*this))return (*Slice)[2]->AsString();
    return FString();
}
void FRubyJourney::Shoot(float Dt)
{
    PC.Air->SetView(PC.Eye->GetActorLocation(),bInside,true);
    if(!Company || !Tale.Active()){EndFilm();return;}
    if(Company->Project(Dt))return;
    UE_LOG(LogTemp,Display,TEXT("HL_REEL_DONE %s at=%.3f len=%.3f error=%d"),*Company->Current,FilmClock,FilmLength,int(Company->bError));
    if(!Company->bError && !bBranch && Tale.Voice() && PlayRoll(true))return;
    if(!Company->bError && ContinueFilm())return;
    EndFilm();
}
void FRubyJourney::EndFilm()
{
    if(Mode!=EMode::Film || !Tale.Active())return;
    bChapterPlay=false;
    const bool Answer=bFilmReturn;
    const bool Broken=!Company || Company->bError;
    bFilmReturn=false;
    UE_LOG(LogTemp,Display,TEXT("HL_PROJECTION_END %d %d answer=%d error=%d"),Tale.Beat().Ch,Tale.Beat().Ordinal,int(Answer),int(Broken));
    StopPose();
    if(Answer)
    {
        Tale.Phase=1;Tale.RestoreShot();bDirty=true;
        if(!bNoAuto)Save(0);
    }
    if(Broken)Tale.Notice=TEXT("此段影片暫未能播放。可讀原文，或按 R 重試。");
    DrawTale(ESheet::Scene);
}

bool FRubyJourney::HasNextFilm() const
{
    if (Mode!=EMode::Film || !Tale.Active() || bReprise || !bFilmReturn || Tale.Last())return false;
    if (!Tale.Valid(Tale.Route,Tale.Step+1))return false;
    const int32 Next=Tale.Tracks[Tale.Route][Tale.Step+1];
    return Tale.Beats.IsValidIndex(Next) && Tale.Beats[Next].Ch==Tale.Beat().Ch;
}
bool FRubyJourney::ContinueFilm()
{
    if(!bChapterPlay || !HasNextFilm())return false;
    // Deliberate opt-in only. The normal interaction still advances by foot, map or manual arrival.
    const int32 Next=Tale.Step+1;
    UE_LOG(LogTemp,Display,TEXT("HL_CHAPTER advance mark=%d route=%d"),Next,Tale.Route);
    if(!Tale.Start(Tale.Route,Next))return false;
    bFilmReturn=false;bBranch=false;
    ChangeScene(true);
    if(Mode!=EMode::Loading)bChapterPlay=false;
    return true;
}
