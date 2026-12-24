#include "RubyJourney.h"
#include "HonglouGameMode.h"
#include "RubyDoors.h"
#include "RubyCompany.h"
#include "RubySeason.h"
#include "RubyWorld.h"
#include "Camera/CameraActor.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#if !UE_BUILD_SHIPPING
#include "Components/InputComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "RubyLanguage.h"
#include "RubyCameraDolly.inl"
#include "Misc/App.h"
namespace RubyProof
{
struct FView
{
    FString Stem;
    FVector Camera;
    FVector Aim;
    int32 Hour=1;
    int32 Season=0;
    double Fov=61.;
    int32 Site=-1;
};
struct FSample
{
    double Sum=0.,Slow=0.,Begin=0.;
    int32 Count=0;
    TArray<float> WallMS;
    double Last=0.;
    void Reset()
    {
        Sum=Slow=0.;Count=0;WallMS.Reset();Begin=Last=FPlatformTime::Seconds();
    }
    void Add(double Dt)
    {
        ++Count;Sum+=Dt;Slow=FMath::Max(Slow,Dt);
        const double Now=FPlatformTime::Seconds();
        WallMS.Add(float((Now-Last)*1000.));
        Last=Now;
    }
    FString WallStats() const
    {
        if (Count<2) return TEXT("no_sample");
        TArray<float> Times=WallMS;
        Times.Sort();
        auto Q=[&Times](double Frac){return double(Times[FMath::Clamp(FMath::CeilToInt(Frac*Times.Num())-1,0,Times.Num()-1)]);};
        int32 Long=0,VeryLong=0;
        for (float Ms:WallMS)
        {
            Long+=(Ms>33.33334f)?1:0;VeryLong+=(Ms>100.f)?1:0;
        }
        return FString::Printf(TEXT("wall_fps=%.2f\tp50_ms=%.2f\tp95_ms=%.2f\tp99_ms=%.2f\tpeak_ms=%.2f\tgt_33ms=%d\tgt_100ms=%d"),
            Count/FMath::Max(.000001,Last-Begin),Q(.50),Q(.95),Q(.99),Q(1.),Long,VeryLong);
    }
    double Seconds() const {return FPlatformTime::Seconds()-Begin;}
};
}

struct FRubyPhotoTest
{
    FString Dir,Set=TEXT("core");
    TArray<RubyProof::FView> Views;
    TArray<FString> Images;
    TArray<int32> Expect,Reached;
    int32 Index=0,State=0,First=0,End=MAX_int32,MinFrames=25,Segment=0;
    bool bResume=false;
    FRubyDolly Reel;
    int32 PlateAttempts=0;
    void RestartPlate(FRubyJourney& J,const TCHAR* Why)
    {
        // A broken pipe may leave a playable but truncated temporary MP4.
        // Only Stop() may publish, after accounting for every requested frame.
        if(Reel.Screen || Reel.Child.IsValid() || Reel.Sender || Reel.Reader)Reel.Stop();
        if(++PlateAttempts>2){Finish(J,false,FString(Why)+TEXT(" ")+Active);return;}
        Log(FString::Printf(TEXT("RETRY\t%s\tattempt=%d\tframes=%d\t%s"),*Active,PlateAttempts,Reel.Written,Why));
        if(GEngine)GEngine->ForceGarbageCollection(true);
        State=0;Timer=0.;Frame.Reset();
    }
    double Settle=1.5;
    RubyProof::FSample Frame;
    double Started=FPlatformTime::Seconds(),Timer=0.;
    void Log(const FString& Note) const
    {
        UE_LOG(LogTemp,Display,TEXT("HL_PROOF %s"),*Note);
        FFileHelper::SaveStringToFile(Note+TEXT("\n"),*(Dir/TEXT("run.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(),FILEWRITE_Append);
    }
    void Finish(FRubyJourney& J,bool bOk,const FString& Detail) const
    {
        const FString Line=FString::Printf(TEXT("%s\t%s\t%s\tframes=%d\tseconds=%.2f"),
            bOk?TEXT("PASS"):TEXT("FAIL"),*Set,*Detail,Images.Num(),FPlatformTime::Seconds()-Started);
        Log(Line);
        FFileHelper::SaveStringToFile(Line,*(Dir/TEXT("result.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        J.bShutdown=true;
        FPlatformMisc::RequestExitWithStatus(false,bOk?0:8);
    }
    bool Capture(FRubyJourney& J,const FString& Label,bool bInterface)
    {
        const FString Path=Dir/(Label+TEXT(".png"));
        J.RequestPhoto(Path,bInterface);
        if (J.PhotoFile!=Path) return false;
        Images.Add(Path);
        State=2;
        Log(FString::Printf(TEXT("SHOT\t%s\tframe_count=%d\tfps=%.2f\tmax_ms=%.1f\tsectors=%d\tseconds=%.2f\t%s"),
            *Label,Frame.Count,Frame.Count/FMath::Max(.001,Frame.Sum),1000.*Frame.Slow,J.PC.Land->LoadedSectors(),Frame.Seconds(),*Frame.WallStats()));
        return true;
    }
    bool VerifySources(FRubyJourney& J) const
    {
        const auto Roster=J.PC.IndexedCharacterIds();
        const int32 Count=J.Literature->GetArrayField(TEXT("notes")).Num();
        TSet<FString> Witness;
        int32 Rooms=0;
        if (Roster.Num()!=32 || !Roster.Contains(TEXT("人物/林黛玉")) ||
            !J.PC.SourcePassageIds(TEXT("地/不存在")).IsEmpty()) return false;
        for (int32 Id=0;Id<J.Sites.Num();++Id)
        {
            const auto& S=J.Sites[Id];
            const auto Direct=J.PC.SourcePassageIds(S.Key);
            const auto Related=J.PC.SourcePassageIds(S.Key,true);
            if (Direct.Num()>Related.Num() || (S.Chapter==0)!=Direct.IsEmpty()) return false;
            if (Id>=J.PlaceCount && !Direct.IsEmpty()) ++Rooms;
            for (int32 K=0;K<Related.Num();++K)
            {
                const auto& Key=Related[K];
                FString Text;
                int32 N;
                TArray<FString> Names;
                if (!J.PC.ReadSourcePassage(Key,N,Text,Names) || N<1 || N>120 || Text.IsEmpty() ||
                    (K==0 && !Direct.IsEmpty() && N!=S.Chapter)) return false;
                for (const auto& Name:Names) if (!Roster.Contains(Name)) return false;
                if (Id<J.PlaceCount) Witness.Add(Key);
            }
        }
        Log(FString::Printf(TEXT("SOURCES\t%d\trooms=%d\tcharacterKeys=%d\tpassages=%d"),
            J.Sites.Num(),Rooms,Roster.Num(),Witness.Num()));
        return Witness.Num()==Count;
    }
    #include "RubyPerformanceChecks.inl"

    bool Make(FRubyJourney& J)
    {
        FParse::Value(FCommandLine::Get(),TEXT("-RubySet="),Set);
        if (Set!=TEXT("core") && Set!=TEXT("camera") && Set!=TEXT("rooms") &&
            Set!=TEXT("sites") && Set!=TEXT("walk") && Set!=TEXT("quick") && Set!=TEXT("cast") && Set!=TEXT("story") && Set!=TEXT("saves") && Set!=TEXT("chapters") && Set!=TEXT("trails") && Set!=TEXT("prologue") && Set!=TEXT("chase") && Set!=TEXT("scenery") && Set!=TEXT("reels") && Set!=TEXT("stroll") && Set!=TEXT("screening") && Set!=TEXT("language")) return false;
        FParse::Value(FCommandLine::Get(),TEXT("-RubyFirst="),First);
        FParse::Value(FCommandLine::Get(),TEXT("-RubyEnd="),End);
        FParse::Value(FCommandLine::Get(),TEXT("-RubyFrames="),MinFrames);
        float Seconds=float(Settle);
        FParse::Value(FCommandLine::Get(),TEXT("-RubySettle="),Seconds);
        Settle=FMath::Clamp(double(Seconds),.1,60.);
        MinFrames=FMath::Clamp(MinFrames,4,3600);
        First=FMath::Max(First,0);
        bResume=FParse::Param(FCommandLine::Get(),TEXT("RubyContinue"));
        int32 Run=1;
        FParse::Value(FCommandLine::Get(),TEXT("-RubyRun="),Run);
        Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RubyTests")/
            FString::Printf(TEXT("%s-%03d"),*Set,FMath::Clamp(Run,0,9999)));
        if (!IFileManager::Get().MakeDirectory(*Dir,true)) return false;
        Log(FString::Printf(TEXT("RUN\t%s\tquality=%d\tlocale=%s\tfrom=%d\tto=%d"),*Set,J.Pref.Quality,J.Pref.bEnglish?TEXT("en"):TEXT("zh-Hant"),First,End));
        if(StoryCheck())return SetupStory(J);
        if(Set==TEXT("stroll"))
        {
            FApp::SetFixedDeltaTime(1./24.);
            FApp::SetUseFixedTimeStep(true);
            return First<J.Folio.TourCount();
        }
        if ((Set==TEXT("core") || Set==TEXT("quick")) && !VerifySources(J)) return false;
        if (Set==TEXT("cast") || Set==TEXT("chase"))
        {
            Index=First;
            End=FMath::Min(End,Set==TEXT("cast")?17:12);
            return Index<End && J.Company.IsValid();
        }
        if (Set==TEXT("scenery"))
        {
            FString Json;
            TSharedPtr<FJsonObject> Root;
            const FString Callbook=FPaths::ProjectDir()/TEXT("Utilities/RubyFilm");
            const FString Alternate=Callbook/FString::Printf(TEXT("scenery-%03d.json"),Run);
            const FString CallSheet=FPaths::FileExists(Alternate)?Alternate:Callbook/TEXT("Lenses.json");
            if(!FFileHelper::LoadFileToString(Json,*CallSheet) ||
                !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root) || !Root) return false;
            const auto& List=Root->GetArrayField(TEXT("shots"));
            for (int32 I=First;I<FMath::Min(End,List.Num());++I)
            {
                const auto& V=List[I]->AsArray();
                if(V.Num()!=8 && V.Num()!=12)return false;
                const bool Custom=V.Num()==12;
                auto N=[&](int32 K){return V[K]->AsNumber();};
                const int32 Id=int32(N(1));
                if(!J.Sites.IsValidIndex(Id))return false;
                const auto& S=J.Sites[Id];
                const auto P=S.Point;
                const bool Indoor=N(6)>.5 || S.bIndoor;
                const double Tilt=N(4);
                const double Yaw=-FMath::RadiansToDegrees(S.Yaw);
                const FRotator Shot(0.,Yaw+Tilt,0.);
                const FVector Behind=-Shot.Vector();
                const double Ground=J.Nav.Height(P)*100.;
                const FVector Center(-P.Z*100.,P.X*100.,Ground);
                const double Height=Custom?N(8):(Indoor?145.:191.);
                FVector Eye=Center+FVector::UpVector*Height;
                const double Back=Custom?FMath::Max(1.,N(9)):(Indoor?153.:593.+84.*FMath::Sin(Id*.436));
                double Used=0.;
                for(int32 K=1;K<=24;++K)
                {
                    const double Arc=Back*K/24.;
                    const FVector Trial=Eye+Behind*Arc;
                    const HonglouWalk::Point Q{Trial.Y*.01,-Trial.X*.01,P.Level};
                    if(!J.Nav.Walkable(Q) || !J.Nav.Visible(P,Q) || J.PC.Doors->Occluder(P,Q)>=0 ||
                       FMath::Abs(J.Nav.Height(Q)*100.-Ground)>86.)break;
                    Used=Arc;
                }
                Eye+=Behind*FMath::Max(0.,Used-17.);
                const bool Scenic=S.Kind==TEXT("山") || S.Kind==TEXT("峰") || S.Kind==TEXT("徑") ||
                    S.Kind==TEXT("岸") || S.Kind==TEXT("路") || S.Kind==TEXT("石");
                const double Ease=FMath::Clamp(Used/Back,0.,1.);
                if(!Indoor && !Custom)Eye.Z+=Scenic?38.:Ease*73.;
                const double Pitch=Custom?N(10):(Indoor?-4.3:Scenic?-.56:5.55-4.11*Ease);
                const FVector Look=Eye+FRotator(Pitch,Yaw+(Custom?N(11):Tilt*(Indoor?1.:.63)),0.).Vector()*400.;
                const double Angle=Custom?N(5):(Indoor?N(5)+2.:N(5)+11.-5.*Ease);
                Views.Add({FPaths::MakeValidFileName(V[0]->AsString()),Eye,Look,int32(N(2)),int32(N(3)),Angle,Id});
            }
            Log(FString::Printf(TEXT("PLACES\t%d of %d"),Views.Num(),List.Num()));
            return !Views.IsEmpty();
        }
        if (Set==TEXT("camera"))
        {
            FString Json;
            TSharedPtr<FJsonObject> Root;
            if (!FFileHelper::LoadFileToString(Json,*(J.DataDir/TEXT("Sightlines.json"))) ||
                !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root) || !Root) return false;
            const auto& Source=Root->GetArrayField(TEXT("views"));
            for (int32 I=First;I<FMath::Min(End,Source.Num());++I)
            {
                const auto& A=Source[I]->AsArray();
                if (A.Num()!=10) return false;
                auto N=[&](int32 K){return A[K]->AsNumber();};
                auto Point=[&](int32 K){return FVector(-N(K+2)*100.,N(K)*100.,N(K+1)*100.);};
                Views.Add({FPaths::MakeValidFileName(A[0]->AsString()),Point(1),Point(4),int32(N(7)),int32(N(8)),N(9),-1});
            }
            return !Views.IsEmpty();
        }
        if (Set==TEXT("rooms") || Set==TEXT("sites"))
        {
            const bool Room=Set==TEXT("rooms");
            const int32 Offset=Room?J.PlaceCount:0;
            const int32 Stop=FMath::Min(End,Room?J.Sites.Num()-Offset:J.PlaceCount);
            for (int32 I=First;I<Stop;++I)
            {
                const int32 Id=Offset+I;
                const auto& S=J.Sites[Id];
                const auto P=S.Point;
                const double Height=J.Nav.Height(P);
                const FVector Eye(-P.Z*100.,P.X*100.,Height*100.+161.9);
                const FVector Aim=Eye+FRotator(Room?-4.:.5,-FMath::RadiansToDegrees(S.Yaw),0.).Vector()*400.;
                Views.Add({FString::Printf(TEXT("%05d"),Id),Eye,Aim,1,0,62.,Id});
            }
            return !Views.IsEmpty();
        }
        return true;
    }
    void Pose(FRubyJourney& J,const RubyProof::FView& V) const
    {
        J.HidePanels();
        J.Mode=FRubyJourney::EMode::Capture;
        J.bStarted=true;
        J.Cursor(false);
        if (J.Sites.IsValidIndex(V.Site)) J.Nav.Reset(J.Sites[V.Site].Point,J.Sites[V.Site].Yaw,-.03);
        else if (auto P=J.Nav.Nearest({V.Camera.Y*.01,-V.Camera.X*.01,0},18.)) J.Nav.Reset(*P);
        J.PC.Doors->Refresh(J.Nav,false);
        J.Scan(true);
        J.PC.Land->SetView(V.Camera.Y*.01,-V.Camera.X*.01,J.Pref.Quality);
        J.PC.Air->SetTime(V.Hour,V.Season);
        J.PC.Air->SetView(V.Camera,J.bInside,false);
        J.PC.Eye->SetActorLocationAndRotation(V.Camera,(V.Aim-V.Camera).Rotation());
        J.PC.SetViewTarget(J.PC.Eye);
        J.SetLens(V.Fov);
    }
    void Walk(FRubyJourney& J,float Dt)
    {
        if (State==0)
        {
            if (!J.bStarted) {J.Enter();return;}
            if (Index<First) Index=First;
            if (Index>=FMath::Min(End,J.Folio.TourCount()))
            {Finish(J,true,TEXT("all scheduled routes"));return;}
            Expect=J.Folio.TourStops(Index);
            Reached.Reset();
            J.Tour(Index,true);
            State=1;Timer=0.;
            Frame.Reset();
            Log(FString::Printf(TEXT("START\t%d\t%s\tstops=%d"),Index,*J.TourName,Expect.Num()));
            return;
        }
        Timer+=Dt;
        Frame.Add(Dt);
        if (Timer>3000.) {Finish(J,false,TEXT("walk stalled"));return;}
        if (!J.Nav.HasRoute())
        {
            if (Reached!=Expect) {Finish(J,false,TEXT("itinerary incomplete"));return;}
            Log(FString::Printf(TEXT("ARRIVED\t%d\t%d\tdistance=%.3f\tfps=%.2f\tframes=%d\t%s"),Index,Reached.Num(),J.Nav.State().DistanceKm,
                Frame.Count/FMath::Max(.001,Frame.Sum),Frame.Count,*Frame.WallStats()));
            ++Index;
            State=0;
            return;
        }
        if (!J.Nav.Following() && Timer>3.) {Finish(J,false,TEXT("walk paused prematurely"));return;}
        if (!J.Nav.Walkable(J.Nav.State().At)) {Finish(J,false,TEXT("walk left the surveyed surface"));return;}
    }


    bool Step(FRubyJourney& J,int32 Which,FString& Name)
    {
        using F=FRubyJourney;
        using Page=FRubyFolio::EPage;
        const TCHAR* Names[]={
            TEXT("01-title"),TEXT("02-entrance"),TEXT("03-atlas"),TEXT("04-book"),
            TEXT("05-options"),TEXT("06-tours"),TEXT("07-saved"),TEXT("08-resume"),
            TEXT("09-route"),TEXT("10-photo"),TEXT("11-help"),TEXT("12-examine")
        };
        if (Which<0 || Which>=int32(UE_ARRAY_COUNT(Names))) return false;
        Name=Names[Which];
        switch (Which)
        {
        case 0: return J.Folio.IsOpen();
        case 1: J.Enter();return J.bStarted;
        case 2: J.Map(0);return J.Atlas.IsOpen();
        case 3:
        {
            const int32* Id=J.Indices.Find(TEXT("瀟湘館"));
            if (!Id) return false;
            J.Book(*Id);return J.Reader.IsOpen();
        }
        case 4: J.Shell(Page::Options);return J.Folio.IsOpen();
        case 5: J.Shell(Page::Tours);return J.Folio.IsOpen() && J.Folio.TourCount()==9;
        case 6:
            if (!J.Save(2) || !J.Cabinet.Present(2)) return false;
            J.Shell(Page::Load);return J.Folio.IsOpen();
        case 7:
            J.Enter(2);
            return J.bStarted && J.Know(0) && J.Nav.State().At.Level==0;
        case 8:
            J.Tour(0,false);
            return J.Nav.HasRoute() && !J.Nav.Following();
        case 9:
            J.Resume(true);
            J.Desired=52.;
            return J.Mode==F::EMode::Photo;
        case 10: J.Shell(Page::Help);return J.Folio.IsOpen();
        case 11:
            J.Resume();
            J.Nav.Clear();
            return true;
        }
        return false;
    }
    FString Active;
    double StartKm=0.;
    void Stroll(FRubyJourney& J,float Dt)
    {
        if(State==0)
        {
            if(!J.bStarted){J.Enter();return;}
            if(!J.bPlaying() || !J.Company || !J.Company->bVisible)return;
            Timer+=Dt;
            if(Timer<Settle)return;
            if(First>0)
            {
                const auto& Stops=J.Folio.TourStops(First);
                if(Stops.IsEmpty()){Finish(J,false,TEXT("missing stops"));return;}
                auto G=J.Goal(Stops[0]);
                if(!J.Nav.Reset(G.At,G.Yaw,-.035)){Finish(J,false,TEXT("start blocked"));return;}
                J.PC.Doors->Refresh(J.Nav);J.Scan(true);J.Resume();J.View(0.f);
            }
            StartKm=J.Nav.State().DistanceKm;
            Timer=0.;State=1;return;
        }
        if(State==1)
        {
            Timer+=Dt;
            if(Timer<Settle+.32)return;
            if(!Reel.Begin(Dir/TEXT("journey.mp4"),First,MinFrames)){Finish(J,false,TEXT("encoder"));return;}
            State=2;Timer=0.;return;
        }
        Timer+=Dt;
        if(Timer>240. || !Reel.Pull()){Finish(J,false,TEXT("record failure"));return;}
        if(Reel.Issued==24 && State==2)
        {
            J.Tour(First,true);State=3;
        }
        if(Reel.Issued<Reel.Total && Reel.Issued-Reel.Written<8)
        {
            const bool ExpectVeil=!J.Pref.bFirstPerson && J.ChaseCm>49. && !J.bZoom && !J.PC.Doors->IsSeated();
            if(!J.Nav.Walkable(J.Nav.State().At) || J.Company->bVisible!=ExpectVeil){Finish(J,false,TEXT("walker visibility or position"));return;}
            if(Reel.Issued%48==0)Log(FString::Printf(TEXT("WALKING\t%d\t%.3f\t%.2f\t%.2f"),Reel.Issued,J.Nav.State().DistanceKm,J.Company->Stride,J.Company->Walking));
            Reel.Screen->CaptureThisFrame(nullptr);++Reel.Issued;
        }
        if(Reel.Written==Reel.Total)
        {
            const double M=(J.Nav.State().DistanceKm-StartKm)*1000.;
            const bool Done=Reel.Stop();
            Finish(J,Done && M>2.,FString::Printf(TEXT("stroll %.3f m frames=%d"),M,Reel.Written));
        }
    }
    void Tick(FRubyJourney& J,float Dt)
    {
        if(StoryCheck()){StoryTick(J,Dt);return;}
        if (Set==TEXT("walk")) {Walk(J,Dt);return;}
        if (Set==TEXT("stroll")) {Stroll(J,Dt);return;}
        if (Set==TEXT("scenery") && State==3)
        {
            Timer+=Dt;
            if(Timer>300. || !Reel.Pull()){RestartPlate(J,TEXT("recording error"));return;}
            const auto& View=Views[Index];
            Reel.Capture(J,View.Camera,View.Aim,View.Fov);
            if(Reel.Written>=Reel.Total)
            {
                if(!Reel.Stop()){RestartPlate(J,TEXT("encoder incomplete"));return;}
                Log(FString::Printf(TEXT("FILM\t%s\tframes=%d\tseconds=%.3f\tsite=%d"),*Active,Reel.Written,Frame.Seconds(),View.Site));
                PlateAttempts=0;
                ++Index;State=0;
                if(GEngine && Index%6==0)GEngine->ForceGarbageCollection(true);
            }
            return;
        }
        if (!J.PhotoFile.IsEmpty()) return;
        if (State==2)
        {
            if (Images.IsEmpty() || IFileManager::Get().FileSize(*Images.Last())<2048)
            {Finish(J,false,TEXT("empty or missing screenshot"));return;}
            ++Index;
            State=0;
        }
        if (State==0)
        {
            if (Set==TEXT("cast"))
            {
                if(Index>=End){Finish(J,true,TEXT("audition films"));return;}
                J.Tale.Select=Index+1;
                J.DrawTale(FRubyTale::ESheet::Cast);
                if(!J.DramaUI() || J.Company->Preview!=Index+1 || J.Company->bVisible)
                {Finish(J,false,TEXT("wrong audition or silhouette"));return;}
                Active=FString::Printf(TEXT("person-%02d"),Index+1);
            }
            else if(Set==TEXT("chase"))
            {
                if(Index>=End){Finish(J,true,TEXT("garden silhouette and boom"));return;}
                if(!J.bStarted)J.Enter();
                const TCHAR* Places[]={TEXT("瀟湘館"),TEXT("怡紅院"),TEXT("大觀園"),TEXT("蘅蕪苑")};
                const int32* Match=J.Indices.Find(FString(Places[Index%4]));
                const int32 Site=Index>=6?J.PlaceCount+(Index-6)*14:Index==0?0:Match?*Match:Index*3;
                const auto G=J.Goal(Site);
                J.PC.Doors->Stand(J.Nav);
                if(!J.Nav.Reset(G.At,G.Yaw+(Index%3)*.56,-.048)) {Finish(J,false,TEXT("bad anchor"));return;}
                J.PC.Doors->Refresh(J.Nav);J.Scan(true);J.Resume();
                J.View(0.f);J.CastTick(0.f);
                Active=FString::Printf(TEXT("veil-%02d"),Index+1);
            }
            else if (Views.IsEmpty())
            {
                if (Index>=(Set==TEXT("quick")?2:12))
                {Finish(J,true,TEXT("panel and player checks"));return;}
                if (!Step(J,Index,Active)) {Finish(J,false,TEXT("panel failed ")+Active);return;}
            }
            else
            {
                while (bResume && Views.IsValidIndex(Index) &&
                    IFileManager::Get().FileSize(*(Dir/(Views[Index].Stem+(Set==TEXT("scenery")?TEXT(".mp4"):TEXT(".png")))))>2048) ++Index;
                if (!Views.IsValidIndex(Index))
                {Finish(J,true,TEXT("views rendered"));return;}
                const auto& V=Views[Index];
                Active=V.Stem;
                Pose(J,V);
                if(Set==TEXT("scenery")){Reel.Slope=V.Site%2==0?1.:-1.;Reel.Place(J,V.Camera,V.Aim,V.Fov,0);}
            }
            Timer=0.;Frame.Reset();State=1;return;
        }
        Timer+=Dt;
        if (Timer>300.) {Finish(J,false,TEXT("stream wait timed out ")+Active);return;}
        if (!J.PC.Land->IsReady()) {Frame.Reset();return;}
        if (Set==TEXT("core") && Views.IsEmpty() && Index==11)
        {
            J.bZoom=true;
            J.Desired=J.CloseLens;
            J.SetLens(J.CloseLens);
        }
        Frame.Add(Dt);
        if(Set==TEXT("scenery"))
        {
            if (Frame.Count<16 || Frame.Seconds()<Settle)return;
            if(!Reel.Begin(Dir/(Active+TEXT(".mp4")),Views[Index].Site,MinFrames)){RestartPlate(J,TEXT("no camera"));return;}
            Frame.Reset();Timer=0.;State=3;return;
        }
        if (Frame.Count<MinFrames || Frame.Seconds()<Settle) return;
        if(Set==TEXT("chase"))
        {
            if(!J.Company->bVisible || J.Tale.Active() || J.ChaseCm<0. || J.ChaseCm>312.)
            {Finish(J,false,TEXT("bad silhouette or boom"));return;}
            Log(FString::Printf(TEXT("SILHOUETTE\t%d\tarm=%.1f\tinside=%d\tsite=%s"),Index,J.ChaseCm,int(J.bInside),*J.Label(J.Here)));
        }
        if(Set==TEXT("cast"))
        {
            if(J.Company->bError){Finish(J,false,TEXT("missing clip ")+Active);return;}
            if(!J.Company->Screen() || J.Company->LastPTS<.38)return;
        }
        const bool bUI=Set==TEXT("cast") || Set==TEXT("chase") || (Views.IsEmpty() && Index!=9);
        if (!Capture(J,Active,bUI)) Finish(J,false,TEXT("failed to request capture"));
    }
};

void FRubyJourney::TestTick(float Dt)
{
    if (!bTesting) return;
    if (!QA)
    {
        QA=MakeShared<FRubyPhotoTest>();
        if (!QA->Make(*this))
        {
            Fail(TEXT("無法讀取本次實測清單。"));return;
        }
    }
    QA->Tick(*this,Dt);
}
void FRubyJourney::TestArrival(int32 Id)
{
    if (QA && QA->Set==TEXT("walk"))
    {
        QA->Reached.Add(Id);
        QA->Log(FString::Printf(TEXT("STOP\t%d\t%s\t%d\t%.4f"),Id,*Key(Id),Nav.State().At.Level,Nav.State().DistanceKm));
    }
}
#else
#include "RubyPackagedTest.inl"
void FRubyJourney::TestArrival(int32) {}
#endif

