// Compare the same sheltered and outdoor views in two isolated cooked builds.
// The command line is opt-in. A normal session cannot select any of these cameras.
static void CheckSurfaces(FRubyJourney& J,float Dt)
{
    using E=FRubyJourney::EMode;
    using P=FRubyJourney::FPoint;
    static const FString Dir=FPaths::ProjectSavedDir()/TEXT("RubyTests/Surface");
    static const FString Log=Dir/TEXT("run.tsv");
    static const FString Result=Dir/TEXT("result.txt");
    constexpr auto UTF=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
    static int32 Step=0,Shot=0,Frames=0;
    static FString Last;
    static double Wait=0.,Duration=0.,MeasureStart=0.;
    if(J.bTesting || J.bShutdown || !FParse::Param(FCommandLine::Get(),TEXT("RambleProbe")))return;
    auto End=[&](bool Passed,const FString& Detail)
    {
        FFileHelper::SaveStringToFile((Passed?TEXT("PASS\t"):TEXT("FAIL\t"))+Detail,*Result,UTF);
        J.bShutdown=true;
        FPlatformMisc::RequestExitWithStatus(false,Passed?0:5);
    };
    if (!Step && Duration==0.)
    {
        IFileManager::Get().MakeDirectory(*Dir,true);
        FFileHelper::SaveStringToFile(TEXT("name\tframes\tseconds\tms_per_frame\tlevel\tx\tz\tyaw\tpitch\tfov\tquality\tindoor\n"),*Log,UTF);
    }
    Duration+=Dt;
    if(Duration>174.) {End(false,TEXT("timeout"));return;}
    if(J.Mode==E::Loading || !J.PhotoFile.IsEmpty())return;
    if(!Last.IsEmpty())
    {
        if(IFileManager::Get().FileSize(*Last)<1024){End(false,TEXT("missing photo ")+Last);return;}
        Last.Reset();
    }
    auto& A=J.Pref;
    auto Capture=[&](FString Label,bool UI)
    {
        Last=Dir/(Label+TEXT(".png"));J.RequestPhoto(Last,UI);
        if(J.PhotoFile!=Last)End(false,TEXT("rejected photo ")+Last);
    };
    auto Open=[&](){ J.Press(EKeys::Escape);return J.Mode==E::Folio && J.Folio.IsOpen() && J.Folio.CurrentPage()==FRubyFolio::EPage::Pause;};
    auto Eye=[&](){return A.bFirstPerson && J.Mode==E::Walk && !J.Company->bVisible && J.ChaseCm==0. &&
        J.PC.Eye->GetActorLocation().Equals(J.PC.Doors->EyeCm(J.Nav.State()),.01);};
    Wait+=Dt;
    if(Wait<.28)return;
    if(Step==0)
    {
        if(Wait<1.68)return;
        if(!Eye()){End(false,TEXT("first-person shortcut"));return;}
        if(!Open()){End(false,TEXT("open first pause"));return;}
        Step=1;Wait=0.;return;
    }
    if(Step==1){Capture(TEXT("00-first-person-menu"),true);Step=2;Wait=0.;return;}
    if(Step==2)
    {
        if(!J.Folio.HandleKey(EKeys::V)||J.Mode!=E::Walk||A.bFirstPerson){End(false,TEXT("pause V to third"));return;}
        Step=3;Wait=0.;return;
    }
    if(Step==3)
    {
        if(!J.Company->bVisible || !Open()){End(false,TEXT("third-person resume"));return;}
        Step=4;Wait=0.;return;
    }
    if(Step==4){Capture(TEXT("01-third-person-menu"),true);Step=5;Wait=0.;return;}
    if(Step==5)
    {
        if(!J.Folio.HandleKey(EKeys::V) || !Eye()){End(false,TEXT("pause V to first"));return;}
        A.bAssistCamera=false;A.bHud=false;A.bGuide=false;A.bAmbientClock=false;A.Sway=0.;
        A.Hour=1;A.Climate=1;A.Quality=2;A.Cap=0;
        Step=6;Wait=0.;return;
    }
    const auto& Room=J.Sites[45];
    struct FLens {const TCHAR* Name;P At;double Yaw,Pitch,Fov;};
    const FLens Lenses[]={
        {TEXT("paving"),{0.,100.25,0},-.124,-.68,55.},
        {TEXT("door"),{0.,92.,0},-.486,.14,47.},
        {TEXT("tiles"),{0.,100.25,0},.236,.339,31.},
        {TEXT("lake"),{-12.,56.,0},-.6435011087932844,.069,53.},
        {TEXT("room"),Room.Point,Room.Yaw,-.075,66.}
    };
    const int32 Count=UE_ARRAY_COUNT(Lenses);
    if(Shot>=Count*3){End(true,TEXT("FirstPerson launch / pause V in both directions / eye height / 15 checks at 5 fixed positions"));return;}
    const FLens& Cam=Lenses[Shot%Count];
    const int32 Mode=Shot/Count;
    if(Step==6)
    {
        if(!J.Nav.Reset(Cam.At,Cam.Yaw,Cam.Pitch)){End(false,TEXT("bad location ")+FString(Cam.Name));return;}
        A.WeatherMode=Mode==0?RubyWeather::Fair:Mode==1?RubyWeather::Downpour:RubyWeather::Flurries;
        A.Fov=Cam.Fov;
        J.PC.Doors->Refresh(J.Nav);J.Scan(true);J.Apply();J.View(0.f);
        J.Gate(E::Walk);Wait=0.;Step=7;return;
    }
    if(Step==7)
    {
        if(!Eye()){End(false,TEXT("head position ")+FString(Cam.Name));return;}
        if(Wait<((Shot%Count)==0?3.65:1.48))return;
        MeasureStart=FPlatformTime::Seconds();Frames=0;Step=8;return;
    }
    ++Frames;
    const double Elapsed=FPlatformTime::Seconds()-MeasureStart;
    if(Elapsed<1.52||Frames<9)return;
    const FString Name=FString::Printf(TEXT("%02d-%s-%s"),Shot+2,Cam.Name,Mode==0?TEXT("dry"):Mode==1?TEXT("rain"):TEXT("snow"));
    const auto& Pose=J.Nav.State();
    const auto Row=FString::Printf(TEXT("%s\t%d\t%.5f\t%.5f\t%d\t%.3f\t%.3f\t%.4f\t%.4f\t%.3f\t%d\t%d\n"),
        *Name,Frames,Elapsed,1000.*Elapsed/Frames,Pose.At.Level,Pose.At.X,Pose.At.Z,Pose.Yaw,Pose.Pitch,J.Lens,A.Quality,int32(J.bInside));
    FFileHelper::SaveStringToFile(Row,*Log,UTF,&IFileManager::Get(),FILEWRITE_Append);
    Capture(Name,false);
    ++Shot;Step=6;Wait=0.;
}
