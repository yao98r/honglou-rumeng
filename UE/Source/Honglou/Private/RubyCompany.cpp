#include "RubyCompany.h"
#include "RubyJourney.h"
#include "HonglouGameMode.h"
#include "RubyDoors.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWaveProcedural.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
FRubyCompany::FRubyCompany(FRubyJourney& In):J(In){}
FRubyCompany::~FRubyCompany()
{
    Close();
    if(Texture.IsValid())Texture->SetMediaPlayer(nullptr);
    Picture.SetResourceObject(nullptr);
    if(IsValid(Holder.Get()) && !Holder->IsActorBeingDestroyed())Holder->Destroy();
}
bool FRubyCompany::Begin()
{
    UWorld* W=J.PC.GetWorld();
    if(!W)return false;
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Holder.Reset(W->SpawnActor<AActor>(AActor::StaticClass(),FTransform::Identity,Params));
    if(!Holder.IsValid())return false;
    auto* Pivot=NewObject<USceneComponent>(Holder.Get(),NAME_None,RF_Transient);
    Pivot->SetMobility(EComponentMobility::Movable);
    Holder->SetRootComponent(Pivot);
    Pivot->RegisterComponent();
    // Keep the existing material package path compatible with editor and cooked asset lists.
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Honglou/Materials/M_RubyMote.M_RubyMote"));
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(!Plane || !Material)return false;
    Veil=NewObject<UStaticMeshComponent>(Holder.Get(),NAME_None,RF_Transient);
    Veil->SetMobility(EComponentMobility::Movable);
    Veil->SetupAttachment(Pivot);
    Veil->SetCanEverAffectNavigation(false);
    Veil->SetGenerateOverlapEvents(false);
    Veil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Veil->SetCastShadow(false);
    Veil->SetVisibility(false);
    Veil->SetStaticMesh(Plane);
    Silk=UMaterialInstanceDynamic::Create(Material,Holder.Get());
    Veil->SetTranslucentSortPriority(4);
    Veil->SetMaterial(0,Silk);
    Veil->RegisterComponent();
    Player.Reset(NewObject<UMediaPlayer>(GetTransientPackage(),NAME_None,RF_Transient));
    Player->PlayOnOpen=true;
    Texture.Reset(NewObject<UMediaTexture>(GetTransientPackage(),NAME_None,RF_Transient));
    Texture->AutoClear=true;
    Texture->ClearColor=FLinearColor::Black;
    Texture->NewStyleOutput=true;
    Texture->SetMediaPlayer(Player.Get());
    Texture->UpdateResource();
    Picture.SetResourceObject(Texture.Get());
    Picture.DrawAs=ESlateBrushDrawType::Image;
    Picture.ImageSize=FVector2f(1280,720);
    Voice=NewObject<UMediaSoundComponent>(Holder.Get(),NAME_None,RF_Transient);
    Voice->SetupAttachment(Pivot);
    Voice->SetAutoActivate(false);
    Voice->bAllowSpatialization=false;
    Voice->SetMediaPlayer(Player.Get());
    Voice->RegisterComponent();
    Effect=NewObject<UAudioComponent>(Holder.Get(),NAME_None,RF_Transient);
    Effect->SetupAttachment(Pivot);
    Effect->SetAutoActivate(false);
    Effect->bAutoDestroy=false;
    Effect->bAllowSpatialization=false;
    Effect->bIsUISound=true;
    Effect->RegisterComponent();
    auto CreateSpeechChannel=[&]() -> UAudioComponent*
    {
        auto* Part=NewObject<UAudioComponent>(Holder.Get(),NAME_None,RF_Transient);
        Part->SetupAttachment(Pivot);
        Part->SetAutoActivate(false);
        Part->bCanPlayMultipleInstances=false;
        Part->bAutoDestroy=false;
        Part->bAllowSpatialization=false;
        Part->bIsUISound=true;
        Part->RegisterComponent();
        return Part;
    };
    ReaderChannel=CreateSpeechChannel();
    CastChannel=CreateSpeechChannel();
    ReadProgramme();
    return true;
}
void FRubyCompany::Show(bool Value)
{
    if(Value==bVisible)return;
    bVisible=Value;
    if(Veil)Veil->SetVisibility(Value);
}
void FRubyCompany::Walk(float Dt)
{
    Time+=FMath::Clamp(double(Dt),0.,.12);
    using Mode=FRubyJourney::EMode;
    const bool Visible=J.bStarted && J.Mode==Mode::Walk && !J.Pref.bFirstPerson && J.ChaseCm>49.
        && !J.bZoom && !J.PC.Doors->IsSeated();
    Show(Visible);
    if(!bVisible)return;
    const auto& P=J.Nav.State();
    const FVector Foot(-P.At.Z*100.,P.At.X*100.,J.Nav.Height(P.At)*100.);
    const FVector Cam=J.PC.Eye->GetActorLocation();
    const FVector Axis=J.PC.Eye->GetActorForwardVector();
    // One pace is accumulated from travelled metres. Looking around never starts a step.
    const double Moved=Dt>0.f?FMath::Clamp(double(P.Moved),0.,double(Dt)*8.):0.;
    const double Target=Dt>0.f?FMath::Clamp(Moved/(double(Dt)*1.76),0.,1.):0.;
    Walking=FMath::Lerp(Walking,Target,1.-FMath::Exp(-9.4*double(Dt)));
    Stride=FMath::Fmod(Stride+Moved*(P.Running?3.83:4.93),UE_DOUBLE_TWO_PI);
    const double Wave=Walking*FMath::Sin(Stride);
    const double Fall=Walking*FMath::Cos(Stride-.21);
    const double Breath=FMath::Sin(Time*1.51+.36)*.77+.23*FMath::Cos(Time*2.157);
    const double D=FMath::Max(32.,FVector::DotProduct(Foot+FVector(0.,0.,87.)-Cam,Axis));
    const FVector Up=J.PC.Eye->GetActorUpVector();
    const FVector Right=J.PC.Eye->GetActorRightVector();
    // J.Lens is the vertical field of view. The camera component already converts it
    // to horizontal. Project the heel to meet the path on the ground.
    const double Height=2.*D*FMath::Tan(FMath::DegreesToRadians(.5*J.Lens));
    const double Space=FMath::SmoothStep(46.,178.,J.ChaseCm);
    const double Size=.342+.146*Space;
    const double Stature=Height*Size;
    const double Heel=-FVector::DotProduct(Foot-Cam,Up)/Height;
    const double CentreY=FMath::Clamp(Heel-.464*Size,.059,.435-.48*Size);
    // Shorten and fade the projection in a doorway, clear of the inspection crosshair.
    const double Offset=FMath::Clamp(FVector::DotProduct(Foot-Cam,Right)/Height,-.172,.172);
    ScreenX=Offset;
    ScreenY=.5+CentreY;
    Body=Size;
    const FVector Centre=Cam+Axis*D-Up*(Height*CentreY)+Right*(Height*Offset+Stature*.0036*Wave);
    const FRotator Facing=FRotationMatrix::MakeFromZ(-Axis).Rotator();
    Veil->SetWorldTransform(FTransform(Facing,Centre,FVector(Stature*.0142)));
    auto Set=[this](const FName Name,const FVector& V)
    {
        Silk->SetVectorParameterValue(Name,FLinearColor(float(V.X),float(V.Y),float(V.Z)));
    };
    Set(TEXT("CardCentre"),Centre);
    Set(TEXT("CardRight"),Right/Stature);
    Set(TEXT("CardUp"),Up/Stature);
    Set(TEXT("Pace"),FVector(Wave,Fall,Breath));
    const FVector Daylight[]={FVector(.76,.76,.78),FVector(1.08,1.1,1.09),FVector(.88,.69,.53),FVector(.22,.33,.42)};
    Set(TEXT("Colour"),Daylight[FMath::Clamp(int32(J.Pref.Hour),0,3)]*(J.bInside?.69:1.));
    Silk->SetScalarParameterValue(TEXT("Presence"),float((.365+.428*Space)*FMath::SmoothStep(49.,132.,J.ChaseCm)));
}

void FRubyCompany::Close()
{
    RemoveEffect();
    RemoveSpeech();
    if(bMediaSound && IsValid(Voice))Voice->Stop();
    bMediaSound=false;
    if(Player.IsValid() && !Current.IsEmpty())Player->Close();
    Current.Reset();Preview=0;
    bReady=bPaused=bLoop=bError=false;
    Waiting=Stall=0.;LastPTS=-1.;
}
void FRubyCompany::Freeze(){Show(false);Close();}
bool FRubyCompany::Open(const FString& Relative,bool Repeat)
{
    Freeze();
    Current=Relative;
    const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies")/Relative);
    bLoop=Repeat;
    Player->SetLooping(Repeat);
    if(IFileManager::Get().FileSize(*Path)<2048 || !Player->OpenFile(Path))
    {
        UE_LOG(LogTemp,Warning,TEXT("HL_FILM_MISSING %s"),*Relative);
        bError=true;return false;
    }
    // The original-language audition has a reference soundtrack. Play the
    // requested narration and dialogue from the separate 24 kHz stems.
    bMediaSound=!PrepareSpeech();
    if(bMediaSound)
    {
        Voice->SetVolumeMultiplier(float(Repeat?.82*SpeechGain(false):J.Pref.Master));
        Voice->Start();
        if(!Repeat)UE_LOG(LogTemp,Warning,TEXT("HL_DUB_FALLBACK %s"),*Current);
    }
    if(!Repeat)PrepareEffect();
    UE_LOG(LogTemp,Display,TEXT("HL_FILM_OPEN %s loop=%d"),*Current,int(Repeat));
    return true;
}
void FRubyCompany::Pause()
{
    if(bError || !bReady || !Player.IsValid())return;
    if(bPaused){if(Player->Play())bPaused=false;}
    else if(Player->Pause()){bPaused=true;}
    if(bEffectStarted && Effect)Effect->SetPaused(bPaused);
    if(Speech.IsValidIndex(Speaking))
    {
        UAudioComponent* Part=Speech[Speaking].Cue.IsReader()?ReaderChannel:CastChannel;
        if(IsValid(Part))Part->SetPaused(bPaused);
    }
    Stall=0.;
}
void FRubyCompany::Restart()
{
    if(Current.IsEmpty())return;
    const FString Copy=Current;const int32 Id=Preview;
    Open(Copy,bLoop);Preview=Id;
}
const FSlateBrush* FRubyCompany::Screen() const
{
    return bReady && !bError && Texture.IsValid()? &Picture:nullptr;
}
bool FRubyCompany::Project(float Dt)
{
    if(Current.IsEmpty()||bError)return false;
    if(bMediaSound)Voice->UpdatePlayer();
    Waiting+=FMath::Min(.25,double(Dt));
    const auto Size=Player->GetVideoTrackDimensions(INDEX_NONE,INDEX_NONE);
    const double Pos=FMath::Max(0.,Player->GetTime().GetTotalSeconds());
    const double Len=Player->GetDuration().GetTotalSeconds();
    if(Len>.05 && Len<7200. && Size.X>1 && Size.Y>1 && (Pos>0. || Player->IsPlaying()))
    {
        if(!bReady)
        {
            bReady=true;
            UE_LOG(LogTemp,Display,TEXT("HL_FILM_READY %s %d x %d %.3f audio=%d %s"),*Current,Size.X,Size.Y,Len,
                Player->GetNumTracks(EMediaPlayerTrack::Audio),*Player->GetPlayerName().ToString());
        }
        if(!bLoop){J.FilmClock=Pos;J.FilmLength=Len;}
    }
    if(Player->HasError() || (!bReady && Waiting>10.))
    {
        bError=true;
        UE_LOG(LogTemp,Warning,TEXT("HL_FILM_ERROR %s wait=%.1f"),*Current,Waiting);return false;
    }
    if(!bReady || bPaused)return true;
    if(bLoop && LastPTS>.3 && Pos+.36<LastPTS) {StopLine();ResyncCount=0;}
    PlaySpeech(Pos);
    if(!bLoop && !EffectPCM.IsEmpty())ProjectEffect(Pos);
    if(Pos>0. && FMath::Abs(Pos-LastPTS)<.00002)Stall+=FMath::Min(double(Dt),.2);
    else Stall=0.;
    const bool End=(Len>.2 && Pos>=Len-.028) || (LastPTS>.3 && Pos+.36<LastPTS) ||
       (!Player->IsPlaying() && Waiting>.57 && LastPTS>.14 && !Player->IsPreparing());
    LastPTS=Pos;
    if(End && !bLoop)return false;
    if(Stall>4.){bError=true;UE_LOG(LogTemp,Warning,TEXT("HL_FILM_STALL %s at %.2f"),*Current,Pos);return false;}
    return true;
}
void FRubyCompany::Select(int32 Person)
{
    if(Preview==Person && !Current.IsEmpty())return;
    Open(FString::Printf(TEXT("Cast/P%02d.mp4"),Person),true);
    Preview=Person;
}
void FRubyCompany::Advance(float Dt)
{
    Walk(Dt);
    const bool Audition=J.DramaUI() && J.Tale.Sheet==FRubyTale::ESheet::Cast && !J.Tale.Active();
    if(Audition){Select(J.Tale.Select);Project(Dt);}
    else if(!Current.IsEmpty())Close();
}
bool FRubyJourney::PrepareCast()
{
    Company=MakeShared<FRubyCompany>(*this);
    return Company->Begin();
}
void FRubyJourney::StopPose(){if(Company)Company->Freeze();}
void FRubyJourney::CastTick(float Dt){if(Company)Company->Advance(Dt);}


void FRubyCompany::ReadProgramme()
{
    FString Text;
    TSharedPtr<FJsonObject> Map;
    if (!FFileHelper::LoadFileToString(Text,*(J.DataDir/TEXT("ReelProgram.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Map) || !Map)
    {
        UE_LOG(LogTemp,Warning,TEXT("HL_SCORE missing index, using dialogue only"));
        return;
    }
    int32 Effects=0,Lines=0;
    for(const auto& Pair:Map->Values)
    {
        const auto& Entry=Pair.Value->AsArray();
        if(Entry.Num()!=2 && Entry.Num()!=3)continue;
        const int32 Count=int32(Entry[0]->AsNumber());
        const int32 Start=int32(Entry[1]->AsNumber());
        if(Count<1 || Count>14400 || Start<-1 || Start>=Count*1000)continue;
        FPictureTiming Info;
        Info.Frames=Count;Info.FirstSample=Start;
        if(Entry.Num()==3)
        {
            const auto& Rows=Entry[2]->AsArray();
            int32 StopSample=0;
            for(const auto& Row:Rows)
            {
                const auto& Parts=Row->AsArray();
                if(Parts.Num()!=4)break;
                FVoiceCue Cue;
                Cue.Unit=Parts[0]->AsString();Cue.Actor=int32(Parts[1]->AsNumber());
                Cue.Start=int32(Parts[2]->AsNumber());Cue.Count=int32(Parts[3]->AsNumber());
                bool IsSafe=Cue.Unit.Len()>=8 && Cue.Unit.Len()<=15;
                for(const TCHAR C:Cue.Unit)
                    IsSafe=IsSafe && ((C>='0' && C<='9') || C=='-' || C=='P' || C=='Q' || C=='N' || C=='F');
                if(!IsSafe || Cue.Actor<0 || Cue.Actor>128 || Cue.Start<StopSample || Cue.Count<1 ||
                    Cue.Count>Count*1000 || Cue.Start>Count*1000-Cue.Count)break;
                StopSample=Cue.Start+Cue.Count;
                Info.Speech.Add(MoveTemp(Cue));
            }
            if(Info.Speech.Num()!=Rows.Num() || (Rows.Num()!=1 && Rows.Num()!=3))Info.Speech.Reset();
            Lines+=Info.Speech.Num();
        }
        Programme.Add(FString(Pair.Key.Len(),GetData(Pair.Key)),MoveTemp(Info));
        if(Start>=0)++Effects;
    }
    UE_LOG(LogTemp,Display,TEXT("HL_SCORE indexed=%d effects=%d voices=%d"),Programme.Num(),Effects,Lines);
}
void FRubyCompany::PrepareEffect()
{
    const auto* Item=Programme.Find(Current);
    if(!Item || Item->FirstSample<0 || !Effect || !Current.EndsWith(TEXT(".mp4")))return;
    const FString Stem=Current.LeftChop(4).Replace(TEXT("/"),TEXT("-"));
    if(!FFileHelper::LoadFileToArray(EffectPCM,*(J.DataDir/TEXT("FilmSound")/(Stem+TEXT(".pcm")))) ||
        EffectPCM.IsEmpty() || EffectPCM.Num()%2!=0 || EffectPCM.Num()>Item->Frames*2000-Item->FirstSample*2)
    {
        EffectPCM.Reset();
        UE_LOG(LogTemp,Warning,TEXT("HL_SCORE invalid effect %s"),*Current);
        return;
    }
    EffectFirstSample=Item->FirstSample;
}
void FRubyCompany::ProjectEffect(double CurrentTime)
{
    const int32 N=FMath::FloorToInt(CurrentTime*24000.)-EffectFirstSample;
    if(bEffectStarted && N>=EffectPCM.Num()/2+4800){RemoveEffect();return;}
    if(N<0 || bEffectStarted || !IsValid(Effect))return;
    if(N>=EffectPCM.Num()/2){EffectPCM.Reset();return;}
    USoundWaveProcedural* Clip=NewObject<USoundWaveProcedural>(Holder.Get(),NAME_None,RF_Transient);
    Clip->SetSampleRate(24000);
    Clip->NumChannels=1;
    Clip->Duration=float(EffectPCM.Num()/2-N)/24000.f;
    Clip->bLooping=false;
    Clip->QueueAudio(EffectPCM.GetData()+N*2,EffectPCM.Num()-N*2);
    Effect->SetSound(Clip);
    Effect->SetVolumeMultiplier(float(J.Pref.FX*J.Pref.Master));
    Effect->Play();
    bEffectStarted=true;
    UE_LOG(LogTemp,Display,TEXT("HL_SCORE cue=%s at=%.3f length=%.3f"),*Current,CurrentTime,Clip->Duration);
}
void FRubyCompany::RemoveEffect()
{
    if(IsValid(Effect) && bEffectStarted)
    {
        Effect->Stop();
        Effect->SetSound(nullptr);
    }
    EffectPCM.Reset();EffectFirstSample=-1;bEffectStarted=false;
}
double FRubyCompany::Fraction() const
{
    const double Part=FMath::Clamp(J.FilmClock/FMath::Max(.01,J.FilmLength),0.,1.);
    if(!J.Tale.Active() || !J.Tale.Voice())return Part;
    const auto* Main=Programme.Find(J.RollName(false));
    const auto* Answer=Programme.Find(J.RollName(true));
    if(!Main || !Answer)return Part;
    const double Share=double(Main->Frames)/double(Main->Frames+Answer->Frames);
    return J.bBranch ? Share+(1.-Share)*Part : Share*Part;
}

// Original source files are never interpreted as executable content. A line must be a
// canonical mono PCM16 WAV, match the recorded length and fit inside the film's edit.
namespace RubyMediaVoice
{
    static uint32 ReadUInt(const uint8* At)
    {
        return uint32(At[0])|(uint32(At[1])<<8)|(uint32(At[2])<<16)|(uint32(At[3])<<24);
    }
    static bool Master(const TArray<uint8>& Bytes,int32 Count)
    {
        if(Bytes.Num()!=44+2*Count)return false;
        const uint8* B=Bytes.GetData();
        return FMemory::Memcmp(B,"RIFF",4)==0 && ReadUInt(B+4)==uint32(Bytes.Num()-8) &&
               FMemory::Memcmp(B+8,"WAVEfmt ",8)==0 && ReadUInt(B+16)==16 && ReadUInt(B+20)==65537 &&
               ReadUInt(B+24)==24000 && ReadUInt(B+28)==48000 && ReadUInt(B+32)==1048578 &&
               FMemory::Memcmp(B+36,"data",4)==0 && ReadUInt(B+40)==uint32(2*Count);
    }
}
double FRubyCompany::SpeechGain(bool Reader) const
{
    return FMath::Clamp(J.Pref.Master*(Reader?J.Pref.Narration:J.Pref.Dialogue),0.,1.);
}
bool FRubyCompany::PrepareSpeech()
{
    if(!IsValid(ReaderChannel) || !IsValid(CastChannel))return false;
    const FString Base=FPaths::ProjectContentDir();
    const FString Folder=Base/(J.Pref.bEnglishSpeech?TEXT("VoiceEN"):TEXT("VoiceBook"));
    if (bLoop)
    {
        if (!J.Pref.bEnglishSpeech) return false;
        const FString Key=FPaths::GetBaseFilename(Current);
        if (Key.Len()!=3 || Key[0]!=TCHAR('P')) return false;
        const int32 Id=FCString::Atoi(*Key.Mid(1));
        if (Id<1 || Id>17) return false;
        FAudioTake Intro;
        const FString File=Folder/TEXT("Cast")/(Key+TEXT(".wav"));
        if (!FFileHelper::LoadFileToArray(Intro.Wave,*File) || Intro.Wave.Num()<2460) return false;
        const int32 Count=(Intro.Wave.Num()-44)/2;
        if(!RubyMediaVoice::Master(Intro.Wave,Count))return false;
        Intro.Cue={Key,Id,6000,Count};
        Speech.Add(MoveTemp(Intro));
        if(J.bTesting)UE_LOG(LogTemp,Display,TEXT("HL_DUB_INTRO_EN %s"),*Key);
        return true;
    }
    const FPictureTiming* Timing=Programme.Find(Current);
    if(!Timing || Timing->Speech.IsEmpty())return false;
    TArray<FAudioTake> Loaded;
    Loaded.Reserve(Timing->Speech.Num());
    for(const FVoiceCue& Cue:Timing->Speech)
    {
        FAudioTake& Part=Loaded.AddDefaulted_GetRef();
        Part.Cue=Cue;
        const FString Group=Cue.IsReader()?TEXT("Narrator"):TEXT("Dialogue");
        const FString Path=Folder/Group/(TEXT("C")+Cue.Unit.Left(3))/(Cue.Unit+TEXT(".wav"));
        if(IFileManager::Get().FileSize(*Path)!=int64(Cue.Count)*2+44 ||
           !FFileHelper::LoadFileToArray(Part.Wave,*Path) || !RubyMediaVoice::Master(Part.Wave,Cue.Count))
        {
            UE_LOG(LogTemp,Warning,TEXT("HL_DUB_MISSING %s"),*Cue.Unit);
            return false;
        }
    }
    Speech=MoveTemp(Loaded);
    if(J.bTesting)UE_LOG(LogTemp,Display,TEXT("HL_DUB_LOADED %s independent=%d language=%s"),*Current,Speech.Num(),J.Pref.bEnglishSpeech?TEXT("en"):TEXT("zh"));
    return true;
}
void FRubyCompany::StopLine()
{
    if(Speech.IsValidIndex(Speaking))
    {
        auto* Part=Speech[Speaking].Cue.IsReader()?ReaderChannel:CastChannel;
        if(IsValid(Part))
        {
            Part->Stop();
            Part->SetSound(nullptr);
        }
    }
    Speaking=INDEX_NONE;
}
void FRubyCompany::RemoveSpeech()
{
    StopLine();
    Speech.Reset();
    ResyncCount=0;
}
void FRubyCompany::ChangeVoice()
{
    if(Current.IsEmpty() || !Player.IsValid() || !IsValid(Voice))return;
    if(bMediaSound) Voice->Stop();
    RemoveSpeech();
    bMediaSound=!PrepareSpeech();
    if(bMediaSound)
    {
        Voice->SetVolumeMultiplier(float(bLoop?.82*SpeechGain(false):J.Pref.Master));
        Voice->Start();
    }
    else if(bReady && !bPaused)PlaySpeech(Player->GetTime().GetTotalSeconds());
}
void FRubyCompany::PlaySpeech(double Seconds)
{
    if(Speech.IsEmpty() || bMediaSound || bPaused)return;
    const int32 Clock=FMath::FloorToInt(24000.*Seconds);
    int32 Next=INDEX_NONE;
    for(int32 I=0; I<Speech.Num(); ++I)
    {
        const FVoiceCue& Row=Speech[I].Cue;
        if(Clock>=Row.Start && Clock<Row.Start+Row.Count){Next=I;break;}
    }
    if(Next!=Speaking)StopLine();
    if(!Speech.IsValidIndex(Next))return;
    FAudioTake& Line=Speech[Next];
    const bool IsNarration=Line.Cue.IsReader();
    auto* Channel=IsNarration?ReaderChannel:CastChannel;
    const int32 Offset=Clock-Line.Cue.Start;
    const int32 Left=Line.Cue.Count-Offset;
    const float Level=float(SpeechGain(IsNarration));
    if(Speaking==Next)
    {
        // The source queue normally runs slightly ahead of the audible speakers.
        // A long render stall must not let a voice advance through a frozen picture.
        auto* Wave=Cast<USoundWaveProcedural>(Channel->GetSound());
        if(!Wave || Offset<8400 || Left<7200 || Level<=.001f)return;
        const int32 Lead=Left-Wave->GetAvailableAudioByteCount()/2;
        if(Lead<=11520 && Lead>=-7200)return;
        if(ResyncCount>=3)return;
        UE_LOG(LogTemp,Display,TEXT("HL_DUB_SYNC %s sample=%d gap=%d"),*Line.Cue.Unit,Offset,Lead);
        StopLine();
        ++ResyncCount;
    }
    Speaking=Next;
    Line.bPlayed=true;
    if(Left<120 || Level<=.001f)
    {
        if(J.bTesting)UE_LOG(LogTemp,Display,TEXT("HL_DUB_MUTED %s gain=%.3f"),*Line.Cue.Unit,double(Level));
        return;
    }
    USoundWaveProcedural* Wave=NewObject<USoundWaveProcedural>(Holder.Get(),NAME_None,RF_Transient);
    Wave->SetSampleRate(24000);Wave->NumChannels=1;
    Wave->Duration=float(Left)/24000.f;
    Wave->bLooping=false;
    Wave->QueueAudio(Line.Wave.GetData()+44+2*Offset,2*Left);
    Channel->SetSound(Wave);
    Channel->SetVolumeMultiplier(Level);
    Channel->Play();
    if(J.bTesting)UE_LOG(LogTemp,Display,TEXT("HL_DUB_PLAY %s narrator=%d sample=%d length=%d gain=%.3f"),*Line.Cue.Unit,int(IsNarration),Offset,Line.Cue.Count,double(Level));
}
