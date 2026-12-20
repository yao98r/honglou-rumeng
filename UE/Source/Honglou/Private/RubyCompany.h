#pragma once
#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
class AActor;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMediaPlayer;
class UMediaTexture;
class UMediaSoundComponent;
class UAudioComponent;
class USoundWaveProcedural;
struct FRubyJourney;

// A soft back-facing silhouette and a film projector. The garden has no character meshes.
struct FRubyCompany
{
    TStrongObjectPtr<AActor> Holder;
    UStaticMeshComponent* Veil=nullptr;
    UMaterialInstanceDynamic* Silk=nullptr;
    double Stride=0.,Walking=0.,ScreenX=0.,ScreenY=.61,Body=.47;
    TStrongObjectPtr<UMediaPlayer> Player;
    TStrongObjectPtr<UMediaTexture> Texture;
    UMediaSoundComponent* Voice=nullptr;
    // Optional effects are mixed independently of the spoken track. Offsets count mono samples at 24 kHz.
    struct FVoiceCue
    {
        FString Unit;
        int32 Actor=0,Start=0,Count=0;
        bool IsReader() const {return Actor==0 || Actor==76;}
    };
    struct FPictureTiming
    {
        int32 Frames=0,FirstSample=-1;
        TArray<FVoiceCue> Speech;
    };
    struct FAudioTake
    {
        FVoiceCue Cue;
        TArray<uint8> Wave;
        bool bPlayed=false;
    };
    UAudioComponent* ReaderChannel=nullptr;
    UAudioComponent* CastChannel=nullptr;
    TArray<FAudioTake> Speech;
    int32 Speaking=INDEX_NONE;
    int32 ResyncCount=0;
    bool bMediaSound=false;
    bool PrepareSpeech();
    void PlaySpeech(double Seconds);
    void RemoveSpeech();
    void ChangeVoice();
    void StopLine();
    double SpeechGain(bool Reader) const;
    TMap<FString,FPictureTiming> Programme;
    UAudioComponent* Effect=nullptr;
    TArray<uint8> EffectPCM;
    int32 EffectFirstSample=-1;
    bool bEffectStarted=false;
    void ReadProgramme();
    void PrepareEffect();
    void ProjectEffect(double CurrentTime);
    void RemoveEffect();
    double Fraction() const;
    FSlateBrush Picture;
    FString Current;
    int32 Preview=0;
    double Time=0.,Waiting=0.,Stall=0.,LastPTS=-1.;
    bool bVisible=false,bPaused=false,bReady=false,bError=false,bLoop=false;
    FRubyJourney& J;
    explicit FRubyCompany(FRubyJourney& In);
    ~FRubyCompany();
    bool Begin();
    void Show(bool Value);
    void Walk(float Dt);
    void Advance(float Dt);
    void Freeze();
    void Close();
    void Pause();
    void Restart();
    bool Open(const FString& Relative,bool Repeat);
    bool Project(float Dt);
    const FSlateBrush* Screen() const;
    void Select(int32 Person);
};

