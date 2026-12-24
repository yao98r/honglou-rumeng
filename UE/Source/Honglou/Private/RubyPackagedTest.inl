// Opt-in local checks for a cooked story build, using only its own viewport.
// No asset authoring, file imports, movie encoders or external input in this target.
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "RubyLanguage.h"
#include "Sound/SoundWaveProcedural.h"
#include "UnrealClient.h"

struct FRubyPhotoTest
{
    using StoryOp=FRubyTale::ECmd;
    using StorySheet=FRubyTale::ESheet;
    using JourneyMode=FRubyJourney::EMode;

    FString Dir=FPaths::ProjectSavedDir()/TEXT("RubyTests/Shipping");
    FString Active,Last;
    int32 Index=0,State=0,Wait=0,MinFrames=5,Images=0;
    double Settle=.22,Timer=0.,Started=FPlatformTime::Seconds();
    struct FMeter
    {
        int32 Count=0;
        void Reset(){Count=0;}
        void Add(double){++Count;}
    } Frame;

    FRubyPhotoTest()
    {
        IFileManager::Get().MakeDirectory(*Dir,true);
        Log(TEXT("RUN\tStoryProbe"));
        FApp::SetVolumeMultiplier(0.f);
    }
    void Log(const FString& Line) const
    {
        FFileHelper::SaveStringToFile(Line+TEXT("\n"),*(Dir/TEXT("run.tsv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    }
    void Finish(FRubyJourney& J,bool Ok,const FString& Detail) const
    {
        const FString Line=FString::Printf(TEXT("%s\tStoryProbe\t%s\tframes=%d\tseconds=%.2f"),
            Ok?TEXT("PASS"):TEXT("FAIL"),*Detail,Images,FPlatformTime::Seconds()-Started);
        Log(Line);
        FFileHelper::SaveStringToFile(Line,*(Dir/TEXT("result.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        J.bShutdown=true;
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:8);
    }
    bool Capture(FRubyJourney& J,const FString& Label,bool WithInterface)
    {
        Last=Dir/(Label+TEXT(".png"));
        J.RequestPhoto(Last,WithInterface);
        if(J.PhotoFile!=Last)return false;
        Log(TEXT("SHOT\t")+Label);
        State=2;++Images;
        return true;
    }
    bool BoundFilmKey(FRubyJourney& J,const FKey K)
    {
        FViewport* View=GEngine->GameViewport?GEngine->GameViewport->Viewport:nullptr;
        if(!View)return false;
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        J.PC.InputKey(FInputKeyEventArgs(View,Device,K,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        J.PC.InputKey(FInputKeyEventArgs(View,Device,K,IE_Released,0.f,false,FPlatformTime::Cycles64()));
        Log(TEXT("INPUT\t")+K.ToString());
        return true;
    }
    #include "RubyBilingualTests.inl"
};

void FRubyJourney::TestTick(float Dt)
{
    if(!bTesting || bShutdown || Mode==EMode::Loading || !PhotoFile.IsEmpty())return;
    if(!Company || Tale.Players.Num()!=18){Fail(TEXT("Cannot open the story test."));return;}
    if(!QA)QA=MakeShared<FRubyPhotoTest>();
    if(!QA->Last.IsEmpty())
    {
        if(IFileManager::Get().FileSize(*QA->Last)<1024){QA->Finish(*this,false,TEXT("missing image ")+QA->Last);return;}
        QA->Last.Reset();
    }
    QA->LanguageCheck(*this,Dt);
}
