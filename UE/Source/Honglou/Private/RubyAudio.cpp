#include "RubySeason.h"

#include "RubyAtmosphereState.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"

namespace RubySound
{
    static const TCHAR* Tracks[]={TEXT("guqin"),TEXT("wind"),TEXT("water"),TEXT("bamboo"),
        TEXT("birds"),TEXT("night"),TEXT("rain"),TEXT("hall")};
    static constexpr float TrackDb[]={-6,-12,-11,-13,-16,-13,-11,-14};
    static const TCHAR* OneShots[]={TEXT("door_open"),TEXT("door_close"),TEXT("page"),TEXT("mark"),
        TEXT("bell"),TEXT("discover"),TEXT("save")};
    static constexpr float EffectDb[]={-7,-7,-6,-6,-11,-11,-10};
    static const TCHAR* Ground[]={TEXT("soil"),TEXT("grass"),TEXT("stone"),TEXT("wood")};
    static constexpr int32 Foot[]={0,1,0,2,3,3,3,2,3};

    static float Amplitude(float Db) { return FMath::Pow(10.f,.05f*Db); }

    static UAudioComponent* Channel(ARubySeason* Owner)
    {
        UAudioComponent* C=RubyAir::New<UAudioComponent>(Owner);
        C->SetAutoActivate(false);
        C->bAllowSpatialization=false;
        C->bAutoDestroy=false;
        C->bStopWhenOwnerDestroyed=true;
        C->SetVolumeMultiplier(0.f);
        C->RegisterComponent();
        return C;
    }

    static void Index(const RubyAir::FValues& Rows,RubyAir::FSoundMap& Dest)
    {
        for (int32 I=0;I+1<Rows.Num();I+=2)
        {
            const FVector2D P(Rows[I]->AsNumber(),Rows[I+1]->AsNumber());
            Dest.FindOrAdd(RubyAir::Cell(P.X,P.Y,18.)).Add(P);
        }
    }

    static float Presence(const RubyAir::FSoundMap& Cells,const FVector2D& Ear)
    {
        const FIntPoint Home=RubyAir::Cell(Ear.X,Ear.Y,18.);
        double D=256.;
        for (int32 I=-1;I<=1;++I)
        for (int32 J=-1;J<=1;++J)
            if (const auto* Points=Cells.Find(Home+FIntPoint(I,J)))
                for (const FVector2D& P : *Points)
                    D=FMath::Min(D,(P-Ear).SizeSquared());
        return FMath::Clamp((16.f-FMath::Sqrt(float(D)))/12.f,0.f,1.f);
    }

    static void ApplyGains(FRubySeasonRuntime& S)
    {
        const float Volume=S.bMuted ? 0.f : S.Master;
        for (int32 I=0;I<8;++I)
        {
            const float Gain=Amplitude(TrackDb[I])*S.Gains[I]*Volume*(I==0 ? S.Music : S.Ambient);
            if (S.Loops[I]) S.Loops[I]->SetVolumeMultiplier(Gain);
        }
    }
}

void ARubySeason::SetupAudio(const FJsonObject& Garden)
{
    FRubySeasonRuntime& S=*State;
    const auto Read=[this,&S](const FString& Key)
    {
        const FString Path=FString::Printf(TEXT("/Game/Honglou/Audio/%s.%s"),*Key,*Key);
        USoundWave* W=LoadObject<USoundWave>(nullptr,*Path);
        Retain(W,Path);
        if (W) S.Waves.Add(Key,W);
        return W;
    };
    for (int32 I=0;I<8;++I)
    {
        USoundWave* W=Read(RubySound::Tracks[I]);
        if (!W) continue;
        UAudioComponent* C=RubySound::Channel(this);
        S.Loops[I]=C;
        C->SetSound(W);
        // Assets are looped with PlayWhenSilent by ruby_season_assets.py.
        // Use the source duration, not GetDuration()'s infinite loop sentinel.
        const float Seconds=W->Duration;
        C->Play(Seconds>0.f ? FMath::Fmod(float(13*I),Seconds) : 0.f);
    }
    for (const TCHAR* Name : RubySound::OneShots) Read(Name);
    for (const TCHAR* Kind : RubySound::Ground)
        for (int32 I=1;I<=3;++I)
            Read(FString::Printf(TEXT("foot_%s%d"),Kind,I));
    for (UAudioComponent*& C : S.Voices) C=RubySound::Channel(this);

    const TSharedPtr<FJsonObject>* Sites=nullptr;
    if (Garden.TryGetObjectField(TEXT("sound"),Sites) && Sites && Sites->IsValid())
    {
        RubySound::Index(RubyAir::Rows(**Sites,TEXT("bamboo")),S.Bamboo);
        RubySound::Index(RubyAir::Rows(**Sites,TEXT("water")),S.Water);
    }
    if (S.Bamboo.IsEmpty() || S.Water.IsEmpty()) Retain(nullptr,TEXT("garden.sound.bamboo/water"));
}

void ARubySeason::ConfigureSound(float Master, float Music, float Ambient, float FX)
{
    if (!State) return;
    FRubySeasonRuntime& S=*State;
    S.Master=FMath::Clamp(Master,0.f,1.f);
    S.Music=FMath::Clamp(Music,0.f,1.f);
    S.Ambient=FMath::Clamp(Ambient,0.f,1.f);
    S.FX=FMath::Clamp(FX,0.f,1.f);
    S.SoundWait=0.f;
    RubySound::ApplyGains(S);
    for (int32 I=0;I<11;++I)
        if (S.Voices[I] && S.Voices[I]->IsPlaying())
            S.Voices[I]->SetVolumeMultiplier(S.bMuted ? 0.f : S.VoiceBase[I]*S.Master*S.FX);
}

void ARubySeason::SetMuted(bool bMuted)
{
    if (!State || State->bMuted==bMuted) return;
    FRubySeasonRuntime& S=*State;
    S.bMuted=bMuted;
    if (bMuted) for (UAudioComponent* C : S.Voices) if (C) C->Stop();
    RubySound::ApplyGains(S);
}

void ARubySeason::TickAudio(float Dt)
{
    FRubySeasonRuntime& S=*State;
    S.SoundWait-=Dt;
    if (S.SoundWait<=0.f)
    {
        S.SoundWait=.26f;
        const FVector2D At(S.Eye.X,S.Eye.Z);
        const float Water=RubySound::Presence(S.Water,At);
        const float Bamboo=RubySound::Presence(S.Bamboo,At);
        const float Outside=(S.bIndoor ? .254f : 1.f)*(S.bMenu ? .47f : 1.f);
        S.Targets[0]=S.bMenu ? .84f : 1.f;
        S.Targets[1]=(.74f-.23f*S.Rain)*Outside*(1.f-.49f*FMath::Max(Water,Bamboo));
        S.Targets[2]=Water*Outside;
        S.Targets[3]=Bamboo*Outside*(1.f-Water*.49f);
        const float Wildlife=RubyWeather::Season(S.Season)==3 ? 0.f : Outside*(1.f-FMath::Max(S.Rain,S.Snow));
        S.Targets[4]=S.Hour!=3 ? .88f*Wildlife : 0.f;
        S.Targets[5]=S.Hour==3 ? .87f*Wildlife : 0.f;
        S.Targets[6]=S.Rain*(S.bIndoor ? .47f : .97f)*(S.bMenu ? .71f : 1.f);
        S.Targets[7]=S.bIndoor ? .87f : 0.f;
    }
    const float Mix=1.f-FMath::Exp(-1.63f*Dt);
    for (int32 I=0;I<8;++I) S.Gains[I]=FMath::Lerp(S.Gains[I],S.Targets[I],Mix);
    RubySound::ApplyGains(S);
}

void ARubySeason::PlayCue(const FString& Key, float Db, float Pitch)
{
    if (!State || State->bMuted || State->FX*State->Master<.001f) return;
    FRubySeasonRuntime& S=*State;
    USoundWave* Wave=S.Waves.FindRef(Key);
    if (!Wave || Wave->bLooping) return;
    float Base=-8.f;
    for (int32 I=0;I<7;++I)
        if (Key==RubySound::OneShots[I]) { Base=RubySound::EffectDb[I]; break; }
    const int32 Slot=S.Cursor;
    S.Cursor=(Slot+1)%11;
    S.VoiceBase[Slot]=RubySound::Amplitude(Base+Db);
    UAudioComponent* C=S.Voices[Slot];
    C->Stop();
    C->SetSound(Wave);
    C->SetVolumeMultiplier(S.VoiceBase[Slot]*S.Master*S.FX);
    C->SetPitchMultiplier(FMath::Clamp(Pitch,.25f,4.f));
    C->Play();
}

void ARubySeason::Stride(float DistanceCm, int32 FloorMode, bool bRunning)
{
    if (!State || DistanceCm<=0.f || !FMath::IsFinite(DistanceCm)) return;
    FRubySeasonRuntime& S=*State;
    S.Distance+=DistanceCm;
    const float Step=bRunning ? 83.3f : 69.7f;
    if (S.Distance<Step) return;
    S.Distance=FMath::Fmod(S.Distance,Step);
    S.PreviousStep=(S.PreviousStep+1+S.Steps.RandRange(0,1))%3;
    const TCHAR* Surface=RubySound::Ground[RubySound::Foot[FMath::Clamp(FloorMode,0,8)]];
    const FString Key=FString::Printf(TEXT("foot_%s%d"),Surface,S.PreviousStep+1);
    PlayCue(Key,((FloorMode==1 || FloorMode==2) ? -1.f : 0.f)+(bRunning ? .57f : -.87f),S.Steps.FRandRange(.97f,1.03f));
}
