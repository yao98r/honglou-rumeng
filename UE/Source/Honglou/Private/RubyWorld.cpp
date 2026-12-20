#if !defined(RUBY_WORLD_OFFLINE)
#include "RubyLanguage.h"
#include "RubyWorld.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/BitArray.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/SoftObjectPath.h"
#endif

#include "RubyWorldWire.h"
#include <algorithm>
#include <cmath>
#include <vector>

// The geometry bank contains five *additive* detail bands. Removing a coarser
// band as we approach a finer one would erase the foundations of a building.
namespace RubyStream
{
    using RubyWire::I32;
    using RubyWire::U32;
    struct Candidate
    {
        I32 Id;
        double Score;
        bool operator<(const Candidate& Other) const
        {
            return Score==Other.Score ? Id<Other.Id : Score<Other.Score;
        }
    };
    struct Plan
    {
        std::vector<Candidate> Desired;
        std::vector<std::uint8_t> Mask;
        int Quality=-1;
        double LastX=0.,LastZ=0.;
        static double Radius(I32 Band,int Detail,U32 Cell)
        {
            constexpr double Base[]={50.,92.,165.,235.,420.};
            constexpr double Gain[]={.78,1.,1.13,1.24};
            constexpr double Near[]={.78,1.,1.10,1.25};
            return Base[Band]*Gain[Detail]*(Band<2?Near[Detail]:1.)+Cell*.644;
        }
        template<typename T>
        bool Update(const RubyWire::Index& Bank,double East,double South,int Detail,bool Force,T Resident)
        {
            Detail=std::clamp(Detail,0,3);
            const double DX=LastX-East,DZ=LastZ-South;
            if(!Force && Quality==Detail && DX*DX+DZ*DZ<12.)return false;
            LastX=East;LastZ=South;Quality=Detail;
            Desired.clear();
            Mask.assign(Bank.Tiles.size(),0);
            for(std::size_t J=0;J<Bank.Tiles.size();++J)
            {
                const auto& S=Bank.Tiles[J];
                const double X=(S.East+.5)*Bank.Cell-East,Z=(S.South+.5)*Bank.Cell-South;
                const double D2=X*X+Z*Z;
                const double R=Radius(S.Lod,Detail,Bank.Cell);
                if(D2>=R*R && !(D2<(R+13.)*(R+13.) && Resident(I32(J))))continue;
                // Ground and shell first around the traveller; then details and horizons.
                const double Score=std::sqrt(D2)+(S.Lod<2?4.:0.);
                Desired.push_back({I32(J),Score});
                Mask[J]=1;
            }
            std::sort(Desired.begin(),Desired.end());
            return true;
        }
    };

    // Visitor receives a null stream for an already-baked mesh, otherwise
    // an unaligned little-endian array of local UE transforms. Index::Decode
    // checks every id, count, quaternion and payload boundary on startup.
    template<typename T>
    bool Visit(const RubyWire::Index& Bank,I32 Id,T Visitor)
    {
        const auto& S=Bank.Tiles[Id];
        for(U32 J=0;J<S.Count;++J)
            if(!Visitor(S.First+J,U32(1),static_cast<const RubyWire::Byte*>(nullptr)))return false;
        auto R=Bank.Stream(S);
        for(U32 B=0;B<S.Batches;++B)
        {
            const U32 Model=R.Read<U32>(),Count=R.Read<U32>();
            const auto* Bytes=R.Block(sizeof(RubyWire::Transform)*Count);
            if(!Bytes || !Visitor(Model,Count,Bytes))return false;
        }
        return R.End();
    }

    static bool Shadow(U32 Mask,I32 Band,int Detail)
    {
        // Water, contact shadows and glazing are never shadow casters. Mixed
        // sections retain opaque shadows; translucent materials handle their own blend.
        const bool HasSolid=(Mask&0x51u)!=0;
        const bool HasCutout=(Mask&0x82u)!=0;
        return Band<3 && (HasSolid || (HasCutout && Detail>0));
    }
    static bool DistanceField(U32 Mask,I32 Band)
    {
        // Lumen's opaque proxy is useful for architecture and stone, but
        // thin leaves and translucent sheets can seal up real apertures.
        return Band<4 && (Mask&0x41u)!=0;
    }
}

#if !defined(RUBY_WORLD_OFFLINE)
DEFINE_LOG_CATEGORY_STATIC(LogRubyWorld,Log,All);

namespace RubyStream
{
    static FSoftObjectPath Path(int32 Id)
    {
        return FSoftObjectPath(ARubyWorld::AssetPackage(Id)+FString::Printf(TEXT(".SM_HL_%05d"),Id));
    }

    static FTransform LocalTransform(const RubyWire::Byte* P)
    {
        RubyWire::Transform T;
        FMemory::Memcpy(&T,P,sizeof(T));
        const float* Q=T.Rotation;
        FQuat R(Q[0],Q[1],Q[2],Q[3]);
        R.Normalize();
        return FTransform(R,FVector(T.Position[0],T.Position[1],T.Position[2]),
                          FVector(T.Scale[0],T.Scale[1],T.Scale[2]));
    }

    struct FResident
    {
        TArray<UStaticMeshComponent*> Parts;
        TArray<UStaticMeshComponent*> Leaves;
        double Expires=0.;
        void Quality(int32 Detail)
        {
            for(auto* Part:Leaves)Part->SetCastShadow(Detail>0);
        }
        void Destroy()
        {
            for(auto* Part:Parts)if(IsValid(Part))Part->DestroyComponent();
            Parts.Reset();Leaves.Reset();
        }
    };
}


struct FRubyWorldRuntime
{
    // Keep this array immobile: Index::Payload points into it until EndPlay.
    TArray<uint8> Buffer;
    RubyWire::Index Bank;
    TArray<FSoftObjectPath> Paths;
    TMap<FString,UStaticMesh*> Models;
    RubyStream::Plan Plan;
    TMap<int32,RubyStream::FResident> Live;
    TMap<int32,TSharedPtr<FStreamableHandle>> Requests;
    int32 Active=0;
    int32 Retiring=0;
    bool bInitialized=false;
    bool bView=false;
    int32 Desired() const {return int32(Plan.Desired.size());}

    void CancelRequests()
    {
        for(auto& Pair:Requests)if(Pair.Value.IsValid())Pair.Value->CancelHandle();
        Requests.Reset();
    }
};

ARubyWorld::ARubyWorld()
{
    auto* Origin=CreateDefaultSubobject<USceneComponent>(TEXT("HonglouOrigin"));
    Origin->SetMobility(EComponentMobility::Static);
    SetRootComponent(Origin);
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
}

FString ARubyWorld::AssetPackage(int32 Id)
{
    return FString::Printf(TEXT("/Game/Honglou/Mesh/G%03d/SM_HL_%05d"),Id/100,Id);
}
bool ARubyWorld::Fail(FString Message)
{
    Failure=MoveTemp(Message);
    UE_LOG(LogRubyWorld,Error,TEXT("%s"),*Failure);
    SetActorTickEnabled(false);
    if(StreamState)StreamState->CancelRequests();
    return false;
}

bool ARubyWorld::Initialize(const TSharedPtr<FJsonObject>& Garden)
{
    if(StreamState && StreamState->bInitialized)return IsValidWorld();
    Failure.Reset();
    if(!Garden || !GetWorld())return Fail(TEXT("找不到場景目錄或遊戲世界。"));
    StreamState=MakeShared<FRubyWorldRuntime>();
    auto& S=*StreamState;
    DynamicMeshes.Reset();
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Honglou/Data/World.rbi"));
    if(!FFileHelper::LoadFileToArray(S.Buffer,*File) || S.Buffer.Num()<32)
        return Fail((RubyLex::English()?FString::Printf(TEXT("Could not read scene index %s"),*File):FString::Printf(TEXT("場景索引無法讀取　%s"),*File)));
    const uint32 Crc=FCrc::MemCrc32(S.Buffer.GetData(),S.Buffer.Num()-4);
    if(!S.Bank.Decode({S.Buffer.GetData(),std::size_t(S.Buffer.Num())},Crc))
        return Fail(TEXT("場景索引版本、檢查碼或實例資料不符。"));
    const TArray<TSharedPtr<FJsonValue>>* Names=nullptr;
    double Cell=0.;
    if(!Garden->TryGetArrayField(TEXT("models"),Names) || !Names ||
       uint32(Names->Num())!=S.Bank.Models || !Garden->TryGetNumberField(TEXT("cell"),Cell) || Cell!=S.Bank.Cell)
        return Fail(TEXT("場景模型數量或格距與地圖不符。"));
    S.Paths.Reserve(int32(S.Bank.Assets.size()));
    TArray<FSoftObjectPath> Moving;
    for(int32 Id=0;Id<int32(S.Bank.Assets.size());++Id)
    {
        S.Paths.Add(RubyStream::Path(Id));
        if(uint32(Id)<S.Bank.Models && (S.Bank.Assets[Id].Bits&(RubyWire::Moving|RubyWire::Creature)))
            Moving.Add(S.Paths[Id]);
    }
    if(Moving.IsEmpty())return Fail(TEXT("場景索引未列出門窗及禽鳥模型。"));

    // The season and interaction actors need this catalogue immediately.
    // Only this small subset is kept alive globally. Unique tile assets are
    // referenced by their registered components and released with each tile.
    auto Bundle=UAssetManager::GetStreamableManager().RequestSyncLoad(Moving);
    if(!Bundle.IsValid())return Fail(TEXT("無法載入門窗及禽鳥模型。"));
    DynamicMeshes.Reserve(Moving.Num());
    for(int32 Id=0;Id<Names->Num();++Id)
    {
        if(!(S.Bank.Assets[Id].Bits&(RubyWire::Moving|RubyWire::Creature)))continue;
        UStaticMesh* M=Cast<UStaticMesh>(S.Paths[Id].ResolveObject());
        if(!M)return Fail((RubyLex::English()?FString::Printf(TEXT("Missing interactive model %s"),*S.Paths[Id].ToString()):FString::Printf(TEXT("缺少互動模型　%s"),*S.Paths[Id].ToString())));
        FString Name;
        if(!(*Names)[Id].IsValid() || !(*Names)[Id]->TryGetString(Name) || Name.IsEmpty() || S.Models.Contains(Name))
            return Fail((RubyLex::English()?FString::Printf(TEXT("Invalid model name %d"),Id):FString::Printf(TEXT("互動模型名稱無效　%d"),Id)));
        DynamicMeshes.Add(M);
        S.Models.Add(Name,M);
    }
    S.bInitialized=true;
    UE_LOG(LogRubyWorld,Display,TEXT("World index %d sectors, %d mesh packages, %d named dynamic assets"),
           int32(S.Bank.Tiles.size()),S.Paths.Num(),S.Models.Num());
    return true;
}

const TMap<FString,UStaticMesh*>& ARubyWorld::Models() const
{
    static const TMap<FString,UStaticMesh*> Empty;
    return StreamState ? StreamState->Models : Empty;
}
bool ARubyWorld::IsValidWorld() const
{
    return StreamState.IsValid() && StreamState->bInitialized && Failure.IsEmpty();
}
bool ARubyWorld::IsReady() const
{
    return IsValidWorld() && StreamState->bView && StreamState->Active==StreamState->Desired();
}
int32 ARubyWorld::LoadedSectors() const {return StreamState?StreamState->Active:0;}
int32 ARubyWorld::TargetSectors() const {return StreamState?StreamState->Desired():0;}
float ARubyWorld::Progress() const
{
    if(!IsValidWorld() || !StreamState->bView)return 0.f;
    return StreamState->Desired()>0 ? float(StreamState->Active)/float(StreamState->Desired()) : 1.f;
}
const FString& ARubyWorld::Error() const {return Failure;}


void ARubyWorld::SetView(double East,double South,int32 Quality,bool bImmediate)
{
    if(!IsValidWorld() || !FMath::IsFinite(East) || !FMath::IsFinite(South))return;
    auto& S=*StreamState;
    const int32 Previous=S.Plan.Quality;
    const bool bChanged=S.Plan.Update(S.Bank,East,South,Quality,bImmediate,
        [&S](int32 Id){return S.Live.Contains(Id);});
    if(!bChanged)return;
    if(S.Plan.Desired.empty())
    {
        Fail((RubyLex::English()?FString::Printf(TEXT("View outside the world at %.2f, %.2f"),East,South):FString::Printf(TEXT("視點不在場景範圍內　%.2f, %.2f"),East,South)));
        return;
    }
    S.bView=true;
    for(auto It=S.Requests.CreateIterator();It;++It)
    {
        if(S.Plan.Mask[It.Key()])continue;
        It.Value()->CancelHandle();
        It.RemoveCurrent();
    }
    S.Active=0;
    S.Retiring=0;
    const double Now=FPlatformTime::Seconds();
    for(auto& Pair:S.Live)
    {
        if(S.Plan.Mask[Pair.Key])
        {
            ++S.Active;
            if(Previous!=S.Plan.Quality || Pair.Value.Expires>0.)Pair.Value.Quality(S.Plan.Quality);
            Pair.Value.Expires=0.;
        }
        else
        {
            ++S.Retiring;
            if(bImmediate)Pair.Value.Expires=Now;
            else if(Pair.Value.Expires==0.)Pair.Value.Expires=Now+.47;
        }
    }
    SetActorTickEnabled(true);
    // In a regular walk the tick owns the time budget. A synchronous request
    // is intended for loading screens and offline photographs only.
    if(bImmediate)Pump(true);
}

bool ARubyWorld::Mount(int32 Tile)
{
    auto& S=*StreamState;
    const auto& T=S.Bank.Tiles[Tile];
    const FVector Base(-(T.South+.5)*S.Bank.Cell*100.,(T.East+.5)*S.Bank.Cell*100.,0.);
    RubyStream::FResident Staged;
    Staged.Parts.Reserve(int32(T.Count+T.Batches));
    int32 Missing=INDEX_NONE;
    const bool bGood=RubyStream::Visit(S.Bank,Tile,[&](uint32 Asset,uint32 Count,const uint8* P)
    {
        UStaticMesh* Mesh=Cast<UStaticMesh>(S.Paths[Asset].ResolveObject());
        if(!Mesh){Missing=int32(Asset);return false;}
        const auto& Meta=S.Bank.Assets[Asset];
        auto* Instances=Count>1 ? NewObject<UInstancedStaticMeshComponent>(this,NAME_None,RF_Transient) : nullptr;
        UStaticMeshComponent* Part=Instances ? static_cast<UStaticMeshComponent*>(Instances)
                                             : NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
        Staged.Parts.Add(Part);
        AddInstanceComponent(Part);
        Part->SetMobility(EComponentMobility::Static);
        Part->SetupAttachment(GetRootComponent());
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetStaticMesh(Mesh);
        Part->SetCustomPrimitiveDataFloat(0,1.f);
        Part->SetCastShadow(RubyStream::Shadow(Meta.Mask,T.Lod,S.Plan.Quality));
        if(!RubyStream::DistanceField(Meta.Mask,T.Lod))Part->SetAffectDistanceFieldLighting(false);
        if((Meta.Mask&0x82u) && !(Meta.Mask&0x51u) && T.Lod<3)Staged.Leaves.Add(Part);
        if(Meta.Mask==4u)Part->SetTranslucentSortPriority(-1);
        // Nanite selection is authored on each native mesh. Keep the engine
        // fallback LOD chain and per-instance GPU culling, including foliage.
        if(Instances)
        {
            TArray<FTransform> Transforms;
            Transforms.Reserve(int32(Count));
            for(uint32 K=0;K<Count;++K)
                Transforms.Add(RubyStream::LocalTransform(P+K*sizeof(RubyWire::Transform)));
            Instances->SetRelativeLocation(Base);
            Instances->AddInstances(Transforms,false,false,false);
        }
        else if(P)
        {
            FTransform Local=RubyStream::LocalTransform(P);
            Local.AddToTranslation(Base);
            Part->SetRelativeTransform(Local);
        }
        else Part->SetRelativeLocation(Base);
        Part->RegisterComponent();
        return Part->IsRegistered();
    });
    if(!bGood)
    {
        Staged.Destroy();
        if(Missing!=INDEX_NONE)return Fail((RubyLex::English()?FString::Printf(TEXT("Missing scene mesh %s"),*S.Paths[Missing].ToString()):FString::Printf(TEXT("缺少場景網格　%s"),*S.Paths[Missing].ToString())));
        return Fail((RubyLex::English()?FString::Printf(TEXT("Failed to create area %d, %d / %d"),T.East,T.South,T.Lod):FString::Printf(TEXT("分區元件未能建立　%d, %d / %d"),T.East,T.South,T.Lod)));
    }
    S.Live.Add(Tile,MoveTemp(Staged));
    ++S.Active;
    return true;
}

void ARubyWorld::Release(bool bAll,bool bImmediate)
{
    if(!StreamState)return;
    auto& S=*StreamState;
    const double Start=FPlatformTime::Seconds();
    for(auto It=S.Live.CreateIterator();It;++It)
    {
        const double Expiry=It.Value().Expires;
        if(!bAll && (S.Plan.Mask[It.Key()] || (!bImmediate && Expiry>Start)))continue;
        It.Value().Destroy();
        It.RemoveCurrent();
        if(!bAll)
        {
            --S.Retiring;
            if(!bImmediate && FPlatformTime::Seconds()-Start>.00082)break;
        }
    }
}

void ARubyWorld::Pump(bool bImmediate)
{
    if(!IsValidWorld() || !StreamState->bView)return;
    auto& S=*StreamState;
    auto& Manager=UAssetManager::GetStreamableManager();
    if(bImmediate)
    {
        // Batch every missing package into ONE synchronous barrier instead
        // of flushing the async loader for hundreds of separate sectors.
        S.CancelRequests();
        TArray<FSoftObjectPath> Paths;
        TBitArray<> Seen(false,S.Paths.Num());
        for(const auto& Item:S.Plan.Desired)
        {
            if(S.Live.Contains(Item.Id))continue;
            RubyStream::Visit(S.Bank,Item.Id,[&](uint32 Id,uint32,const uint8*)
            {
                if(!Seen[Id]){Seen[Id]=true;Paths.Add(S.Paths[Id]);}
                return true;
            });
        }
        if(!Paths.IsEmpty())
        {
            const auto Barrier=Manager.RequestSyncLoad(Paths);
            if(!Barrier.IsValid())
            {
                Fail(TEXT("無法取得場景載入資源。"));
                return;
            }
            for(const auto& Item:S.Plan.Desired)
                if(!S.Live.Contains(Item.Id) && !Mount(Item.Id))return;
        }
        if(S.Retiring>0)Release(false,true);
    }
    else
    {
        const double Start=FPlatformTime::Seconds();
        // Limit both I/O concurrency and per-frame registration cost. Never
        // evict a handle until the new components reference the loaded assets.
        constexpr int32 Limit[]={12,18,22,26};
        constexpr double Millis[]={2.35,2.85,3.15,3.45};
        const int32 MaxInFlight=Limit[S.Plan.Quality];
        const double End=Start+Millis[S.Plan.Quality]*.001;
        if(S.Active<S.Desired())for(const auto& Item:S.Plan.Desired)
        {
            if(S.Live.Contains(Item.Id))continue;
            TSharedPtr<FStreamableHandle> Request=S.Requests.FindRef(Item.Id);
            if(!Request.IsValid())
            {
                if(S.Requests.Num()>=MaxInFlight)continue;
                const auto& Tile=S.Bank.Tiles[Item.Id];
                TArray<FSoftObjectPath> Paths;
                Paths.Reserve(int32(Tile.Count+Tile.Batches));
                RubyStream::Visit(S.Bank,Item.Id,[&](uint32 Id,uint32,const uint8*)
                {
                    Paths.Add(S.Paths[Id]);
                    return true;
                });
                const int32 Priority=Item.Score<55.?40:Item.Score<125.?20:0;
                Request=Manager.RequestAsyncLoad(MoveTemp(Paths),FStreamableDelegate(),Priority);
                if(!Request.IsValid())
                {
                    Fail((RubyLex::English()?FString::Printf(TEXT("Could not queue area %d, %d / %d"),Tile.East,Tile.South,Tile.Lod):FString::Printf(TEXT("無法排入場景分區　%d, %d / %d"),Tile.East,Tile.South,Tile.Lod)));
                    return;
                }
                S.Requests.Add(Item.Id,Request);
            }
            if(Request->WasCanceled())
            {
                Fail(TEXT("場景分區載入已取消。"));
                return;
            }
            if(Request->HasLoadCompleted())
            {
                if(!Mount(Item.Id))return;
                S.Requests.Remove(Item.Id);
            }
            if(FPlatformTime::Seconds()>=End)break;
        }
        if(S.Retiring>0)Release(false);
    }
    if(S.Active==S.Desired() && S.Retiring==0)SetActorTickEnabled(false);
}
void ARubyWorld::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Pump(false);
}
void ARubyWorld::EndPlay(const EEndPlayReason::Type Reason)
{
    SetActorTickEnabled(false);
    if(StreamState)
    {
        StreamState->CancelRequests();
        Release(true);
        StreamState.Reset();
    }
    DynamicMeshes.Reset();
    Super::EndPlay(Reason);
}
#endif
