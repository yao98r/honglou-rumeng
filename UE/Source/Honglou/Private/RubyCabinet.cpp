#include "RubyCabinet.h"
#include "RubyWeather.h"

#include "RubyCabinetCodec.h"
#include "HAL/PlatformMisc.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"

namespace RubyProfile
{
    using RubyVault::Json;
    using RubyVault::Kind;
    using RubyVault::Text;

    static Text UTF(const FString& S)
    {
        return Text(TCHAR_TO_UTF8(*S));
    }

    static FString String(const Json& V)
    {
        return FString(UTF8_TO_TCHAR(V.String.c_str()));
    }

    static RubyVault::Store Files(const FString& Main, const FString& Legacy)
    {
        return {std::wstring(*Main),std::wstring(*Legacy)};
    }

    static Json Preferences(const FRubyPreferences& P)
    {
        Json V=RubyVault::Object();
        V["master"]=P.Master;V["music"]=P.Music;V["ambient"]=P.Ambient;V["fx"]=P.FX;
        V["narration"]=P.Narration;V["dialogue"]=P.Dialogue;
        V["quality"]=P.Quality;V["fov"]=P.Fov;V["sensitivity"]=P.Sensitivity;V["reverse"]=P.bReverse;V["auto_camera"]=P.bAssistCamera;
        V["first_person"]=P.bFirstPerson;
        V["sway"]=P.Sway;V["guide"]=P.bGuide;V["hud"]=P.bHud;V["minimap"]=P.bMinimap;
        V["subtitles"]=P.bSubtitles;V["hour"]=P.Hour;V["climate"]=P.Climate;V["fullscreen"]=P.bFullscreen;
        V["scale"]=P.Scale;V["photo"]=P.bPhoto;V["manual"]=P.bManual;V["cap"]=P.Cap;
        V["ambient_clock"]=P.bAmbientClock;
        V["weather_mode"]=P.WeatherMode;
        V["weather_time"]=RubyWeather::Wrap(P.WeatherTime);
        V["english"]=P.bEnglish;V["english_subtitles"]=P.bEnglishSubs;
        V["book_language"]=P.BookLanguage;
        return V;
    }

    static FRubyPreferences Clean(const Json& V)
    {
        FRubyPreferences P;
        P.Master=std::clamp(V.Num("master",P.Master),0.,1.);
        P.Music=std::clamp(V.Num("music",P.Music),0.,1.);
        P.Ambient=std::clamp(V.Num("ambient",P.Ambient),0.,1.);
        P.FX=std::clamp(V.Num("fx",P.FX),0.,1.);
        P.Narration=std::clamp(V.Num("narration",P.Narration),0.,1.);
        P.Dialogue=std::clamp(V.Num("dialogue",P.Dialogue),0.,1.);
        P.Fov=std::clamp(V.Num("fov",P.Fov),48.,90.);
        P.Sensitivity=std::clamp(V.Num("sensitivity",P.Sensitivity),.08,1.);
        P.Scale=std::clamp(V.Num("scale",P.Scale),.85,1.22);
        P.Sway=std::clamp(V.Num("sway",P.Sway),0.,1.);
        P.Quality=V.Int("quality",0,3,P.Quality);
        P.Hour=V.Int("hour",0,3,P.Hour);
        P.Climate=V.Int("climate",0,4,P.Climate);
        P.WeatherMode=V.Int("weather_mode",0,RubyWeather::Variable,RubyWeather::Follow);
        P.WeatherTime=RubyWeather::Wrap(V.Num("weather_time",0.));
        P.Cap=V.Int("cap",0,3,P.Cap);
        P.bReverse=V.Bool("reverse",P.bReverse);
        P.bAssistCamera=V.Bool("auto_camera",P.bAssistCamera);
        P.bFirstPerson=V.Bool("first_person",P.bFirstPerson);
        P.bGuide=V.Bool("guide",P.bGuide);
        P.bEnglish=V.Bool("english",false);
        P.bEnglishSubs=V.Bool("english_subtitles",P.bEnglish);
        // Legacy english_audio is deliberately ignored. Audio stays in Mandarin.
        P.BookLanguage=V.Int("book_language",0,2,P.bEnglish?1:0);
        P.bHud=V.Bool("hud",P.bHud);
        P.bMinimap=V.Bool("minimap",P.bMinimap);
        P.bSubtitles=V.Bool("subtitles",P.bSubtitles);
        P.bFullscreen=V.Bool("fullscreen",P.bFullscreen);
        P.bPhoto=V.Bool("photo",P.bPhoto);
        P.bManual=V.Bool("manual",P.bManual);
        P.bAmbientClock=V.Bool("ambient_clock",P.bAmbientClock);
        return P;
    }

    static Json Record(const FRubyEntry& E)
    {
        auto V=RubyVault::Object();
        V["type"]="walk";V["v"]=RubyVault::Format;
        if(E.Route>=0)
        {
            V["route"]=E.Route;V["beat"]=UTF(E.Beat);V["actor"]=E.Actor;V["phase"]=E.Phase;
            V["third_person"]=E.bOverShoulder;
        }
        V["version"]=UTF(E.Version);V["world"]=UTF(E.World);V["edition"]=UTF(E.Edition);
        V["date"]=UTF(FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")));
        const auto Utc=FDateTime::UtcNow();
        V["stamp"]=double(Utc.ToUnixTimestamp())+double(Utc.GetMillisecond())*.001;
        V["name"]=UTF(E.Name);V["district"]=UTF(E.District);
        auto& Eye=V["eye"];
        Eye.Add(E.At.X);Eye.Add(E.At.Z);Eye.Add(E.At.Level);Eye.Add(E.Yaw);Eye.Add(E.Pitch);
        if(E.bHasHeight)Eye.Add(E.Height);
        V["seat"]=RubyVault::Array();
        if(E.Seat.Num()==5)for(double Value:E.Seat)V["seat"].Add(Value);
        V["doors"]=RubyVault::Object();
        for(const auto& Pair:E.Doors)V["doors"][UTF(Pair.Key)]=Pair.Value;
        V["visited"]=RubyVault::Array();
        for(const FString& Key:E.Visited)V["visited"].Add(UTF(Key));
        V["mark"]=RubyVault::Object();
        if(E.bHasMark)
        {
            auto& Mark=V["mark"];
            Mark["key"]=UTF(E.MarkKey);Mark["x"]=E.Mark.X;Mark["z"]=E.Mark.Z;Mark["level"]=E.Mark.Level;
        }
        V["marker"]=UTF(E.Marker);
        V["km"]=std::max(E.Km,0.);V["guide"]=E.bGuide;
        V["tour"]=RubyVault::Array();
        for(const FString& Key:E.Tour)V["tour"].Add(UTF(Key));
        V["tour_name"]=UTF(E.TourName);
        V["hour"]=std::clamp(E.Hour,0,3);
        V["climate"]=std::clamp(E.Climate,0,4);
        V["ambient_clock"]=E.bAmbientClock;
        V["weather_mode"]=E.WeatherMode;
        V["weather_time"]=RubyWeather::Wrap(E.WeatherTime);
        return V;
    }

    static FRubyEntry Unwrap(const Json& V)
    {
        FRubyEntry E;
        E.Schema=V.Int("v",1,RubyVault::Format,RubyVault::Format);
        E.Name=String(V.Get("name"));E.District=String(V.Get("district"));
        E.Date=String(V.Get("date"));E.Stamp=V.Num("stamp");
        E.World=String(V.Get("world"));
        if(V.Has("route"))
        {
            E.Route=V.Int("route",-1,17,-1);E.Actor=V.Int("actor",0,17,0);E.Phase=V.Int("phase",0,2,0);
            E.Beat=String(V.Get("beat"));E.bOverShoulder=V.Bool("third_person");
        }
        if(V.Has("version"))E.Version=String(V.Get("version"));
        if(V.Has("edition"))E.Edition=String(V.Get("edition"));
        const auto& Eye=V.Get("eye").List;
        E.At={Eye[0].Number,Eye[1].Number,int(std::clamp(Eye[2].Number,-1.,2.))};
        E.Yaw=Eye[3].Number;E.Pitch=Eye[4].Number;
        E.bHasHeight=Eye.size()>5;
        if(E.bHasHeight)E.Height=Eye[5].Number;
        const auto& Seat=V.Get("seat");
        if(Seat.List.size()==5 && RubyVault::Numbers(Seat,5))
            for(const auto& N:Seat.List)E.Seat.Add(N.Number);
        for(const auto& KV:V.Get("doors").Object)
            if(KV.second.Tag==Kind::Truth)E.Doors.Add(UTF8_TO_TCHAR(KV.first.c_str()),KV.second.Truth);
        for(const auto& S:V.Get("visited").List)if(S.Tag==Kind::String)E.Visited.Add(String(S));

        const auto& Mark=V.Get("mark");
        E.bHasMark=Mark.Get("key").Tag==Kind::String &&
            (!Mark.Get("key").String.empty() || (Mark.Has("x") && Mark.Has("z") && Mark.Has("level")));
        if(E.bHasMark)
        {
            E.MarkKey=String(Mark.Get("key"));
            E.Mark={Mark.Num("x"),Mark.Num("z"),Mark.Int("level",0,1,0)};
        }
        E.Marker=String(V.Get("marker"));
        E.Km=std::max(0.,V.Num("km"));
        E.bGuide=V.Bool("guide",true);
        for(const auto& S:V.Get("tour").List)if(S.Tag==Kind::String)E.Tour.Add(String(S));
        E.TourName=String(V.Get("tour_name"));
        E.Hour=V.Int("hour",0,3,1);E.Climate=V.Int("climate",0,4,0);
        E.bAmbientClock=V.Bool("ambient_clock");
        E.WeatherMode=V.Int("weather_mode",0,RubyWeather::Variable,RubyWeather::Follow);
        E.WeatherTime=RubyWeather::Wrap(V.Num("weather_time",0.));
        return E;
    }
}

void FRubyPreferences::Clamp()
{
    *this=RubyProfile::Clean(RubyProfile::Preferences(*this));
}

bool FRubyCabinet::Open(const FString& OverrideFolder,const FString& LegacyOverride)
{
    Issue.Reset();
    bUsedBackup=bUsedTemporary=bLegacy=false;
    const FString AppData=FPlatformMisc::GetEnvironmentVariable(TEXT("APPDATA"));
    FString OldDefault;
    if(!AppData.IsEmpty())OldDefault=FPaths::Combine(AppData,TEXT("HonglouGarden"));
    Folder=OverrideFolder.IsEmpty()?FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("HonglouGarden")):OverrideFolder;
    Folder=FPaths::ConvertRelativePathToFull(Folder);
    LegacyFolder=LegacyOverride;
    if(OverrideFolder.IsEmpty() && LegacyFolder.IsEmpty())LegacyFolder=OldDefault;
    if(!LegacyFolder.IsEmpty())LegacyFolder=FPaths::ConvertRelativePathToFull(LegacyFolder);
    Root=Folder;
    LegacyRoot=LegacyFolder;
    const auto Files=RubyProfile::Files(Root,LegacyRoot);
    bReadOnly=(!OldDefault.IsEmpty() && FPaths::IsSamePath(Folder,OldDefault)) ||
              (!LegacyRoot.IsEmpty() && FPaths::IsSamePath(Folder,LegacyRoot)) || !Files.Prepare();
    const auto Data=Files.Load(-1);
    bFirst=!Data.Found;
    Settings=RubyProfile::Clean(Data.Data.Get("options"));
    bBaseReadOnly=bReadOnly;Route=INDEX_NONE;
    Refresh();
    if(bReadOnly)Issue=TEXT("無法寫入遊園記錄，仍可讀取原有存檔。");
    return !bReadOnly;
}

bool FRubyCabinet::UseBook(int32 NewBook)
{
    if(NewBook<INDEX_NONE || NewBook>17) return false;
    Route=NewBook;
    Root=NewBook<0 ? Folder : FPaths::Combine(Folder,TEXT("Tale"),FString::Printf(TEXT("%02d"),NewBook));
    LegacyRoot=NewBook<0 ? LegacyFolder : FString();
    Issue.Reset();
    bUsedBackup=bLegacy=bUsedTemporary=false;
    bReadOnly=bBaseReadOnly || !RubyProfile::Files(Root,LegacyRoot).Prepare();
    Refresh();
    if(bReadOnly)Issue=TEXT("此存卷資料夾無法寫入，仍可讀取舊卷。");
    return !bReadOnly;
}

void FRubyCabinet::Update(int32 Slot)
{
    if(Slot<0 || Slot>3)return;
    auto& H=Heading[Slot];
    H=FRubyHeading{};
    const auto R=RubyProfile::Files(Root,LegacyRoot).Load(Slot);
    H.bDamaged=R.Damaged;
    if(!R.Found)return;
    H.bPresent=true;H.bBackup=R.Backup;H.bLegacy=R.Legacy;H.bTemporary=R.Temporary;
    H.Name=RubyProfile::String(R.Data.Get("name"));
    H.District=RubyProfile::String(R.Data.Get("district"));
    H.Date=RubyProfile::String(R.Data.Get("date")).Left(16);
    H.Stamp=R.Data.Num("stamp");
    H.Km=std::max(0.,R.Data.Num("km"));
    H.Level=int32(std::clamp(R.Data.Get("eye").List[2].Number,0.,1.));
    H.Hour=R.Data.Int("hour",0,3,1);H.Climate=R.Data.Int("climate",0,4,0);
    H.WeatherMode=R.Data.Int("weather_mode",0,RubyWeather::Variable,RubyWeather::Follow);
    H.WeatherTime=RubyWeather::Wrap(R.Data.Num("weather_time",0.));
}
void FRubyCabinet::Refresh()
{
    for(int32 Slot=0;Slot<4;++Slot)Update(Slot);
}
bool FRubyCabinet::Present(int32 Slot) const
{
    return Slot>=0 && Slot<4 && Heading[Slot].bPresent;
}
int32 FRubyCabinet::Newest() const
{
    int32 NewestSlot=-1;
    for(int32 Slot=0;Slot<4;++Slot)
        if(Present(Slot) && (NewestSlot<0 || Heading[Slot].Stamp>Heading[NewestSlot].Stamp))NewestSlot=Slot;
    return NewestSlot;
}
bool FRubyCabinet::SaveSettings()
{
    Issue.Reset();
    Settings.Clamp();
    auto V=RubyVault::Object();
    V["type"]="settings";V["v"]=RubyVault::Format;V["options"]=RubyProfile::Preferences(Settings);
    if(bBaseReadOnly || !RubyProfile::Files(Folder,LegacyFolder).Commit(-1,V))
    {
        Issue=TEXT("偏好設定未能寫入，請檢查可用空間和資料夾權限。");
        return false;
    }
    bFirst=false;
    return true;
}
bool FRubyCabinet::Write(int32 Slot,const FRubyEntry& Entry)
{
    Issue.Reset();
    if(Slot<0 || Slot>3){Issue=TEXT("沒有這一卷記錄。");return false;}
    if(Route!=Entry.Route || (Route>=0 && Entry.Beat.IsEmpty()))
    {Issue=TEXT("此卷與目前的模式不同，已保留原卷。");return false;}
    if(Entry.At.Level<0 || Entry.At.Level>1 ||
       !std::isfinite(Entry.At.X) || !std::isfinite(Entry.At.Z) ||
       std::abs(Entry.At.X)>10000. || std::abs(Entry.At.Z)>10000.)
    {
        Issue=TEXT("暫時找不到安全的落腳處，請走到路面再存檔。");
        return false;
    }
    if(bReadOnly || !RubyProfile::Files(Root,LegacyRoot).Commit(Slot,RubyProfile::Record(Entry)))
    {
        Issue=TEXT("記錄未能寫入，請檢查可用空間和資料夾權限。");
        return false;
    }
    Update(Slot);
    return true;
}
bool FRubyCabinet::Read(int32 Slot,FRubyEntry& Entry)
{
    Issue.Reset();
    bUsedBackup=bUsedTemporary=bLegacy=false;
    if(Slot<0 || Slot>3){Issue=TEXT("沒有這一卷記錄。");return false;}
    const auto R=RubyProfile::Files(Root,LegacyRoot).Load(Slot);
    if(!R.Found)
    {
        Issue=R.Damaged?TEXT("這一卷記錄與備援均無法通過驗證。"):TEXT("尚無這一卷記錄。");
        return false;
    }
    Entry=RubyProfile::Unwrap(R.Data);
    if(Route!=Entry.Route) { Issue=TEXT("此卷不屬於目前的路線。");return false; }
    bUsedBackup=R.Backup;bUsedTemporary=R.Temporary;bLegacy=R.Legacy;
    return true;
}
