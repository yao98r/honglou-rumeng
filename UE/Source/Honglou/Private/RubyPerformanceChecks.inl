// Non-shipping checks run with -RubyQA. All dispatch and persistence use the real game objects.
// The game routes QA writes to Saved/RubyTests/Isolated before setup.
using StoryOp=FRubyTale::ECmd;
using StorySheet=FRubyTale::ESheet;
using JourneyMode=FRubyJourney::EMode;
struct FRehearsal { int32 Beat=0,Actor=0; };
TArray<FRehearsal> Takes;
int32 Good=0,Bad=0,Notes=0,Wait=0;
double TimeGate=0.;
bool StoryCheck() const
{
    return Set==TEXT("language") || Set==TEXT("screening") || Set==TEXT("story") || Set==TEXT("saves") || Set==TEXT("chapters") ||
           Set==TEXT("trails") || Set==TEXT("prologue") || Set==TEXT("reels");
}
bool SetupStory(FRubyJourney& J)
{
    const auto& T=J.Tale;
    if(T.Chapters.Num()!=120 || T.Tracks.Num()!=18 || T.Beats.Num()!=1215 || !J.Company)return false;
    if(Set==TEXT("reels") || Set==TEXT("trails"))
    {
        if(Set==TEXT("reels"))
        {
            for(int32 I=0;I<T.Beats.Num();++I)
            {
                Takes.Add(FRehearsal{I,0});
                for(const auto& V:T.Beats[I].Roles)Takes.Add(FRehearsal{I,V.Id});
            }
            FString Data;
            if(!FFileHelper::LoadFileToString(Data,*(J.DataDir/TEXT("Reels.json"))) ||
                !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),J.Reels) || !J.Reels)return false;
        }
        else
        {
            for(int32 R=0;R<T.Tracks.Num();++R)
                for(int32 I=0;I<T.Tracks[R].Num();++I)Takes.Add(FRehearsal{I,R});
        }
        End=FMath::Min(End,Takes.Num());
    }
    else if(Set==TEXT("saves"))End=FMath::Min(End,19);
    else if(Set==TEXT("chapters"))End=FMath::Min(End,120);
    else if(Set==TEXT("prologue"))End=FMath::Min(End,T.Chapters[0].Count);
    else End=FMath::Min(End,17);
    Index=Set==TEXT("story")?0:First;
    Log(FString::Printf(TEXT("STORYTEST\t%s\tfrom=%d\tuntil=%d\ttracks=%d\tbeats=%d"),*Set,Index,End,T.Tracks.Num(),T.Beats.Num()));
    return Index<End;
}
void CheckRoads(FRubyJourney& J)
{
    auto& T=J.Tale;
    const double Start=FPlatformTime::Seconds();
    while(Index<End)
    {
        const auto V=Takes[Index];
        if(!T.Start(V.Actor,V.Beat)){Finish(J,false,TEXT("route start"));return;}
        const auto Target=J.Goal(T.Beat().Site);
        const int32 From=V.Beat?T.Beats[T.Tracks[V.Actor][V.Beat-1]].Site:T.Beat().Site;
        const auto Source=J.Goal(From);
        const auto Path=J.Nav.Route(Source.At,Target.At);
        const int32 Error=J.Nav.Audit(Path);
        const auto Same=[](const auto& A,const auto& B)
        {
            return A.Level==B.Level && std::hypot(A.X-B.X,A.Z-B.Z)<.03;
        };
        const bool Local=Same(Source.At,Target.At);
        const bool Ok=J.Nav.Walkable(Target.At) && (Local ||
            (!Path.empty() && Error<0 && Same(Source.At,Path.front()) && Same(Target.At,Path.back())));
        if(Ok)++Good;else ++Bad;
        FRubyEntry E;
        for(int32 P=0;P<=(T.Last()?2:1);++P)
        {
            T.Phase=P;T.Record(E);
            if(!T.Restore(E,true) || T.Route!=V.Actor || T.Step!=V.Beat || T.Phase!=P)
            {Finish(J,false,TEXT("beat snapshot restore"));return;}
            ++Notes;
        }
        Log(FString::Printf(TEXT("PATH\t%d\t%d\t%d\t%s\t%s\t%d\t%.3f\t%d\t%d"),
            Index,V.Actor,V.Beat,*J.Key(From),*J.Key(T.Beat().Site),int32(Path.size()),
            J.Nav.Length(Path),Error,int32(Ok)));
        ++Index;
        if(FPlatformTime::Seconds()-Start>.075)break;
    }
    if(Index==End)Finish(J,!Bad,FString::Printf(TEXT("roads=%d broken=%d restored=%d"),Good,Bad,Notes));
}
void CheckSave(FRubyJourney& J)
{
    auto& T=J.Tale;
    const int32 Route=Index-1;
    if(!J.bTesting || !J.Cabinet.Folder.Contains(TEXT("RubyTests")))
    {Finish(J,false,TEXT("isolated save root required"));return;}
    J.bStarted=true;J.bNoAuto=false;
    T.Close();
    if(!J.Cabinet.UseBook(Route)){Finish(J,false,TEXT("archive open"));return;}
    for(int32 Slot=0;Slot<4;++Slot)
    {
        const int32 Step=Route<0?0:(T.Tracks[Route].Num()-1)*Slot/3;
        if(Route>=0 && !T.Start(Route,Step)){Finish(J,false,TEXT("track selection"));return;}
        const int32 Id=Route>=0?T.Beat().Site:0;
        const auto Site=J.Goal(Id);
        T.Phase=Route<0?0:(Slot==3?2:Slot%2);
        const int32 Phase=T.Phase,Actor=T.Actor;
        J.Pin=Id;
        if(!J.Nav.Reset(Site.At,Site.Yaw,.025)){Finish(J,false,TEXT("save pose"));return;}
        J.Visit(Id);J.Scan(true);
        const double Km=2.717+Index*.02+Slot*.0001;
        J.Nav.SetDistanceKm(Km);
        if(!J.Save(Slot)){Finish(J,false,TEXT("write ")+J.Cabinet.Issue);return;}
        if(Route>=0)T.Start(Route,0);
        J.Nav.SetDistanceKm(0.);
        if(!J.Load(Slot) || T.Route!=Route || J.Pin!=Id || FMath::Abs(J.Nav.State().DistanceKm-Km)>.00005 ||
            (Route>=0 && (T.Step!=Step || T.Phase!=Phase || T.Actor!=Actor)))
        {Finish(J,false,FString::Printf(TEXT("reload %d/%d got %d step %d phase %d marker %d expected %d %s"),Route,Slot,T.Route,T.Step,T.Phase,J.Pin,Id,*J.Cabinet.Issue));return;}
        FRubyEntry File;
        if(!J.Cabinet.Read(Slot,File) || File.Route!=Route){Finish(J,false,TEXT("direct archive read"));return;}
        if(Route>=0)
        {
            File.Beat=TEXT("unknown-removed-beat");
            if(T.Restore(File,false)){Finish(J,false,TEXT("missing scene accepted"));return;}
        }
        Log(FString::Printf(TEXT("STORED\t%d\t%d\t%d\t%d\t%d\t%d"),Route,Slot,Step,Phase,Actor,Id));++Good;
    }
    ++Index;
    if(Index<End)return;
    for(int32 R=First-1;R<End-1;++R)
    {
        if(!J.Cabinet.UseBook(R)){Finish(J,false,TEXT("reopen"));return;}
        for(int32 Slot=0;Slot<4;++Slot)
        {
            FRubyEntry File;
            if(!J.Cabinet.Read(Slot,File) || File.Route!=R)
            {Finish(J,false,TEXT("crossed save namespaces"));return;}
            ++Notes;
        }
    }
    Finish(J,true,FString::Printf(TEXT("written-and-loaded=%d separately-reopened=%d"),Good,Notes));
}
void CheckClips(FRubyJourney& J,float Dt)
{
    const auto V=Takes[Index];
    if(State==0)
    {
        if(!J.Tale.Start(0,V.Beat)){Finish(J,false,TEXT("no scene"));return;}
        if(V.Actor)J.Tale.Actor=V.Actor;
        J.bBranch=V.Actor!=0;
        Active=J.RollName(J.bBranch);
        if(!J.Reels->HasField(Active) || !J.PlayRoll(J.bBranch))
        {Finish(J,false,TEXT("missing movie or captions ")+Active);return;}
        J.Mode=JourneyMode::Film;J.bFilmReturn=false;J.Cursor(false);Timer=0.;State=1;
        return;
    }
    Timer+=Dt;
    if(J.Mode!=JourneyMode::Film || J.Company->bError || Timer>20.)
    {Finish(J,false,TEXT("failed to play ")+Active);return;}
    if(!J.Company->bReady || !J.Company->Screen() || J.FilmClock<Settle)return;
    if(J.FilmLength<.26 || J.FilmLength>200.){Finish(J,false,TEXT("invalid duration ")+Active);return;}
    Log(FString::Printf(TEXT("DECODED\t%d\t%s\t%.3f\t%.3f"),Index,*Active,J.FilmLength,J.FilmClock));
    J.StopPose();J.Mode=JourneyMode::Front;State=0;
    ++Good;++Index;
    if(Index>=End)Finish(J,true,FString::Printf(TEXT("decoding=%d"),Good));
}

#include "RubyScreening.inl"
#include "RubyBilingualTests.inl"
bool SceneAction(FRubyJourney& J)
{
    auto& T=J.Tale;
    if(Set==TEXT("chapters") || Set==TEXT("prologue"))
    {
        Active=FString::Printf(TEXT("scene-%03d"),Index+1);
        const int32 Scene=Set==TEXT("prologue")?Index:T.Chapters[Index].First;
        J.StartDrama(0,Scene);
        return T.Active() && T.Step==Scene;
    }
    Active=FString::Printf(TEXT("reading-%02d"),Index+1);
    J.BlockInput=0.;
    switch(Index)
    {
    case 0:J.Drama(StoryOp::Index);return J.DramaUI()&&T.Sheet==StorySheet::Index;
    case 1:J.Drama(StoryOp::Chapters);J.Drama(StoryOp::Preview,120);return T.Pick==120;
    case 2:J.Drama(StoryOp::Preview,1);return T.Pick==1;
    case 3:J.StartDrama(0,5);return T.Active() && T.HasPrelude();
    case 4:J.Drama(StoryOp::Original);return J.Reader.IsOpen();
    case 5:J.HidePanels();J.DrawTale(StorySheet::Scene);J.ScriptKey(EKeys::K);return J.bPlaying();
    case 6:J.Approach();return BoundFilmKey(J,EKeys::E) && J.Mode==JourneyMode::Film;
    case 7:
        TimeGate=J.FilmClock;
        return BoundFilmKey(J,EKeys::SpaceBar) && J.Company->bPaused && BoundFilmKey(J,EKeys::C) && J.bChapterPlay;
    case 8:
        if(FMath::Abs(TimeGate-J.FilmClock)>.4)return false;
        if(!BoundFilmKey(J,EKeys::C) || J.bChapterPlay || !BoundFilmKey(J,EKeys::SpaceBar))return false;
        return BoundFilmKey(J,EKeys::R) && !J.Company->bPaused && !J.Company->bReady && J.FilmClock<.01;
    case 9:return BoundFilmKey(J,EKeys::Enter) && T.Phase==1 && J.DramaUI() && T.Step==5;
    case 10:J.ScriptKey(EKeys::R);return J.Mode==JourneyMode::Film && J.bReprise;
    case 11:J.Press(EKeys::Enter);J.ScriptKey(EKeys::Enter);return T.Phase==0 && T.Step==6 && (T.bNear || J.Nav.HasRoute());
    case 12:J.ScriptKey(EKeys::K);return J.bPlaying();
    case 13:J.Press(EKeys::M);return J.Atlas.IsOpen();
    case 14:
        J.HidePanels();J.DrawTale(StorySheet::Scene);
        if(!T.bNear)J.ScriptKey(EKeys::F);else J.ScriptKey(EKeys::K);
        return J.bPlaying() && (J.Nav.Following()||T.bNear);
    case 15:
        if(!J.Save(1) || !J.Load(1) || T.Step!=6 || T.Route!=0)return false;
        J.JumpToScene();return J.Mode==JourneyMode::Loading;
    case 16:J.ScriptKey(EKeys::E);return J.Mode==JourneyMode::Film;
    default:return false;
    }
}
void StoryTick(FRubyJourney& J,float Dt)
{
    if(Set==TEXT("language")){LanguageCheck(J,Dt);return;}
    if(Set==TEXT("screening")){Screening(J,Dt);return;}
    if(Set==TEXT("trails")){CheckRoads(J);return;}
    if(Set==TEXT("saves")){CheckSave(J);return;}
    if(Set==TEXT("reels")){CheckClips(J,Dt);return;}
    if(!J.PhotoFile.IsEmpty())return;
    if(State==2)
    {
        if(Images.IsEmpty() || IFileManager::Get().FileSize(*Images.Last())<2048)
        {Finish(J,false,TEXT("screenshot write"));return;}
        Log(FString::Printf(TEXT("VIEW\t%s\tbeat=%d\tphase=%d\tposition=%.2f\troute=%d\tsilhouette=%d"),*Active,J.Tale.Step,J.Tale.Phase,J.FilmClock,int(J.Nav.HasRoute()),int(J.Company->bVisible)));
        ++Index;State=0;
        if(Index>=End){Finish(J,true,TEXT("story and guidance"));return;}
        if(Set==TEXT("prologue"))J.EndFilm();
    }
    if(State==0)
    {
        if(!SceneAction(J)){Finish(J,false,TEXT("operation ")+Active);return;}
        Frame.Reset();Timer=0.;Wait=0;State=1;return;
    }
    Timer+=Dt;
    if(Timer>45.){Finish(J,false,TEXT("timeout ")+Active);return;}
    if(!J.PC.Land->IsReady()){Frame.Reset();return;}
    if(Set==TEXT("chapters") && (!J.DramaUI()||!J.Tale.bNear||J.Tale.Beat().Ch!=Index+1))
    {Finish(J,false,TEXT("chapter mismatch ")+Active);return;}
    if(Set==TEXT("prologue") && !Wait)
    {
        if(!J.DramaUI()|| !J.Tale.bNear || J.Tale.Step!=Index)
        {Finish(J,false,TEXT("prologue site ")+Active);return;}
        J.Drama(StoryOp::Act);
        ++Wait;Frame.Reset();return;
    }
    const bool Screening=Set==TEXT("prologue") || (Set==TEXT("story") && (Index==6||Index==7||Index==8||Index==10||Index==16));
    if(Screening)
    {
        if(J.Mode!=JourneyMode::Film || J.Company->bError || J.Company->bVisible)
        {Finish(J,false,TEXT("projection failed ")+Active);return;}
        const double Mark=(Index==7 && Set==TEXT("story"))?.22:FMath::Min(1.6,J.FilmLength*.38);
        if(!J.Company->bReady || J.FilmClock<Mark || !J.Company->Screen())return;
        if(J.Lyric().IsEmpty() && !J.Company->bPaused && J.FilmClock<2.7)return;
        if(J.Lyric().IsEmpty()){Finish(J,false,TEXT("missing caption ")+Active);return;}
        if((Set==TEXT("prologue") && Wait==1) || (Set==TEXT("story") && !Wait))
        {Log(FString::Printf(TEXT("CUE\t%s\t%s\t%s"),*Active,*J.FilmWho(),*J.Lyric()));++Wait;}
    }
    if(Set==TEXT("story") && (Index==5 || Index==12 || Index==14) && !J.Company->bVisible)
    {Finish(J,false,TEXT("missing silhouette during story walk"));return;}
    Frame.Add(Dt);
    if(Frame.Count<MinFrames || Frame.Seconds()<Settle)return;
    if(!Capture(J,Active,true))Finish(J,false,TEXT("capture ")+Active);
}
