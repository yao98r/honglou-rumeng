#include "HonglouVista.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "RubyWorld.h"
#include "RubyWalk.h"
#include "RubySeason.h"
#include "RubyDoors.h"
#include "Dom/JsonObject.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <cmath>
#endif

AHonglouVista::AHonglouVista()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ViewOrigin")));
    PrimaryActorTick.bCanEverTick=false;
#if WITH_EDITORONLY_DATA
    bIsEditorOnlyActor=true;
#endif
}

#if WITH_EDITOR
struct FRubyStudio
{
    TSharedPtr<FJsonObject> Garden;
    TWeakObjectPtr<ARubyWorld> Landscape;
    TWeakObjectPtr<ARubyDoors> Doors;
    TWeakObjectPtr<ARubySeason> Air;
    HonglouWalk::Navigator Nav;
    FVector Last=FVector(0.,0.,-1.e6);
    double Since=0.;
    int32 Quality=-1;
    bool bInside=false;
    template<typename T>
    static T* Make(UWorld* World,const TCHAR* Title)
    {
        FActorSpawnParameters P;
        P.ObjectFlags=RF_Transient|RF_DuplicateTransient|RF_TextExportTransient;
        P.bHideFromSceneOutliner=true;
        P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        T* A=World->SpawnActor<T>(P);
        if (A)
        {
            A->bIsEditorOnlyActor=true;
            A->SetActorLabel(Title,false);
        }
        return A;
    }
    bool Initialize(UWorld* World)
    {
        const auto Root=FPaths::ProjectContentDir()/TEXT("Honglou/Data");
        FString Data;
        TArray<uint8> Paths;
        if (!FFileHelper::LoadFileToString(Data,*(Root/TEXT("garden.json"))) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),Garden) || !Garden ||
            !FFileHelper::LoadFileToArray(Paths,*(Root/TEXT("paths.hb"))) ||
            !Nav.Load(Paths.GetData(),size_t(Paths.Num()),[](uint8* To,size_t Size,const uint8* From,size_t N)
                {return Size<MAX_int32 && N<MAX_int32 && FCompression::UncompressMemory(NAME_Zlib,To,int32(Size),From,int32(N));}) ||
            !Nav.Reset()) return false;
        Landscape=Make<ARubyWorld>(World,TEXT("宅園預覽"));
        Doors=Make<ARubyDoors>(World,TEXT("門窗預覽"));
        Air=Make<ARubySeason>(World,TEXT("時令預覽"));
        if (!Landscape.IsValid() || !Doors.IsValid() || !Air.IsValid() || !Landscape->Initialize(Garden)) return false;
        if (!Air->Initialize(Garden,Landscape->Models())) return false;
        Air->ConfigureSound(0.f,0.f,0.f,0.f);
        Air->SetMuted(true);
        const auto WeakAir=Air;
        Doors->OnWindow=[WeakAir](int32 Id,float A){if (WeakAir.IsValid()) WeakAir->SetWindow(Id,A);};
        return Doors->Initialize(Garden,Landscape->Models(),Nav);
    }
    void Release()
    {
        if (Doors.IsValid()) Doors->Destroy();
        if (Air.IsValid()) Air->Destroy();
        if (Landscape.IsValid()) Landscape->Destroy();
    }
    void Position(const FVector& X)
    {
        if (FVector::DistSquared(X,Last)<6500.) return;
        Last=X;
        const double East=X.Y*.01,South=-X.X*.01;
        double Best=1.e9;
        HonglouWalk::Point Target=Nav.State().At;
        for (int32 Level=0;Level<2;++Level)
        {
            if (const auto P=Nav.Nearest({East,South,Level},7.))
            {
                const double D=FMath::Abs(Nav.Height(*P)+1.619-X.Z*.01)+std::hypot(East-P->X,South-P->Z);
                if (D<Best) {Target=*P;Best=D;}
            }
        }
        if (Best<1.e6)
        {
            Nav.Reset(Target);
            Doors->Refresh(Nav,false);
        }
        bInside=false;
        for (const auto& R:Garden->GetArrayField(TEXT("rooms")))
        {
            const auto& Room=R->AsObject();
            const double DX=East-Room->GetNumberField(TEXT("x")),DZ=South-Room->GetNumberField(TEXT("z"));
            if (FMath::Abs(DX)>33. || FMath::Abs(DZ)>33.) continue;
            const double LocalZ=X.Z*.01-Room->GetNumberField(TEXT("h"));
            if (LocalZ<0. || LocalZ>Room->GetNumberField(TEXT("wall_h"))) continue;
            const double Yaw=Room->GetNumberField(TEXT("r")),C=std::cos(Yaw),S=std::sin(Yaw);
            if (FMath::Abs(DX*C-DZ*S)*2<Room->GetNumberField(TEXT("w")) &&
                FMath::Abs(DX*S+DZ*C)*2<Room->GetNumberField(TEXT("d")))
            {
                bInside=true;break;
            }
        }
    }
};

void AHonglouVista::Visit()
{
    bJump=true;
    bPreview=true;
    bBroken=false;
}

void AHonglouVista::RefreshPreview()
{
    ClearPreview();
    bBroken=false;
    bPreview=true;
}

bool AHonglouVista::TakeView(FVector& Position,FRotator& Rotation)
{
    if (!bJump || !Studio || !Studio->Garden) return false;
    bJump=false;
    const auto& Places=Studio->Garden->GetArrayField(TEXT("places"));
    const auto& Rooms=Studio->Garden->GetArrayField(TEXT("rooms"));
    const FString Label=Destination.TrimStartAndEnd();
    const int32 Number=Label.IsNumeric()?FCString::Atoi(*Label):INDEX_NONE;
    for (int32 I=0;I<Places.Num()+Rooms.Num();++I)
    {
        const bool bRoom=I>=Places.Num();
        const auto& Q=(bRoom?Rooms[I-Places.Num()]:Places[I])->AsObject();
        const FString S=Q->GetStringField(TEXT("name"));
        if (Number!=I && S!=Label && (!bRoom || Q->GetStringField(TEXT("building"))+TEXT("/")+S!=Label)) continue;
        double East=Q->GetNumberField(TEXT("x")),South=Q->GetNumberField(TEXT("z")),H=Q->GetNumberField(TEXT("h"));
        if (bRoom)
        {
            const auto& T=Q->GetArrayField(TEXT("target"));
            East=T[0]->AsNumber();H=T[1]->AsNumber();South=T[2]->AsNumber();
        }
        const double Heading=Q->GetNumberField(bRoom?TEXT("r"):TEXT("yaw"));
        Position=FVector(-100.*South,100.*East,100.*H+161.9);
        Rotation=FRotator(bRoom?-5.:.5,-FMath::RadiansToDegrees(Heading),0.);
        Report=FString::Printf(TEXT("%d　%s"),I,*S);
        return true;
    }
    Report=TEXT("找不到此地，請使用完整地名或索引。");
    return false;
}

void AHonglouVista::PreviewAt(FVector Position,float Dt)
{
    UWorld* World=GetWorld();
    if (!World || World->WorldType!=EWorldType::Editor || IsRunningCommandlet() || bBroken) return;
    if (!bPreview) {ClearPreview();return;}
    if (!Studio)
    {
        Studio=MakeShared<FRubyStudio>();
        if (!Studio->Initialize(World))
        {
            Report=TEXT("預覽缺件，請核對材質、網格與原文。");
            UE_LOG(LogTemp,Error,TEXT("HL_EDITOR_FAILED %s"),*Report);
            bBroken=true;
            ClearPreview();
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("HL_EDITOR_READY Honglou preview"));
    }
    auto& S=*Studio;
    if (!S.Air.IsValid() || !S.Landscape.IsValid() || !S.Doors.IsValid())
    {ClearPreview();return;}
    if (FMath::Abs(Position.Y)>73400. || Position.X< -76600. || Position.X>67000.) return;
    S.Air->SetQuality(PreviewQuality);
    S.Air->SetTime(Hour,Climate);
    if (S.Quality!=PreviewQuality){S.Quality=PreviewQuality;S.Doors->SetQuality(PreviewQuality);}
    S.Position(Position);
    S.Air->SetView(Position,S.bInside,true);
    S.Landscape->SetView(Position.Y*.01,-Position.X*.01,PreviewQuality);
    S.Landscape->Tick(Dt);
    S.Doors->Advance(S.Nav,Dt);
    S.Since+=Dt;
    if (S.Since>.1)
    {
        S.Air->Tick(float(S.Since));
        S.Since=0.;
    }
    if (!S.Landscape->IsValidWorld())
    {
        Report=S.Landscape->Error();
        bBroken=true;ClearPreview();
    }
}

void AHonglouVista::ClearPreview()
{
    if (Studio) Studio->Release();
    Studio.Reset();
}
void AHonglouVista::Destroyed()
{
    ClearPreview();
    Super::Destroyed();
}
#endif
