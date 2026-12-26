#include "RubySeason.h"

#include "RubyAtmosphereState.h"
#include "RubyAtmosphereBlades.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "MeshUVChannelInfo.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

struct FRubyMeadow
{
    TArray<uint8> Raw;
    RubyField::FMap Land;
    UInstancedStaticMeshComponent* Tufts[RubyField::Count]={};
    UMaterialInstanceDynamic* Mats[3]={};
    TArray<FTransform> Layout[RubyField::Count];
    FVector Center=FVector(1.e6);
    int32 LastQuality=-1, LastSeason=-1;
};

namespace RubyField
{
    static FVector3f V3(FPoint P)
    {
        return FVector3f(float(P.X),float(P.Y),float(P.Z));
    }

    static UStaticMesh* Model(ARubySeason* Actor, UMaterialInterface* Material, int32 Kind)
    {
        const FTuft Tuft(Kind);
        FMeshDescription Geometry;
        FStaticMeshAttributes Attr(Geometry);
        Attr.Register();
        auto Points=Attr.GetVertexPositions();
        auto Normals=Attr.GetVertexInstanceNormals();
        auto Tangents=Attr.GetVertexInstanceTangents();
        auto Signs=Attr.GetVertexInstanceBinormalSigns();
        auto UV=Attr.GetVertexInstanceUVs();
        UV.SetNumChannels(2);
        const FName Slot(TEXT("Grass"));
        const FPolygonGroupID Group=Geometry.CreatePolygonGroup();
        Attr.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
        TArray<FVertexInstanceID> Ids;
        Ids.Reserve(int32(Tuft.Verts.size()));
        for (const FVertex& Vertex:Tuft.Verts)
        {
            const FVertexID Point=Geometry.CreateVertex();
            Points[Point]=V3(Vertex.P*100.);
            const FVertexInstanceID Id=Geometry.CreateVertexInstance(Point);
            Ids.Add(Id);
            Normals[Id]=V3(Vertex.N);
            const FPoint Axis=std::abs(Vertex.N.X)<.93 ? FPoint{1,0,0} : FPoint{0,1,0};
            Tangents[Id]=V3((Axis-Vertex.N*Axis.Dot(Vertex.N)).Normal());
            Signs[Id]=1.f;
            UV.Set(Id,0,FVector2f(float(Vertex.U),float(Vertex.V)));
            UV.Set(Id,1,FVector2f(float(Vertex.Tone),float(Vertex.Kind)));
        }
        // Fast-built meshes skip the editor's texture streaming build. Channel 0
        // carries blade UVs. Channel 1 is per-vertex tone and species, not UVs.
        double WorldArea=0.,MappedArea=0.;
        for (const auto& Face:Tuft.Tris)
        {
            const FVertex& A=Tuft.Verts[Face.A];
            const FVertex& B=Tuft.Verts[Face.B];
            const FVertex& C=Tuft.Verts[Face.C];
            const FPoint Area=(B.P-A.P).Cross(C.P-A.P);
            const double UVArea=std::abs((B.U-A.U)*(C.V-A.V)-(C.U-A.U)*(B.V-A.V));
            if (UVArea>1.e-12)
            {
                WorldArea+=std::sqrt(Area.Dot(Area));
                MappedArea+=UVArea;
            }
            const FVertexInstanceID Indices[]={Ids[Face.A],Ids[Face.B],Ids[Face.C]};
            Geometry.CreateTriangle(Group,MakeArrayView(Indices),nullptr);
        }
        UStaticMesh* Mesh=NewObject<UStaticMesh>(Actor,NAME_None,RF_Transient);
        FStaticMaterial Grass(Material,Slot);
        Grass.UVChannelData=FMeshUVChannelInfo(0.f);
        if (MappedArea>0.)
            Grass.UVChannelData.LocalUVDensities[0]=float(100.*std::sqrt(WorldArea/MappedArea));
        Mesh->GetStaticMaterials().Add(MoveTemp(Grass));
        UStaticMesh::FBuildMeshDescriptionsParams Settings;
        Settings.bFastBuild=true;
        Settings.bBuildSimpleCollision=false;
        Settings.bCommitMeshDescription=false;
        Settings.bMarkPackageDirty=false;
        const TArray<const FMeshDescription*> LODs={&Geometry};
        return Mesh->BuildFromMeshDescriptions(LODs,Settings) ? Mesh : nullptr;
    }

    static void Replant(FRubyMeadow& M,const FRubySeasonRuntime& S)
    {
        for (auto& Row:M.Layout) Row.Reset();
        auto Place=[&M](int Kind,double X,double Y,double Z,double Angle,double Size)
        {
            const FVector Root=RubyAir::ToCm(FVector(X,Y,Z));
            const double Spread=Kind==Far || Kind==FarSedge ? 1.43 : 1.;
            const FVector Scale(Size*Spread,Size*Spread,Size);
            FQuat Rot(FVector::UpVector,Angle);
            if (Kind==Litter)
            {
                const auto East=M.Land.Sample(X+.07,Z);
                const auto South=M.Land.Sample(X,Z+.07);
                if (East.Cover>.25 && South.Cover>.25)
                {
                    const FVector GroundUp=FVector(South.Y-Y+.005,Y-.005-East.Y,.07).GetSafeNormal();
                    Rot=FQuat::FindBetweenNormals(FVector::UpVector,GroundUp)*Rot;
                }
            }
            M.Layout[Kind].Emplace(Rot,Root,Scale);
        };
        Scatter(M.Land,S.Eye.X,S.Eye.Z,S.Quality,Place);
        if (S.Season==2)
        {
            const FIntPoint Here=RubyAir::Cell(S.Eye.X,S.Eye.Z);
            for (int32 X=-1;X<=1;++X)
            for (int32 Z=-1;Z<=1;++Z)
                if (const auto* Group=S.Garden.Find(Here+FIntPoint(X,Z)))
                    for (int32 I:*Group)
                    {
                        const FVector P=S.Sites[I].P;
                        const FVector D=P-S.Eye;
                        if (D.X*D.X+D.Z*D.Z<18.*18.) Fallen(M.Land,P.X,P.Z,I,S.Quality,Place);
                    }
        }
        for (int32 I=0;I<Count;++I)
        {
            UInstancedStaticMeshComponent* C=M.Tufts[I];
            const auto& Poses=M.Layout[I];
            if (!C) continue;
            C->ClearInstances();
            if (!Poses.IsEmpty()) C->AddInstances(Poses,false,false,false);
            C->SetVisibility(!Poses.IsEmpty());
        }
        M.Center=S.Eye;
        M.LastQuality=S.Quality;
        M.LastSeason=S.Season;
    }
}

void ARubySeason::SetupMeadow()
{
    UMaterialInterface* Leaf=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Honglou/Materials/M_RubyMeadow.M_RubyMeadow"));
    Retain(Leaf,TEXT("M_RubyMeadow"));
    if (!Leaf) return;
    const auto Data=MakeShared<FRubyMeadow>();
    const FString Path=FPaths::ProjectContentDir()/TEXT("Honglou/Data/ruby_meadow.bin");
    if (!FFileHelper::LoadFileToArray(Data->Raw,*Path) || !Data->Land.Init(Data->Raw.GetData(),Data->Raw.Num()))
    {
        Retain(nullptr,Path);
        return;
    }
    State->Meadow=Data;
    for (int32 Layer=0;Layer<3;++Layer)
    {
        Data->Mats[Layer]=UMaterialInstanceDynamic::Create(Leaf,this);
        Retain(Data->Mats[Layer],TEXT("Meadow layer"));
        if (Data->Mats[Layer]) Data->Mats[Layer]->SetScalarParameterValue(TEXT("GrassTier"),float(Layer));
    }
    for (int32 I=0;I<RubyField::Count;++I)
    {
        const int32 Layer=I==RubyField::Litter ? 2 : I>=RubyField::Far ? 1 : 0;
        UStaticMesh* Shape=RubyField::Model(this,Leaf,I);
        Retain(Shape,FString::Printf(TEXT("grass geometry %d"),I));
        if (!Shape || !Data->Mats[Layer]) continue;
        auto* C=RubyAir::New<UInstancedStaticMeshComponent>(this);
        C->SetCanEverAffectNavigation(false);
        C->SetGenerateOverlapEvents(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        C->SetStaticMesh(Shape);
        C->SetMaterial(0,Data->Mats[Layer]);
        C->SetBoundsScale(1.09f);
        C->RegisterComponent();
        Data->Tufts[I]=C;
    }
}

void ARubySeason::TickMeadow()
{
    const auto& S=*State;
    if (!S.Meadow) return;
    auto& M=*S.Meadow;
    if (S.Season==3 || S.SkyNow.Frost>.72f)
    {
        if (M.LastSeason!=3)
            for (auto* C:M.Tufts) if (C) C->SetVisibility(false);
        M.LastSeason=3;
        return;
    }
    const FVector D=S.Eye-M.Center;
    if (M.LastQuality!=S.Quality || M.LastSeason!=S.Season || D.X*D.X+D.Z*D.Z>1.44)
        RubyField::Replant(M,S);
    for (auto* Mat:M.Mats)
    {
        if (!Mat) continue;
        Mat->SetVectorParameterValue(TEXT("GrassEye"),RubyAir::Vec(S.Eye));
        Mat->SetScalarParameterValue(TEXT("GrassWeather"),float(S.Season));
        Mat->SetScalarParameterValue(TEXT("GrassWet"),S.SkyNow.Wet);
        Mat->SetScalarParameterValue(TEXT("GrassTime"),float(S.Time));
    }
}
