// A cooked garden test. Invoked by CheckRamble only with -RambleProbe -WeatherProbe.
// All files, including the legacy-format fixtures, stay under Saved/RubyTests.
#include "ImageUtils.h"
#include "RubyCabinetCodec.h"
#include "RubyWeather.h"

static void CheckWeather(FRubyJourney& J,float Delta)
{
    using Mode=FRubyJourney::EMode;
    using Page=FRubyFolio::EPage;
    using Point=FRubyJourney::FPoint;
    namespace W=RubyWeather;
    if (J.bTesting || J.bShutdown || !FParse::Param(FCommandLine::Get(),TEXT("RambleProbe")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("WeatherProbe"))) return;
    static const FString Dir=FPaths::ProjectSavedDir()/TEXT("RubyTests/Weather");
    static const FString Log=Dir/TEXT("run.tsv"),Result=Dir/TEXT("result.txt"),Compare=Dir/TEXT("compare.tsv");
    static const FString Profile=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RubyTests/Ramble"));
    static const FKey Row[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
    static const FKey Pad[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
                             EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight};
    static const TCHAR* const Pictures[]={TEXT(""),TEXT("02-clear"),TEXT("03-overcast"),TEXT("04-mist"),
        TEXT("05-drizzle"),TEXT("06-rain"),TEXT("07-snow")};
    constexpr auto UTF=FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
    constexpr double Start=346.,Settle=3.65;
    // The same view of Fragrant Infusion Pavilion used on the title screen.
    const Point Shore{-12.,56.,0};
    constexpr double Yaw=-.6435011087932844,Pitch=.069;
    static int32 Step=0,Frames=0,Manual=W::Fair,Measure=0,Pairs=0;
    static double Time=0.,Wait=0.,Frozen=0.,LastSample=0.;
    static float MidWet=-1.f;
    static bool Blended=false,LightRain=false;
    static FString Last;
    static FVector FixedEye;
    static FRotator FixedLook;
    static TArray<FColor> Samples[7];
    static FIntPoint Size;
    if (!Frames)
    {
        IFileManager::Get().MakeDirectory(*Dir,true);
        FFileHelper::SaveStringToFile(TEXT("RUNNING"),*Result,UTF);
        FFileHelper::SaveStringToFile(TEXT("step\tframe\tseconds\tforecast_s\tclimate\tmode\tsky\train\tsnow\twet\tfrost\tinstances\tleaks\tinside\ten\tx\tz\tfloor\tyaw\tpitch\tevent\n"),*Log,UTF);
        FFileHelper::SaveStringToFile(TEXT("a\tb\twidth\theight\tsamples\tmean_abs_rgb\tfraction_over_4\n"),*Compare,UTF);
    }
    ++Frames;Time+=Delta;
    auto& P=J.Pref;
    const auto& Pose=J.Nav.State();
    struct FReading {float Rain=0,Snow=0,Wet=0,Frost=0;int32 Visible=0,Leaks=0;};
    auto MeasureAir=[&]()
    {
        FReading A;
        J.PC.Air->ProbeWeather(A.Rain,A.Snow,A.Wet,A.Frost,A.Visible,A.Leaks);
        return A;
    };
    auto LogEvent=[&](const FString& Event)
    {
        const auto A=MeasureAir();
        const FString Line=FString::Printf(TEXT("%d\t%d\t%.3f\t%.6f\t%d\t%d\t%d\t%.5f\t%.5f\t%.5f\t%.5f\t%d\t%d\t%d\t%d\t%.4f\t%.4f\t%d\t%.5f\t%.5f\t%s\n"),
            Step,Frames,Time,P.WeatherTime,P.Climate,P.WeatherMode,W::Sky(P.Climate,P.WeatherMode,P.WeatherTime),
            A.Rain,A.Snow,A.Wet,A.Frost,A.Visible,A.Leaks,int32(J.bInside),int32(RubyLex::English()),
            Pose.At.X,Pose.At.Z,Pose.At.Level,Pose.Yaw,Pose.Pitch,*Event);
        FFileHelper::SaveStringToFile(Line,*Log,UTF,&IFileManager::Get(),FILEWRITE_Append);
    };
    auto Finish=[&](bool Pass,const FString& Text)
    {
        const FString Line=(Pass?FString(TEXT("PASS\t")):FString(TEXT("FAIL\t")))+Text;
        LogEvent(Line);
        const bool Written=FFileHelper::SaveStringToFile(Line,*Result,UTF);
        J.bShutdown=true;
        FPlatformMisc::RequestExitWithStatus(false,Pass && Written?0:5);
    };
    auto Fail=[&](const FString& Text){Finish(false,Text);};
    if (!FPaths::IsSamePath(J.Cabinet.Folder,Profile) || !J.Cabinet.LegacyFolder.IsEmpty() ||
        J.Cabinet.Route!=INDEX_NONE || J.Cabinet.bReadOnly || !J.bStarted || J.Tale.Active())
    {Fail(TEXT("not an isolated writable garden profile"));return;}
    if (Time>195.) {Fail(TEXT("weather probe timed out"));return;}
    if (J.Mode==Mode::Loading || !J.PhotoFile.IsEmpty()) return;
    if (!Last.IsEmpty())
    {
        FImage Image;
        if (!FImageUtils::LoadImage(*Last,Image) || Image.SizeX<320 || Image.SizeY<180)
        {Fail(TEXT("missing or invalid screenshot ")+Last);return;}
        if (Measure)
        {
            if (Measure==W::Fair) Size=FIntPoint(Image.SizeX,Image.SizeY);
            if (Size!=FIntPoint(Image.SizeX,Image.SizeY)) {Fail(TEXT("viewport changed during comparison"));return;}
            Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
            const auto Pixels=Image.AsBGRA8();
            auto& PixelsNow=Samples[Measure];
            int32 Dark=255,Bright=0;
            for (int32 Y=3;Y<Size.Y;Y+=8) for (int32 X=3;X<Size.X;X+=8)
            {
                const FColor C=Pixels[int64(Y)*Size.X+X];
                PixelsNow.Add(C);
                const int32 Luma=(int32(C.R)+2*int32(C.G)+int32(C.B))/4;
                Dark=FMath::Min(Dark,Luma);Bright=FMath::Max(Bright,Luma);
            }
            if (Bright-Dark<32) {Fail(TEXT("blank or flat outdoor frame"));return;}
            for (int32 I=1;I<Measure;++I)
            {
                const auto& Prev=Samples[I];
                if (Prev.Num()!=PixelsNow.Num()) {Fail(TEXT("sample grid mismatch"));return;}
                double Diff=0.;int32 Changed=0;
                for (int32 N=0;N<Prev.Num();++N)
                {
                    const FColor A=Prev[N],B=PixelsNow[N];
                    const int32 D=FMath::Abs(int32(A.R)-B.R)+FMath::Abs(int32(A.G)-B.G)+FMath::Abs(int32(A.B)-B.B);
                    Diff+=D;if (D>12) ++Changed;
                }
                const double Average=Diff/(3.*Prev.Num()),Fraction=double(Changed)/Prev.Num();
                const FString Line=FString::Printf(TEXT("%s\t%s\t%d\t%d\t%d\t%.4f\t%.5f\n"),
                    Pictures[I],Pictures[Measure],Size.X,Size.Y,Prev.Num(),Average,Fraction);
                FFileHelper::SaveStringToFile(Line,*Compare,UTF,&IFileManager::Get(),FILEWRITE_Append);
                if (Average<1. || Fraction<.025) {Fail(TEXT("outdoor scenes too similar ")+Line);return;}
                ++Pairs;
            }
        }
        Last.Reset();Measure=0;
    }
    Wait+=Delta;
    auto Move=[&](int32 Next,const FString& Event){LogEvent(Event);Wait=0.;Step=Next;};
    auto Photo=[&](const TCHAR* Name,int32 Next,bool UI=false,int32 CompareMode=0)
    {
        Last=Dir/(FString(Name)+TEXT(".png"));Measure=CompareMode;
        J.RequestPhoto(Last,UI);
        if (J.PhotoFile!=Last) {Fail(TEXT("screenshot request rejected ")+Last);return;}
        Move(Next,Name);
    };
    auto Panel=[&](){return J.Mode==Mode::Folio && J.Folio.IsOpen() && J.Folio.CurrentPage()==Page::Weather;};
    auto OpenY=[&]()
    {
        if (J.Mode!=Mode::Walk) return false;
        J.Press(EKeys::Y);
        return Panel();
    };
    auto CloseY=[&](){return Panel() && J.Folio.HandleKey(EKeys::Y) && J.Mode==Mode::Walk && !J.Folio.IsOpen();};
    auto Choose=[&](int32 Key)
    {
        return OpenY() && J.Folio.HandleKey(Row[Key]) && P.WeatherMode==Key && CloseY();
    };
    auto AllKeys=[&](bool English)
    {
        if (!Panel() || P.bEnglish!=English || RubyLex::English()!=English) return false;
        for (int32 Pass=0;Pass<2;++Pass) for (int32 K=0;K<=W::Variable;++K)
        {
            if (!J.Folio.HandleKey(Pass?Pad[K]:Row[K]) || P.WeatherMode!=K || P.WeatherTime!=Start ||
                !Panel() || P.Climate!=1 || P.Hour!=1) return false;
            LogEvent(FString::Printf(TEXT("%s %d"),Pass?TEXT("pad"):TEXT("row"),K+1));
        }
        FRubyCabinet Check;
        return Check.Open(Profile) && Check.Settings.bEnglish==English && Check.Settings.WeatherMode==W::Variable &&
            Check.Settings.WeatherTime==Start;
    };
    auto Stable=[&]()
    {
        const auto A=MeasureAir();
        const auto B=W::Sample(P.Climate,P.WeatherMode,P.WeatherTime);
        const bool Falling=B.Rainfall>.008f || B.Snowfall>.008f;
        return !A.Leaks && (Falling?A.Visible>0:A.Visible==0) &&
            FMath::Abs(A.Rain-B.Rainfall)<.012f && FMath::Abs(A.Snow-B.Snowfall)<.012f &&
            FMath::Abs(A.Wet-B.Wet)<.012f && FMath::Abs(A.Frost-B.Frost)<.012f;
    };
    auto SameView=[&]()
    {
        return J.Mode==Mode::Walk && Pose.At==Shore && !J.bInside && P.bFirstPerson && P.Hour==1 && P.Climate==1 &&
            J.PC.Eye->GetActorLocation().Equals(FixedEye,.02) && J.PC.Eye->GetActorRotation().Equals(FixedLook,.02);
    };
    // Sample active changes as well as settled values. Visible counts include
    // the uncovered cells outside the room, so zero leaks is the roof test.
    if ((Step==9 || Step==12 || Step==19) && Time-LastSample>=.24)
    {
        LastSample=Time;
        const auto A=MeasureAir();
        if (A.Leaks || A.Rain<0.f || A.Snow<0.f || A.Wet<0.f || A.Frost<0.f || A.Wet+A.Frost>1.001f)
        {Fail(TEXT("invalid transition value or covered particle centre"));return;}
        if (Step==9 && Manual==W::Downpour && A.Rain>.42f && A.Rain<.96f) Blended=true;
        if (Step==12 && A.Rain>.05f && A.Rain<.33f && A.Visible>0) LightRain=true;
        if (Step==19 && P.WeatherTime>374. && P.WeatherTime<377.) MidWet=A.Wet;
        LogEvent(TEXT("sample"));
    }
    if (Wait<.48) return;
    switch(Step)
    {
    case 0:
        if (Wait<1.5) return;
        P.bFirstPerson=true;P.bAssistCamera=false;P.Sway=0.;P.Fov=50.;P.bEnglish=P.bEnglishSubs=false;
        P.bHud=false;P.bGuide=false;P.bAmbientClock=false;P.Hour=1;P.Climate=1;P.WeatherMode=W::Follow;P.WeatherTime=Start;
        J.Enter();Move(1,TEXT("fresh isolated garden"));return;
    case 1:
        if (!J.Nav.Reset(Shore,Yaw,Pitch)) {Fail(TEXT("shore camera not walkable"));return;}
        J.PC.Doors->Refresh(J.Nav);J.Scan(true);J.View(0.f);J.Gate(Mode::Walk);
        Move(2,TEXT("fixed pavilion camera"));return;
    case 2:
        if (Wait<1.6) return;
        FixedEye=J.PC.Eye->GetActorLocation();FixedLook=J.PC.Eye->GetActorRotation();
        if (!SameView() || !OpenY()) {Fail(TEXT("Y in Chinese or camera"));return;}
        Move(3,TEXT("Y zh"));return;
    case 3:
        if (!AllKeys(false)) {Fail(TEXT("Chinese row, keypad or preferences"));return;}
        Move(4,TEXT("zh keys verified"));return;
    case 4:
        if (Wait<Settle) return;
        if (!Stable() || P.WeatherTime!=Start || !Panel()) {Fail(TEXT("Chinese live preview or clock"));return;}
        Photo(TEXT("00-zh-weather"),5,true);return;
    case 5:
        if (!CloseY()) {Fail(TEXT("Y did not close Chinese weather"));return;}
        J.Press(EKeys::L);
        if (!OpenY()) {Fail(TEXT("Y in English"));return;}
        Move(6,TEXT("L then Y en"));return;
    case 6:
        if (!AllKeys(true)) {Fail(TEXT("English row, keypad or preferences"));return;}
        Move(7,TEXT("en keys verified"));return;
    case 7:
        if (Wait<Settle) return;
        if (!Stable() || P.WeatherTime!=Start || !Panel()) {Fail(TEXT("English live preview or clock"));return;}
        Photo(TEXT("01-en-weather"),8,true);return;
    case 8:
        if (!CloseY()) {Fail(TEXT("Y did not close English weather"));return;}
        J.Press(EKeys::L);
        if (RubyLex::English() || !Choose(Manual)) {Fail(TEXT("select clear sky"));return;}
        Move(9,TEXT("begin manual presets"));return;
    case 9:
        if (Wait<Settle) return;
        if (!SameView() || P.WeatherMode!=Manual || P.WeatherTime!=Start || !Stable())
        {Fail(TEXT("unsettled manual mode or camera drift ")+FString(Pictures[Manual]));return;}
        Photo(Pictures[Manual],10,false,Manual);return;
    case 10:
        if (Manual<W::Flurries)
        {
            if (!Choose(++Manual)) {Fail(TEXT("next manual selection"));return;}
            Move(9,TEXT("switch mode"));return;
        }
        if (Pairs!=15 || !Blended || !OpenY() || !J.Folio.HandleKey(EKeys::Eight) || P.WeatherMode!=W::Variable)
        {Fail(TEXT("image comparisons, manual blend or dynamic key"));return;}
        Move(11,TEXT("15 image pairs and intermediate rain confirmed"));return;
    case 11:
        if (Wait<Settle) return;
        if (P.WeatherTime!=Start || !Stable() || MeasureAir().Rain<.35f || !CloseY())
        {Fail(TEXT("dynamic drizzle preview"));return;}
        Move(12,TEXT("start natural transition from drizzle"));return;
    case 12:
        if (P.WeatherTime<361.4) return;
        if (!SameView() || !LightRain || !Stable() || MeasureAir().Rain>.002f || MeasureAir().Wet<.46f)
        {Fail(TEXT("rain stopped without a wet surface"));return;}
        Frozen=P.WeatherTime;
        J.Press(EKeys::M);Move(13,TEXT("rain stopped, M freezes forecast"));return;
    case 13:
        if (Wait<1.4) return;
        if (P.WeatherTime!=Frozen || J.Mode!=Mode::Atlas || !J.Atlas.HandleKey(EKeys::Escape) || J.Mode!=Mode::Walk)
        {Fail(TEXT("map forecast pause"));return;}
        J.Resume(true);Move(14,TEXT("photo mode pause"));return;
    case 14:
        if (Wait<1.4) return;
        if (P.WeatherTime!=Frozen || J.Mode!=Mode::Photo) {Fail(TEXT("photo forecast pause"));return;}
        J.Press(EKeys::P);
        if (!OpenY()) {Fail(TEXT("weather after photo"));return;}
        Move(15,TEXT("weather panel pause"));return;
    case 15:
    {
        if (Wait<1.4) return;
        FRubyEntry Slot;
        if (!Panel() || P.WeatherTime!=Frozen || !Stable() || !J.Save(1) || !J.Cabinet.Read(1,Slot) ||
            Slot.WeatherMode!=W::Variable || FMath::Abs(Slot.WeatherTime-Frozen)>.00001 ||
            J.Cabinet.Heading[1].WeatherMode!=W::Variable || FMath::Abs(J.Cabinet.Heading[1].WeatherTime-Frozen)>.00001)
        {Fail(TEXT("paused residual or slot forecast"));return;}
        Photo(TEXT("08-zh-dynamic-paused"),16,true);return;
    }
    case 16:
        if (!CloseY() || !Choose(W::Fair)) {Fail(TEXT("change weather before reload"));return;}
        Move(17,TEXT("change to clear before loading dynamic slot"));return;
    case 17:
        if (Wait<Settle) return;
        if (!Stable() || MeasureAir().Wet>.001f) {Fail(TEXT("clear weather before load"));return;}
        J.Enter(1);
        if (J.Mode!=Mode::Loading || P.WeatherMode!=W::Variable || FMath::Abs(P.WeatherTime-Frozen)>.00001 ||
            J.Cabinet.bUsedBackup || J.Cabinet.bUsedTemporary)
        {Fail(TEXT("dynamic time not restored"));return;}
        Move(18,TEXT("reload exact dynamic clock"));return;
    case 18:
        if (Wait<Settle) return;
        if (!SameView() || P.WeatherTime<=Frozen || !Stable() || MeasureAir().Wet<.34f)
        {Fail(TEXT("wet ground after loading"));return;}
        Photo(TEXT("09-residual-wet"),19);return;
    case 19:
        if (P.WeatherTime<392.) return;
        if (!SameView() || !Stable() || MidWet<.19f || MidWet>.32f || MeasureAir().Wet>.001f)
        {Fail(TEXT("residual did not gradually dry"));return;}
        Photo(TEXT("10-dry"),20);return;
    case 20:
    {
        // Generate pre-weather fixtures through the same native game writer.
        // Only slot 3 of the isolated probe profile and a throwaway options
        // folder are written. The original dynamic slot remains available.
        const RubyVault::Store Files{std::wstring(*Profile),{}};
        auto Old=Files.Load(1),OldSettings=Files.Load(-1);
        if (!Old.Found || !OldSettings.Found) {Fail(TEXT("missing fixture sources"));return;}
        Old.Data.Object.erase("weather_mode");Old.Data.Object.erase("weather_time");
        Old.Data["climate"]=4;
        auto& Options=OldSettings.Data["options"];
        Options.Object.erase("weather_mode");Options.Object.erase("weather_time");Options["climate"]=3;
        const FString Other=FPaths::ConvertRelativePathToFull(Dir/TEXT("LegacyOptions"));
        const RubyVault::Store TestOptions{std::wstring(*Other),{}};
        FRubyCabinet Legacy;
        if (!Files.Commit(3,Old.Data) || !TestOptions.Commit(-1,OldSettings.Data) || !Legacy.Open(Other) ||
            Legacy.Settings.WeatherMode!=W::Follow || Legacy.Settings.WeatherTime!=0. || Legacy.Settings.Climate!=3 ||
            W::Sky(Legacy.Settings.Climate,Legacy.Settings.WeatherMode,Legacy.Settings.WeatherTime)!=W::Flurries)
        {Fail(TEXT("legacy preferences"));return;}
        J.Cabinet.Refresh();
        if (!J.Cabinet.Present(3) || J.Cabinet.Heading[3].Climate!=4 ||
            J.Cabinet.Heading[3].WeatherMode!=W::Follow || J.Cabinet.Heading[3].WeatherTime!=0.)
        {Fail(TEXT("legacy slot heading"));return;}
        J.Enter(3);
        if (J.Mode!=Mode::Loading || P.Climate!=4 || P.WeatherMode!=W::Follow || P.WeatherTime!=0.)
        {Fail(TEXT("legacy slot read"));return;}
        Move(21,TEXT("v7 shape, settings winter and saved rain"));return;
    }
    case 21:
        if (Wait<Settle) return;
        if (!Stable() || MeasureAir().Rain<.99f || MeasureAir().Wet<.99f) {Fail(TEXT("legacy rain appearance"));return;}
        J.Map(45);
        if (!J.Atlas.HandleKey(EKeys::T) || J.Mode!=Mode::Loading) {Fail(TEXT("go indoors in rain"));return;}
        Move(22,TEXT("rain entering Daiyu's bedroom"));return;
    case 22:
        if (Wait<1.75) return;
        if (!J.bInside || !J.Know(45) || !Stable() || MeasureAir().Rain<.99f || MeasureAir().Visible<1)
        {Fail(TEXT("rain shelter"));return;}
        Photo(TEXT("11-indoor-rain"),23);return;
    case 23:
        if (!Choose(W::Flurries)) {Fail(TEXT("indoor snow selection"));return;}
        Move(24,TEXT("change to snow indoors"));return;
    case 24:
        if (Wait<Settle) return;
        if (!J.bInside || !Stable() || MeasureAir().Snow<.99f || MeasureAir().Frost<.99f || MeasureAir().Visible<1)
        {Fail(TEXT("snow shelter"));return;}
        Photo(TEXT("12-indoor-snow"),25);return;
    default:
        Finish(true,TEXT("Y zh/en / 1-8 and numpad / six fixed-view presets / 15 frame differences / blend / dynamic rain and drying / map, photo and menu pause / save and reload / pre-weather settings and slot / indoor rain and snow, zero covered centres"));
        return;
    }
}
