// Commandlet-style QA run within the cooked game. It only touches this game's
// scene, its viewport and an isolated set of saves. No external input or capture.
#include "InputKeyEventArgs.h"
#include "TravelCheck.inl"
#include "WeatherCheck.inl"
#include "SurfaceCheck.inl"
// Captures the actual camera at fixed distances through a swinging gate, a turn
// under the eaves and a sliding door. Run only with the isolated RambleProbe.
static void CheckWallRoute(FRubyJourney& J,float Delta)
{
    static const FString Dir=FPaths::ProjectSavedDir()/TEXT("RubyTests/Wall");
    static double Wait=0.,NextPhoto=0.;
    static int32 Step=0;
    static FString Last;
    auto End=[&](const TCHAR* Text,bool Pass){
        FFileHelper::SaveStringToFile(Text,*(Dir/TEXT("result.txt")));
        J.bShutdown=true;
        FPlatformMisc::RequestExitWithStatus(false,Pass?0:5);
    };
    Wait+=Delta;
    if(Wait>100.){End(TEXT("Timeout"),false);return;}
    if(J.Mode!=FRubyJourney::EMode::Walk || Wait<2. || !J.bStarted)return;
    if(Step==0)
    {
        IFileManager::Get().MakeDirectory(*Dir,true);
        J.Pref.bHud=false;J.Pref.bGuide=false;J.Pref.bAssistCamera=true;
        J.Pref.bFirstPerson=FParse::Param(FCommandLine::Get(),TEXT("EyeProbe"));
        if(!J.Nav.Reset()||!J.Nav.SetGoal({{-26.88,73.,0},-1,0.},true)){End(TEXT("Path failed"),false);return;}
        J.PC.Doors->Restore({},J.Nav);J.Nav.SetDistanceKm(0.);J.Scan(true);J.View(0.);
        NextPhoto=9.;Step=1;return;
    }
    const auto& S=J.Nav.State();
    const auto Pos=J.PC.Eye->GetActorLocation();
    const double Covered=S.DistanceKm*1000.;
    const auto Camera=HonglouWalk::Point{Pos.Y*.01,-Pos.X*.01,S.At.Level};
    const auto Look=J.PC.Eye->GetActorRotation();
    if(!J.Nav.Visible(S.At,Camera) || J.PC.Doors->PanelBetween(S.At,Camera,.01))
    {End(TEXT("Occluded camera"),false);return;}
    if(J.Pref.bFirstPerson && (J.Company->bVisible || !Pos.Equals(J.PC.Doors->EyeCm(S),.01)))
    {End(TEXT("Eye obstructed"),false);return;}
    if(J.ChaseCm<=49. && J.Company->bVisible){End(TEXT("Veil in lens"),false);return;}
    const FString Row=FString::Printf(TEXT("%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.3f\t%.3f\t%.3f\t%d\t%d\n"),
        Wait,Covered,S.At.X,S.At.Z,Camera.X,Camera.Z,Pos.Z,Look.Yaw,Look.Pitch,J.ChaseCm,J.ShoulderCm,
        int32(J.Nav.Visible(S.At,Camera)),int32(J.Company->bVisible));
    FFileHelper::SaveStringToFile(Row,*(Dir/TEXT("motion.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    if(!J.PhotoFile.IsEmpty())return;
    if(!Last.IsEmpty()&&IFileManager::Get().FileSize(*Last)<1024){End(TEXT("Frame failed"),false);return;}
    if(!J.Nav.HasRoute() && Covered>35.)
    {
        const bool Arrived=FMath::Abs(S.At.X+26.88)<.02 && FMath::Abs(S.At.Z-73.)<.02;
        End(Arrived?TEXT("PASS"):TEXT("Missed room"),Arrived);return;
    }
    if(Covered<NextPhoto)return;
    if(Covered>21. && Covered<34.){NextPhoto=34.;return;}
    Last=Dir/FString::Printf(TEXT("p%03d.png"),Step++);
    J.RequestPhoto(Last,false);NextPhoto=Covered+.53;
}

static void CheckRamble(FRubyJourney& J,float Delta)
{
    using E=FRubyJourney::EMode;
    using P=FRubyFolio::EPage;
    if(J.bTesting||J.bShutdown || !FParse::Param(FCommandLine::Get(),TEXT("RambleProbe")))return;
    if(FParse::Param(FCommandLine::Get(),TEXT("TravelProbe"))){CheckTravel(J,Delta);return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("WeatherProbe"))){CheckWeather(J,Delta);return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("SurfaceProbe"))){CheckSurfaces(J,Delta);return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("WallProbe"))){CheckWallRoute(J,Delta);return;}
    static int32 S=0,Total=0;
    static double Wait=0.,Time=0.,WalkTime=0.,Dist=0.;
    static bool bPaused=false,bBent=false,bTight=false;
    static int32 Destination=INDEX_NONE;
    static double FreeYaw=0.,TrackYaw=0.,RouteClock=0.;
    static FString Last;
    static const FString Dir=FPaths::ProjectSavedDir()/TEXT("RubyTests/Standalone");
    if(!Total){IFileManager::Get().MakeDirectory(*Dir,true);}
    ++Total;Time+=Delta;
    auto Report=[&](const FString& Line)
    {
        const FString Row=FString::Printf(TEXT("%d\t%d\t%.3f\t%.5f\t%s\n"),S,Total,Time,J.Nav.State().DistanceKm,*Line);
        FFileHelper::SaveStringToFile(Row,*(Dir/TEXT("run.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    };
    auto Finish=[&](bool Pass,const FString& Text)
    {
        const FString Line=(Pass?FString(TEXT("PASS\t")):FString(TEXT("FAIL\t")))+Text;
        Report(Line);
        FFileHelper::SaveStringToFile(Line,*(Dir/TEXT("result.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        J.bShutdown=true;
        FPlatformMisc::RequestExitWithStatus(false,Pass?0:5);
    };
    if(Time>210.){Finish(false,TEXT("timeout"));return;}
    if(J.Mode==E::Loading||!J.PhotoFile.IsEmpty())return;
    if(!Last.IsEmpty())
    {
        if(IFileManager::Get().FileSize(*Last)<1024){Finish(false,TEXT("missing viewport file ")+Last);return;}
        Last.Reset();
    }
    if(!J.bStarted||J.Tale.Active()||J.Company==nullptr||J.Company->Player.IsValid()||J.Company->Voice||J.Company->Veil==nullptr)
    {Finish(false,TEXT("free mode invariant"));return;}
    if(S==27 || S==28)
    {
        RouteClock+=Delta;
        if (J.ChaseCm>0. && J.ChaseCm<203.) bTight=true;
        if (FMath::Abs(FMath::UnwindRadians(J.Nav.State().Yaw-TrackYaw))>.45)bBent=true;
        if (RouteClock>57. || !J.Nav.Walkable(J.Nav.State().At))
        {Finish(false,TEXT("indoor approach or floor"));return;}
    }
    Wait+=Delta;
    if(Wait<(S==0?2.3:.65) || (S==0&&Total<35))return;
    auto Photo=[&](const TCHAR* Stem){
        Report(Stem);Last=Dir/(FString(Stem)+TEXT(".png"));J.RequestPhoto(Last,true);Wait=0.;++S;
    };
    auto Next=[&](const FString& Text){Report(Text);Wait=0.;++S;};
    // Drive the player controller rather than dispatch commands directly.
    auto Tap=[&](const FKey& Key){
        FViewport* View=GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
        const auto Device=FInputDeviceId::CreateFromInternalId(0);
        J.PC.InputKey(FInputKeyEventArgs(View,Device,Key,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        J.PC.InputKey(FInputKeyEventArgs(View,Device,Key,IE_Released,0.f,false,FPlatformTime::Cycles64()));
    };
    switch(S)
    {
    case 0:
        if(J.Mode!=E::Walk||!J.Company->bVisible || !J.Cabinet.Present(0))
        {Finish(false,TEXT("initial view or autosave not ready"));return;}
        Photo(TEXT("01-entrance"));return;
    case 1:
        Tap(EKeys::M);Next(TEXT("M"));return;
    case 2:
        if(J.Mode!=E::Atlas||!J.Atlas.IsOpen()){Finish(false,TEXT("map"));return;}
        Photo(TEXT("02-atlas"));return;
    case 3:
        J.Resume();Next(TEXT("resume"));return;
    case 4:
        Tap(EKeys::J);Next(TEXT("J"));return;
    case 5:
        if(!J.Reader.IsOpen()){Finish(false,TEXT("reader"));return;}
        Photo(TEXT("03-reader"));return;
    case 6:
        J.Resume();Next(TEXT("back"));return;
    case 7:
        Tap(EKeys::Escape);Next(TEXT("escape"));return;
    case 8:
        if(!J.Folio.IsOpen()||J.Page!=P::Pause){Finish(false,TEXT("menu"));return;}
        Photo(TEXT("04-pause"));return;
    case 9:
        J.Shell(P::Tours);Next(TEXT("tours"));return;
    case 10:
        if(!J.Folio.IsOpen()||J.Folio.TourCount()!=9){Finish(false,TEXT("tours"));return;}
        Photo(TEXT("05-tours"));return;
    case 11:
        J.Resume();
        if(!J.Save(2)||!J.Cabinet.Present(2)){Finish(false,TEXT("save"));return;}
        Dist=J.Nav.State().DistanceKm;
        J.Tour(0,true);
        if(!J.Nav.HasRoute()||!J.Nav.Following()){Finish(false,TEXT("initial itinerary"));return;}
        Next(TEXT("walk"));return;
    case 12:
        WalkTime+=Delta;
        if(!J.Nav.Walkable(J.Nav.State().At)){Finish(false,TEXT("off path"));return;}
        if(WalkTime>42.){Finish(false,TEXT("door blocked"));return;}
        if(J.Nav.State().DistanceKm<Dist+.009)return;
        if(!J.Company->bVisible){Finish(false,TEXT("no silhouette"));return;}
        Photo(TEXT("06-past-gate"));return;
    case 13:
        if(J.Nav.State().DistanceKm<Dist+.017)return;
        if(J.Nav.Following()){J.Press(EKeys::F);bPaused=!J.Nav.Following();}
        if(!bPaused){Finish(false,TEXT("stop"));return;}
        Next(TEXT("F pause"));return;
    case 14:
        Tap(EKeys::F9);Next(TEXT("F9"));return;
    case 15:
        if(!J.Folio.IsOpen()||J.Page!=P::Load){Finish(false,TEXT("load menu"));return;}
        Photo(TEXT("07-saves"));return;
    case 16:
        J.Enter(2); Next(TEXT("load 2"));return;
    case 17:
        if(J.Mode!=E::Walk||!J.Know(0)||J.Nav.State().At.Level!=0||FMath::Abs(J.Nav.State().DistanceKm-Dist)>.0001)
        {Finish(false,TEXT("restore"));return;}
        Photo(TEXT("08-restored"));return;
    case 18:
        Tap(EKeys::T);Next(TEXT("T"));return;
    case 19:
        if(!J.Folio.IsOpen()||J.Page!=P::Options){Finish(false,TEXT("settings"));return;}
        Photo(TEXT("09-options"));return;
    case 20:
        J.Resume(true);Next(TEXT("photo"));return;
    case 21:
        if(J.Mode!=E::Photo||J.Company->bVisible){Finish(false,TEXT("photo mode"));return;}
        Photo(TEXT("10-photo"));return;
    case 22:
        J.Resume(false); // Immediate X must survive a same-frame transition.
        if(!J.Pref.bAssistCamera)J.Press(EKeys::X);
        J.Press(EKeys::X);
        if(J.Pref.bAssistCamera){Finish(false,TEXT("instant X lost"));return;}
        Next(TEXT("toggle off"));return;
    case 23:{
        FRubyCabinet Readback;
        if(J.Pref.bAssistCamera||!Readback.Open(J.Cabinet.Folder)||Readback.Settings.bAssistCamera)
        {Finish(false,TEXT("camera disabled not saved"));return;}
        Tap(EKeys::X);
        J.Nav.Look(-.3,-.54);
        Next(TEXT("enable and look up"));return;
    }
    case 24:{
        FRubyCabinet Readback;
        if(J.Nav.State().Pitch<=.36||!Readback.Open(J.Cabinet.Folder)||!Readback.Settings.bAssistCamera)
        {Finish(false,TEXT("camera readback / idle override"));return;}
        Tap(EKeys::C);
        Next(TEXT("C reframe"));return;
    }
    case 25:
        if(FMath::Abs(J.Nav.State().Pitch)>.045){Finish(false,TEXT("return to horizon"));return;}
        Photo(TEXT("11-centred"));return;
    case 26:
        for(int32 I=J.PlaceCount;I<J.Sites.Num();++I)
        {
            const auto& R=J.Sites[I];
            if(!R.bIndoor || R.Point.Level!=0 || FMath::Abs(R.Point.X)>31. || FMath::Abs(R.Point.Z-81.)>20.)continue;
            if(J.Target(I,R.Point,true)){Destination=I;break;}
        }
        if(Destination<0 || !J.Nav.Following()){Finish(false,TEXT("find nearby interior"));return;}
        J.Nav.Look(.65,-.21);FreeYaw=J.Nav.State().Yaw;
        Next(TEXT("manual look on interior route ")+J.Label(Destination));return;
    case 27:
        if(FMath::Abs(J.Nav.State().Yaw-FreeYaw)>.008)
        {Finish(false,TEXT("manual orbit overwritten"));return;}
        TrackYaw=FreeYaw;
        Next(TEXT("free orbit held"));return;
    case 28:
        if(J.Nav.HasRoute())return;
        if(!J.bInside || !bBent || !bTight || J.Room!=Destination)
        {
            Finish(false,FString::Printf(TEXT("room %d wanted %d inside %d bend %d boom %d"),J.Room,Destination,int(J.bInside),int(bBent),int(bTight)));
            return;
        }
        Next(TEXT("turned, entered, boom shortened"));return;
    case 29:
        if(J.ChaseCm>198.2 || J.ChaseCm<0.){Finish(false,TEXT("room camera distance"));return;}
        Photo(TEXT("12-room"));return;
    case 30:
        Tap(EKeys::X);
        J.Nav.Look(.42,-.27);
        FreeYaw=J.Nav.State().Yaw;
        Next(TEXT("room manual override"));return;
    case 31:
        if(FMath::Abs(J.Nav.State().Yaw-FreeYaw)>.001 || J.Pref.bAssistCamera)
        {Finish(false,TEXT("manual camera shifted"));return;}
        Tap(EKeys::X);
        Tap(EKeys::MiddleMouseButton);
        Next(TEXT("middle mouse"));return;
    case 32:
        if(FMath::Abs(J.Nav.State().Pitch)>.05||!J.Pref.bAssistCamera)
        {Finish(false,TEXT("middle mouse did not centre"));return;}
        Photo(TEXT("13-room-centred"));return;
    case 33:
        J.Nav.Look(.09,-.39);
        Next(TEXT("look before Home"));return;
    case 34:
        if(J.Nav.State().Pitch<.22){Finish(false,TEXT("home setup"));return;}
        Tap(EKeys::Home);Next(TEXT("real Home"));return;
    case 35:
        if(FMath::Abs(J.Nav.State().Pitch)>.05){Finish(false,TEXT("Home input not bound"));return;}
        if(!J.Pref.bEnglish)Tap(EKeys::L);
        Next(TEXT("L"));return;
    case 36:
        if(!J.Pref.bEnglish || !RubyLex::English() || J.Folio.Tale)
        {Finish(false,TEXT("language switch or stray narrative"));return;}
        Photo(TEXT("14-English-walk"));return;
    case 37:
        Tap(EKeys::M);Next(TEXT("M in English"));return;
    case 38:
        if(!J.Atlas.IsOpen() || J.Atlas.FindText(TEXT("元墓"))!=1069 ||
           J.Atlas.FindText(TEXT("Mount Yuanmu"))!=1069 || J.Atlas.FindText(TEXT("Daiyu's Bedroom"))!=45 ||
           J.Atlas.FindText(TEXT("120"))<0 || J.Atlas.FindText(TEXT("瀟湘館"))!=33 ||
           J.Atlas.FindText(TEXT("Bamboo Lodge"))!=33){Finish(false,TEXT("map search in English"));return;}
        Photo(TEXT("15-English-map"));return;
    case 39:
        J.Resume();J.Shell(P::Options);Next(TEXT("English options"));return;
    case 40:
        if(!J.Folio.IsOpen()){Finish(false,TEXT("English menu"));return;}
        Photo(TEXT("16-English-options"));return;
    case 41:
        J.Shell(P::Language);Next(TEXT("language menu"));return;
    case 42:
        Photo(TEXT("17-languages"));return;
    case 43:
        J.Shell(P::About);Next(TEXT("credits"));return;
    case 44:
        Photo(TEXT("18-about"));return;
    case 45:
        J.Resume();Tap(EKeys::J);Next(TEXT("J English"));return;
    case 46:
        if(!J.Reader.IsOpen()){Finish(false,TEXT("book in English"));return;}
        Photo(TEXT("19-place"));return;
    case 47:
        J.Reader.Open(1);
        if(!J.Reader.FindText(TEXT("Crimson Pearl"))){Finish(false,TEXT("English chapter search"));return;}
        Next(TEXT("Crimson Pearl"));return;
    case 48:
        Photo(TEXT("20-novel"));return;
    case 49:
        if(!J.Reader.HandleKey(EKeys::B)||J.Pref.BookLanguage!=2 || !J.Reader.FindText(TEXT("通靈")))
        {Finish(false,TEXT("bilingual search"));return;}
        Next(TEXT("B"));return;
    case 50:
        Photo(TEXT("21-parallel"));return;
    case 51:
    {
        FRubyCabinet Saved;
        if(!Saved.Open(J.Cabinet.Folder)||Saved.Settings.BookLanguage!=2 || !Saved.Settings.bEnglish ||
           !Saved.Settings.bAssistCamera){Finish(false,TEXT("saved language"));return;}
        J.Reader.Open(120);
        if(!J.Reader.HandleKey(EKeys::End)){Finish(false,TEXT("chapter 120"));return;}
        Next(TEXT("chapter 120"));return;
    }
    case 52:
        Photo(TEXT("22-finale"));return;
    case 53:
        if(!J.Reader.HandleKey(EKeys::B)||J.Pref.BookLanguage!=0){Finish(false,TEXT("B back"));return;}
        J.Resume();Tap(EKeys::L);Next(TEXT("restore"));return;
    case 54:
        if(J.Pref.bEnglish || RubyLex::English() || J.Pref.BookLanguage!=0){Finish(false,TEXT("restore zh"));return;}
        if(J.Pref.bFirstPerson){Finish(false,TEXT("unexpected first person default"));return;}
        Tap(EKeys::V);Next(TEXT("V at room"));return;
    case 55:
    {
        FRubyCabinet Saved;
        if(!J.Pref.bFirstPerson || J.Company->bVisible || J.ChaseCm!=0. || !J.PC.Eye->GetActorLocation().Equals(J.PC.Doors->EyeCm(J.Nav.State()),.01)
            || !Saved.Open(J.Cabinet.Folder) || !Saved.Settings.bFirstPerson)
        {Finish(false,TEXT("first person or stored preference"));return;}
        Photo(TEXT("23-first-room"));return;
    }
    case 56:
        Tap(EKeys::F1);Next(TEXT("help in zh"));return;
    case 57:
        if(!J.Folio.IsOpen()){Finish(false,TEXT("help in zh"));return;}
        Photo(TEXT("24-help"));return;
    case 58:
        J.Resume();Tap(EKeys::L);Next(TEXT("first person English"));return;
    case 59:
        Tap(EKeys::F1);Next(TEXT("help in en"));return;
    case 60:
        if(!J.Folio.IsOpen() || !J.Pref.bEnglish){Finish(false,TEXT("help in en"));return;}
        Photo(TEXT("25-help-en"));return;
    case 61:
        J.Resume(true);Next(TEXT("photo from first"));return;
    case 62:
        if(J.Mode!=E::Photo || J.Company->bVisible){Finish(false,TEXT("first person photo"));return;}
        J.Resume();Tap(EKeys::L);Next(TEXT("resume first"));return;
    case 63:
        if(!J.Pref.bFirstPerson || J.Company->bVisible || J.Pref.bEnglish)
        {Finish(false,TEXT("first person after photo"));return;}
        if(!J.Nav.SetGoal({{0.,100.,0},-1,0.},true)){Finish(false,TEXT("return"));return;}
        Next(TEXT("guided first person"));return;
    case 64:
        if(J.Company->bVisible || J.ChaseCm!=0. || !J.PC.Eye->GetActorLocation().Equals(J.PC.Doors->EyeCm(J.Nav.State()),.01))
        {Finish(false,TEXT("eye on route"));return;}
        if(J.Nav.HasRoute())return;
        if(!J.Nav.Reset()){Finish(false,TEXT("return to gate"));return;}
        J.Scan(true);J.View(0.f);Next(TEXT("gate from eye"));return;
    case 65:
        Photo(TEXT("26-first-gate"));return;
    case 66:
        Tap(EKeys::V);Next(TEXT("V back to third"));return;
    case 67:
        Tap(EKeys::Y);Next(TEXT("Y via player controller"));return;
    case 68:
        if(J.Mode!=E::Folio || !J.Folio.IsOpen() || J.Folio.CurrentPage()!=P::Weather)
        {Finish(false,TEXT("weather shortcut binding"));return;}
        if(!J.Folio.HandleKey(EKeys::Y) || J.Mode!=E::Walk || J.Folio.IsOpen())
        {Finish(false,TEXT("weather shortcut return"));return;}
        Next(TEXT("Y returns from weather"));return;
    default:
    {
        FRubyCabinet Saved;
        if(J.Pref.bFirstPerson || !J.Company->bVisible || J.ChaseCm<160. || !Saved.Open(J.Cabinet.Folder) || Saved.Settings.bFirstPerson)
        {Finish(false,TEXT("third person restored"));return;}
        Finish(true,TEXT("Shipping / silent walk / silhouette / map / literature / 9 routes / gate / stop / save and load / options / photo / camera preferences / C / X / guided orbit / indoor turn / boom / middle mouse / Home / InputKey bindings / English L / English atlas / bilingual B / matching search / settings / ch120 / V / first person eye / saved preference / photo return / guided first person / F1 zh and en / third person restored"));return;
    }
    }
}
