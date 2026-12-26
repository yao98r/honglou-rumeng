#pragma once

#include "CoreMinimal.h"
#include "RubyWalk.h"

// No actor, controller or world references. Coordinates remain in authored metres.
struct HONGLOU_API FRubyPreferences
{
    double Master=.83,Music=.66,Ambient=.9,FX=.86,Narration=1.,Dialogue=1.,Fov=68.,Sensitivity=.42,Sway=.58,Scale=1.;
    int32 Quality=1,Hour=1,Climate=0,Cap=1;
    int32 WeatherMode=0;
    double WeatherTime=0.;
    bool bAssistCamera=true;
    bool bFirstPerson=false;
    bool bEnglish=false,bEnglishSubs=false;
    int32 BookLanguage=0; // 0 original, 1 English, 2 paragraph pairs
    bool bReverse=false,bGuide=true,bHud=true,bMinimap=true,bSubtitles=true;
    bool bFullscreen=false,bPhoto=false,bManual=true,bAmbientClock=false;
    void Clamp();
};

struct HONGLOU_API FRubyEntry
{
    int32 Schema=2;
    // Negative is the original walking shelf. 0 is the complete narrative. 1..17 are personal routes.
    int32 Route=INDEX_NONE,Actor=0,Phase=0;
    FString Beat;
    bool bOverShoulder=false;
    FString Name,District,World,Marker,MarkKey,TourName,Date;
    FString Version=TEXT("1.0.0"),Edition=TEXT("程甲本・壹");
    HonglouWalk::Point At{0.,100.,0},Mark{};
    double Yaw=0.,Pitch=.095,Height=0.,Km=0.,Stamp=0.;
    int32 Hour=1,Climate=0;
    int32 WeatherMode=0;
    double WeatherTime=0.;
    bool bHasMark=false,bHasHeight=false,bGuide=true,bAmbientClock=false;
    TMap<FString,bool> Doors;
    TArray<FString> Visited,Tour;
    TArray<double> Seat; // [x,y,z,yaw before rest,pitch before rest], or empty
};

struct HONGLOU_API FRubyHeading
{
    FString Name,District,Date;
    double Stamp=0.,Km=0.;
    int32 Level=0,Hour=1,Climate=0;
    int32 WeatherMode=0;
    double WeatherTime=0.;
    bool bPresent=false,bDamaged=false,bBackup=false,bTemporary=false,bLegacy=false;
};

class HONGLOU_API FRubyCabinet
{
public:
    FRubyPreferences Settings;
    FRubyHeading Heading[4];
    FString Issue,Folder,LegacyFolder;
    bool bUsedBackup=false,bUsedTemporary=false,bLegacy=false,bReadOnly=true,bFirst=true;
    // A custom folder is isolated by default and never consults the real profile.
    bool Open(const FString& OverrideFolder=FString(),const FString& LegacyOverride=FString());
    int32 Route=INDEX_NONE;
    bool UseBook(int32 NewBook);
    void Refresh();
    int32 Newest() const;
    bool Present(int32 Slot) const;
    bool SaveSettings();
    bool Write(int32 Slot,const FRubyEntry& Entry);
    bool Read(int32 Slot,FRubyEntry& Entry);
private:
    void Update(int32 Slot);
    FString Root,LegacyRoot;
    bool bBaseReadOnly=true;
};
