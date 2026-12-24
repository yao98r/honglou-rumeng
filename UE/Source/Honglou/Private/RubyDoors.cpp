#include "RubyDoors.h"

#include "RubyDoorsCore.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogRubyDoors,Log,All);

namespace RubyDoorView
{
    using FRows=TArray<TSharedPtr<FJsonValue>>;
    static const FRows* Rows(const FJsonObject& J,const TCHAR* Key)
    {
        const FRows* A=nullptr;
        return J.TryGetArrayField(Key,A) ? A : nullptr;
    }
    struct FVisual
    {
        UStaticMeshComponent* Leaves[2]={nullptr,nullptr};
        UStaticMeshComponent* Rods[2]={nullptr,nullptr};
        TArray<UStaticMeshComponent*> Mirrors;
        void Release()
        {
            for(UStaticMeshComponent* C:Mirrors) if(IsValid(C)) C->DestroyComponent();
            for(UStaticMeshComponent* C:Rods) if(IsValid(C)) C->DestroyComponent();
            for(UStaticMeshComponent* C:Leaves) if(IsValid(C)) C->DestroyComponent();
        }
    };
    static UStaticMeshComponent* Part(ARubyDoors* Actor,UStaticMesh* Mesh,
                                      USceneComponent* Parent=nullptr,UMaterialInterface* Material=nullptr)
    {
        if(!Mesh)return nullptr;
        UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Actor,NAME_None,RF_Transient);
        Actor->AddInstanceComponent(C);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Parent ? Parent : Actor->GetRootComponent());
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetStaticMesh(Mesh);
        C->SetCustomPrimitiveDataFloat(0,1.f);
        if(Material) {C->SetMaterial(0,Material);C->SetCastShadow(false);}
        C->RegisterComponent();
        return C;
    }
    static FVector UE(double X,double Y,double Z) {return FVector(-Z*100.,X*100.,Y*100.);}
    static void Position(UStaticMeshComponent* C,const RubyDoorSim::Opening& E,const RubyDoorSim::Leaf& P)
    {
        if(!C)return;
        C->SetVisibility(P.Visible,true);
        if(!P.Visible)return;
        const FQuat Root(FVector::UpVector,-E.R);
        const FQuat LeafYaw(FVector::UpVector,-P.Yaw);
        const FQuat LeafPitch(FVector::RightVector,-P.Pitch);
        const FVector Origin=UE(E.At.X,E.Y,E.At.Z);
        const FVector Offset=Root.RotateVector(UE(P.X,P.Y,P.Z));
        C->SetRelativeTransform(FTransform(Root*LeafYaw*LeafPitch,Origin+Offset,FVector(1.,P.Across,P.Vertical)));
    }
    // Thin, separate insets leave the frame, gold stiles and transverse rail
    // on the authored mesh intact. One panel above and one below on each face.
    static void Glass(ARubyDoors* Actor,FVisual& V,UStaticMesh* Box,UMaterialInterface* Material,
                      const RubyDoorSim::Opening& E)
    {
        if(!Material || !Box || !V.Mirrors.IsEmpty())return;
        const double H=E.H-.04;
        const double W=.49*E.W*.88-.024;
        const double Low=.51*H-.5*(H-.342)+.003;
        const double High=.51*H+.5*(H-.342)-.003;
        for(UStaticMeshComponent* Parent:V.Leaves)
        {
            if(!Parent)continue;
            for(int32 Side:{-1,1}) for(int32 Top=0;Top<2;++Top)
            {
                const double A=Top==1?.34*H+.064:Low;
                const double B=Top==1?High:.34*H-.064;
                if(B<=A || W<=0.)continue;
                auto* Pane=Part(Actor,Box,Parent,Material);
                Pane->SetRelativeLocation(UE(0.,(A+B)*.5,.0825*Side));
                Pane->SetRelativeScale3D(FVector(.002,W,B-A));
                V.Mirrors.Add(Pane);
            }
        }
    }
}

struct FRubyDoorsRuntime
{
    RubyDoorSim::Core Simulation;
    TArray<FString> Names,Keys,SeatNames;
    TMap<int32,RubyDoorView::FVisual> Visible;
    HonglouWalk::Point Focus{1.e6,1.e6,0};
    int32 Quality=1;
    bool bComplete=true;
};

ARubyDoors::ARubyDoors()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PassageOrigin")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    MirrorBox=Cube.Object;
}

bool ARubyDoors::Initialize(const TSharedPtr<FJsonObject>& Garden,const TMap<FString,UStaticMesh*>& Models,
                             HonglouWalk::Navigator& Nav)
{
    if(Runtime.IsValid())return Runtime->bComplete;
    if(!Garden.IsValid() || !GetWorld())return false;
    const auto* Doors=RubyDoorView::Rows(*Garden,TEXT("doors"));
    const auto* Windows=RubyDoorView::Rows(*Garden,TEXT("windows"));
    const auto* Sashes=RubyDoorView::Rows(*Garden,TEXT("sashes"));
    const auto* Seats=RubyDoorView::Rows(*Garden,TEXT("seats"));
    if(!Doors || !Windows || !Sashes || !Seats || Windows->Num()!=Sashes->Num())
    {
        UE_LOG(LogRubyDoors,Error,TEXT("Missing or inconsistent doors, windows, sashes or seats"));
        return false;
    }
    auto Staging=MakeShared<FRubyDoorsRuntime>();
    auto& Sim=Staging->Simulation;
    Sim.DoorCount=Doors->Num();
    Sim.Items.reserve(Doors->Num()+Windows->Num());
    Sim.Seats.reserve(Seats->Num());
    for(const auto& V:*Doors)
    {
        const auto D=V->AsObject();
        if(!D.IsValid())return false;
        RubyDoorSim::Opening E;
        const FString Kind=D->GetStringField(TEXT("kind"));
        using EType=RubyDoorSim::Type;
        E.Kind=Kind==TEXT("mirror") ? EType::Mirror : Kind==TEXT("gate") ? EType::Gate :
            Kind==TEXT("temple") ? EType::Temple : EType::Room;
        E.At={D->GetNumberField(TEXT("x")),D->GetNumberField(TEXT("z")),int(D->GetNumberField(TEXT("level")))};
        E.Y=D->GetNumberField(TEXT("y"));
        E.R=D->GetNumberField(TEXT("r"));
        E.W=D->GetNumberField(TEXT("w"));
        E.H=D->GetNumberField(TEXT("h"));
        E.Initial=D->GetBoolField(TEXT("open"));
        const FString Id=D->GetStringField(TEXT("id"));
        E.Key=TCHAR_TO_UTF8(*Id);
        Sim.Items.push_back(E);
        Staging->Keys.Add(D->GetStringField(TEXT("key")));
        Staging->Names.Add(D->GetStringField(TEXT("name")));
    }
    for(int32 I=0;I<Windows->Num();++I)
    {
        const auto& W=(*Windows)[I]->AsArray();
        const auto& M=(*Sashes)[I]->AsArray();
        if(W.Num()<8 || M.Num()<3)return false;
        RubyDoorSim::Opening E;
        E.Kind=RubyDoorSim::Type::Window;
        E.At={W[0]->AsNumber(),W[2]->AsNumber(),int(W[6]->AsNumber())};
        E.Y=W[1]->AsNumber()+M[1]->AsNumber();
        E.W=W[3]->AsNumber();
        E.H=M[2]->AsNumber();
        E.R=W[5]->AsNumber();
        E.Key=RubyDoorSim::WindowId(E.At.X,W[1]->AsNumber(),E.At.Z);
        Sim.Items.push_back(E);
        Staging->Keys.Add(M[0]->AsString());
        Staging->Names.Add(W[7]->AsString());
    }
    for(const auto& V:*Seats)
    {
        const auto& Row=V->AsArray();
        if(Row.Num()<5)return false;
        Sim.Seats.push_back({Row[0]->AsNumber(),Row[1]->AsNumber(),Row[2]->AsNumber(),Row[3]->AsNumber()});
        Staging->SeatNames.Add(Row[4]->AsString());
    }
    SetActorTransform(FTransform::Identity);
    Sim.Build();
    Runtime=Staging;
    auto Retain=[&](const FString& Key)
    {
        if(Retained.Contains(Key))return;
        UStaticMesh* Mesh=Models.FindRef(Key);
        Retained.Add(Key,Mesh);
        if(!Mesh)
        {
            Runtime->bComplete=false;
            UE_LOG(LogRubyDoors,Error,TEXT("Door or window model unavailable: %s"),*Key);
        }
    };
    for(const FString& Key:Runtime->Keys)Retain(Key);
    Retain(TEXT("hold_sash"));
    if(!MirrorMaterial)MirrorMaterial=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Honglou/Materials/M_Mirror.M_Mirror"));
    if(!MirrorMaterial || !MirrorBox)
    {
        Runtime->bComplete=false;
        UE_LOG(LogRubyDoors,Warning,TEXT("Mirror insert asset unavailable, using original mirror panels"));
    }

    // Navigator never owns the actor. A weak check makes destruction order safe.
    const TWeakObjectPtr<ARubyDoors> Weak(this);
    Nav.Blocking=[Weak](HonglouWalk::Point P)->int
    {
        if(auto* D=Weak.Get())return D->Blocking(P);
        return -1;
    };
    Nav.DoorAhead=[Weak](HonglouWalk::Point A,HonglouWalk::Point B)->int
    {
        if(auto* D=Weak.Get();D && D->Runtime.IsValid())return D->Runtime->Simulation.ClosedBetween(A,B,true);
        return -1;
    };
    Nav.OpenDoor=[Weak,&Nav](int I)->bool
    {
        if(auto* D=Weak.Get())return D->AutoOpen(I,Nav.State().At);
        return false;
    };
    Nav.ShapePassages=[Weak](auto& Path,const HonglouWalk::Navigator& Grid)
    {
        if(auto* D=Weak.Get();D && D->Runtime.IsValid())D->Runtime->Simulation.Passages(Path,Grid);
    };
    Nav.PanelBetween=[Weak](HonglouWalk::Point A,HonglouWalk::Point B,double Margin)
    {
        if(auto* D=Weak.Get())return D->PanelBetween(A,B,Margin);
        return false;
    };
    Refresh(Nav);
    UE_LOG(LogRubyDoors,Display,TEXT("Loaded %d doors, %d windows, %d seats"),
        Sim.DoorCount,Windows->Num(),Seats->Num());
    return Runtime->bComplete;
}

void ARubyDoors::SetQuality(int32 Level)
{
    if(!Runtime.IsValid())return;
    Runtime->Quality=FMath::Clamp(Level,0,3);
    Runtime->Focus={1.e6,1.e6,0};
}

void ARubyDoors::SetMirrorMaterial(UMaterialInterface* Material)
{
    MirrorMaterial=Material;
    if(!Runtime.IsValid())return;
    for(auto& Pair:Runtime->Visible)
    {
        const auto& E=Runtime->Simulation.Items[Pair.Key];
        if(E.Kind!=RubyDoorSim::Type::Mirror)continue;
        auto& V=Pair.Value;
        for(auto* Pane:V.Mirrors)if(IsValid(Pane))Pane->DestroyComponent();
        V.Mirrors.Reset();
        RubyDoorView::Glass(this,V,MirrorBox,MirrorMaterial,E);
        ApplyPose(Pair.Key);
    }
}

void ARubyDoors::ApplyPose(int32 Id)
{
    auto* V=Runtime->Visible.Find(Id);
    if(!V)return;
    const auto& Sim=Runtime->Simulation;
    const auto& E=Sim.Items[Id];
    if(Sim.IsDoor(Id))
    {
        RubyDoorView::Position(V->Leaves[0],E,E.Panel(-1));
        RubyDoorView::Position(V->Leaves[1],E,E.Panel(1));
        return;
    }
    RubyDoorView::Position(V->Leaves[0],E,E.Panel(0));
    for(int32 Side=0;Side<2;++Side)
    {
        auto& Rod=V->Rods[Side];
        const auto P=E.Rod(Side?1:-1);
        if(P.Visible && !Rod)Rod=RubyDoorView::Part(this,Retained.FindRef(TEXT("hold_sash")).Get());
        RubyDoorView::Position(Rod,E,P);
    }
}

void ARubyDoors::Stream(HonglouWalk::Point P,bool bForce)
{
    if(!bForce && RubyDoorSim::Dist2(Runtime->Focus,P)<10.)return;
    Runtime->Focus=P;
    constexpr double Doors[]={51.,71.,88.,105.};
    constexpr double Windows[]={57.,80.,98.,111.};
    const double DoorRadius=Doors[Runtime->Quality],WindowRadius=Windows[Runtime->Quality];
    auto& Sim=Runtime->Simulation;
    for(auto It=Runtime->Visible.CreateIterator();It;++It)
    {
        const double End=Sim.IsDoor(It.Key()) ? DoorRadius+11. : WindowRadius+15.;
        if(RubyDoorSim::Dist2(P,Sim.Items[It.Key()].At)>End*End)
        {
            It.Value().Release();
            It.RemoveCurrent();
        }
        else if(bForce)ApplyPose(It.Key());
    }
    Sim.Near(P,int(std::ceil(WindowRadius/16.))+1,[&](int Id)
    {
        if(Runtime->Visible.Contains(Id))return;
        const auto& E=Sim.Items[Id];
        const double Radius=Sim.IsDoor(Id)?DoorRadius:WindowRadius;
        if(RubyDoorSim::Dist2(P,E.At)>=Radius*Radius)return;
        auto* Mesh=Retained.FindRef(Runtime->Keys[Id]).Get();
        if(!Mesh)return;
        auto& V=Runtime->Visible.Add(Id);
        V.Leaves[0]=RubyDoorView::Part(this,Mesh);
        if(Sim.IsDoor(Id))V.Leaves[1]=RubyDoorView::Part(this,Mesh);
        if(E.Kind==RubyDoorSim::Type::Mirror)RubyDoorView::Glass(this,V,MirrorBox,MirrorMaterial,E);
        ApplyPose(Id);
    });
}

void ARubyDoors::Refresh(HonglouWalk::Navigator& Nav,bool bEnsureSafe)
{
    if(!Runtime.IsValid())return;
    auto& Sim=Runtime->Simulation;
    const auto& Pose=Nav.State();
    Sim.Seated=-1;
    if(bEnsureSafe)Sim.EnsureSafe(Pose.At);
    Sim.Target=Sim.Aim(Pose);
    Stream(Pose.At,true);
    if(OnWindow)
        for(int32 I=Sim.DoorCount;I<Sim.Size();++I)OnWindow(I-Sim.DoorCount,float(Sim.Items[I].Fraction));
}

void ARubyDoors::Advance(HonglouWalk::Navigator& Nav,float Dt)
{
    if(!Runtime.IsValid())return;
    auto& Sim=Runtime->Simulation;
    const auto& Pose=Nav.State();
    if(Sim.Seated>=0 && (Pose.At!=Sim.Rest || Nav.Following()))Sim.Stand(Nav);
    Stream(Pose.At,false);
    Sim.Advance(Pose.At,FMath::Max(0.f,Dt));
    for(int I:Sim.Changed)
    {
        ApplyPose(I);
        if(Sim.IsWindow(I) && OnWindow)OnWindow(I-Sim.DoorCount,float(Sim.Items[I].Fraction));
    }
    Sim.Target=Sim.Aim(Pose);
}

void ARubyDoors::NotifyCue(bool bOpen)
{
    if(OnCue)OnCue(bOpen?TEXT("door_open"):TEXT("door_close"));
}

bool ARubyDoors::AutoOpen(int32 DoorIndex,HonglouWalk::Point Player)
{
    if(!Runtime.IsValid() || !Runtime->Simulation.AutoOpen(DoorIndex,Player))return false;
    NotifyCue(true);
    return true;
}

FString ARubyDoors::Prompt() const
{
    if(!Runtime.IsValid())return {};
    const auto& Sim=Runtime->Simulation;
    const int32 I=Sim.Target.Index;
    using EFocus=RubyDoorSim::Focus;
    switch(Sim.Target.Kind)
    {
        case EFocus::Stand:return TEXT("起身");
        case EFocus::Seat:return FString(TEXT("小坐　"))+Runtime->SeatNames[I];
        case EFocus::Sash:return FString(Sim.Items[I].Open?TEXT("放下窗扇　"):TEXT("支起窗扇　"))+Runtime->Names[I];
        case EFocus::Door:
            if(Sim.Items[I].Kind==RubyDoorSim::Type::Mirror)
                return Sim.Items[I].Open?TEXT("合上穿衣鏡"):TEXT("移開穿衣鏡");
            return FString(Sim.Items[I].Open?TEXT("關門　"):TEXT("開門　"))+Runtime->Names[I];
        default:return {};
    }
}

bool ARubyDoors::Interact(HonglouWalk::Navigator& Nav)
{
    if(!Runtime.IsValid())return false;
    auto& Sim=Runtime->Simulation;
    Sim.Target=Sim.Aim(Nav.State());
    using EFocus=RubyDoorSim::Focus;
    if(Sim.Target.Kind==EFocus::Stand) {Stand(Nav);return true;}
    if(Sim.Target.Kind==EFocus::Seat)
    {
        if(!Sim.Sit(Nav))return false;
        if(OnCue)OnCue(TEXT("mark"));
        return true;
    }
    const int32 I=Sim.Target.Index;
    if(!Sim.Toggle(I,Nav.State().At))return false;
    NotifyCue(Sim.Items[I].Open);
    return true;
}

bool ARubyDoors::IsSeated() const {return Runtime.IsValid() && Runtime->Simulation.Seated>=0;}
void ARubyDoors::Stand(HonglouWalk::Navigator& Nav)
{
    if(Runtime.IsValid())Runtime->Simulation.Stand(Nav);
}
FVector ARubyDoors::EyeCm(const HonglouWalk::Pose& State) const
{
    if(IsSeated())
    {
        const auto& S=Runtime->Simulation.Seats[Runtime->Simulation.Seated];
        return RubyDoorView::UE(S.X,S.Y+.906,S.Z);
    }
    return RubyDoorView::UE(State.EyeX,State.EyeY,State.EyeZ);
}

TMap<FString,bool> ARubyDoors::Snapshot() const
{
    TMap<FString,bool> Result;
    if(Runtime.IsValid())
        for(const auto& Row:Runtime->Simulation.Snapshot())Result.Add(UTF8_TO_TCHAR(Row.first.c_str()),Row.second);
    return Result;
}
void ARubyDoors::Restore(const TMap<FString,bool>& Changes,HonglouWalk::Navigator& Nav)
{
    if(!Runtime.IsValid())return;
    std::map<std::string,bool> Saved;
    for(const auto& Pair:Changes)Saved.emplace(TCHAR_TO_UTF8(*Pair.Key),Pair.Value);
    Runtime->Simulation.Restore(Saved);
    Refresh(Nav);
}

int32 ARubyDoors::Blocking(HonglouWalk::Point P) const
{
    return Runtime.IsValid()?Runtime->Simulation.Blocking(P):-1;
}
int32 ARubyDoors::Occluder(HonglouWalk::Point A,HonglouWalk::Point B) const
{
    return Runtime.IsValid()?Runtime->Simulation.ClosedBetween(A,B):-1;
}
bool ARubyDoors::PanelBetween(HonglouWalk::Point A,HonglouWalk::Point B,double Margin) const
{
    return Runtime.IsValid() && Runtime->Simulation.PanelBetween(A,B,Margin);
}
int32 ARubyDoors::DoorTarget() const
{
    return Runtime.IsValid() && Runtime->Simulation.Target.Kind==RubyDoorSim::Focus::Door ?
        Runtime->Simulation.Target.Index:-1;
}
int32 ARubyDoors::WindowTarget() const
{
    return Runtime.IsValid() && Runtime->Simulation.Target.Kind==RubyDoorSim::Focus::Sash ?
        Runtime->Simulation.Target.Index-Runtime->Simulation.DoorCount:-1;
}
int32 ARubyDoors::SeatTarget() const
{
    return Runtime.IsValid() && Runtime->Simulation.Target.Kind==RubyDoorSim::Focus::Seat ?
        Runtime->Simulation.Target.Index:-1;
}
bool ARubyDoors::IsOpen(int32 DoorIndex) const
{
    return Runtime.IsValid() && Runtime->Simulation.IsDoor(DoorIndex) && Runtime->Simulation.Items[DoorIndex].Open;
}
float ARubyDoors::WindowFraction(int32 WindowIndex) const
{
    if(!Runtime.IsValid())return 0.f;
    const auto& Sim=Runtime->Simulation;
    if(WindowIndex<0 || WindowIndex>=Sim.Size()-Sim.DoorCount)return 0.f;
    return float(Sim.Items[Sim.DoorCount+WindowIndex].Fraction);
}
void ARubyDoors::EndPlay(const EEndPlayReason::Type Reason)
{
    OnCue=nullptr;
    OnWindow=nullptr;
    if(Runtime.IsValid())for(auto& Pair:Runtime->Visible)Pair.Value.Release();
    Runtime.Reset();
    Retained.Reset();
    Super::EndPlay(Reason);
}

TArray<double> ARubyDoors::CaptureSeat() const
{
    if(!IsSeated())return {};
    const auto& Sim=Runtime->Simulation;
    const auto& S=Sim.Seats[Sim.Seated];
    return {S.X,S.Y,S.Z,Sim.BeforeYaw,Sim.BeforePitch};
}

bool ARubyDoors::RestoreSeat(const TArray<double>& Seat,HonglouWalk::Navigator& Nav)
{
    return Runtime.IsValid() && Seat.Num()==5 &&
        Runtime->Simulation.RestoreSeat(Nav,Seat[0],Seat[1],Seat[2],Seat[3],Seat[4]);
}
