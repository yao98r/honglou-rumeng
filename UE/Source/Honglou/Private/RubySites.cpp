#include "RubyJourney.h"
#include "RubyLanguage.h"
#include "HonglouGameMode.h"
#include "RubyDoors.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include <cmath>

namespace RubySites
{
static constexpr double Bin=21.;
static FIntPoint Cell(double X,double Z)
{
    return FIntPoint(FMath::FloorToInt(X/Bin),FMath::FloorToInt(Z/Bin));
}
static double Range(const HonglouWalk::Point& A,const HonglouWalk::Point& B)
{
    return FMath::Square(A.X-B.X)+FMath::Square(A.Z-B.Z);
}
static int32 Chapter(const TArray<TSharedPtr<FJsonValue>>& Refs,
                     const TArray<TSharedPtr<FJsonValue>>& Notes,int32 Id)
{
    if (!Refs.IsValidIndex(Id)) return 0;
    for (const auto& V:Refs[Id]->AsArray())
    {
        const int32 I=int32(V->AsNumber());
        if (!Notes.IsValidIndex(I)) continue;
        const auto& Note=Notes[I]->AsObject();
        if (Note) return FMath::Clamp(int32(Note->GetNumberField(TEXT("n"))),1,120);
    }
    return 0;
}
}

bool FRubyJourney::Catalogue()
{
    const auto& Places=Garden->GetArrayField(TEXT("places"));
    const auto& Rooms=Garden->GetArrayField(TEXT("rooms"));
    const auto& Refs=Literature->GetArrayField(TEXT("refs"));
    const auto& Notes=Literature->GetArrayField(TEXT("notes"));
    const auto& Extra=Literature->GetArrayField(TEXT("roominfo"));
    if (Places.IsEmpty() || Rooms.IsEmpty() || Refs.Num()!=Places.Num() || Rooms.Num()!=Extra.Num() ||
        Literature->GetArrayField(TEXT("chapters")).Num()!=120) return false;
    if (!Concordance.IsValid() || Concordance->GetNumberField(TEXT("version"))!=1.) return false;
    const auto& Sources=Concordance->GetObjectField(TEXT("places"));
    if (!Sources || Sources->Values.Num()!=Places.Num()+Rooms.Num()) return false;
    PlaceCount=Places.Num();
    Sites.Reserve(PlaceCount+Rooms.Num());
    for (int32 I=0;I<PlaceCount+Rooms.Num();++I)
    {
        const bool bRoom=I>=PlaceCount;
        const int32 R=I-PlaceCount;
        const auto& Q=(bRoom?Rooms[R]:Places[I])->AsObject();
        if (!Q) return false;
        auto& Site=Sites.AddDefaulted_GetRef();
        Site.Name=Q->GetStringField(TEXT("name"));
        Site.Point.Level=int32(Q->GetNumberField(TEXT("level")));
        Site.X=Q->GetNumberField(TEXT("x"));
        Site.Z=Q->GetNumberField(TEXT("z"));
        if (bRoom)
        {
            const auto& Target=Q->GetArrayField(TEXT("target"));
            const auto& Detail=Extra[R]->AsArray();
            if (Target.Num()<3 || Detail.Num()<3) return false;
            Site.Point.X=Target[0]->AsNumber();
            Site.Point.Z=Target[2]->AsNumber();
            Site.Kind=Detail[0]->AsString();
            Site.Match=int32(Detail[1]->AsNumber());
            const int32 Origin=Site.Match<0?int32(Detail[2]->AsNumber()):Site.Match;
            if (Origin<0 || Origin>=PlaceCount) return false;
            Site.District=Sites[Origin].District;
            Site.Building=Q->GetStringField(TEXT("building"));
            Site.HalfWidth=Q->GetNumberField(TEXT("w"))*.5+.03;
            Site.HalfDepth=Q->GetNumberField(TEXT("d"))*.5+.03;
            Site.Yaw=Q->GetNumberField(TEXT("r"));
            Site.C=std::cos(Site.Yaw);
            Site.S=std::sin(Site.Yaw);
            Site.Key=FString::Printf(TEXT("房/%s/%s/%d"),*Site.Building,*Site.Name,Site.Point.Level);
            if (Indices.Contains(Site.Key))
            {
                Site.Key+=FString::Printf(TEXT("/%d,%d"),int32(std::round(Site.X*16.)),int32(std::round(Site.Z*16.)));
            }
            const FString Style=Q->GetStringField(TEXT("style"));
            Site.bIndoor=Style!=TEXT("亭") && Style!=TEXT("屋頂") && Style!=TEXT("ruin");
            Site.Chapter=0;
        }
        else
        {
            Site.Point.X=Site.X;
            Site.Point.Z=Site.Z;
            Site.Yaw=Q->GetNumberField(TEXT("yaw"));
            Site.Kind=Q->GetStringField(TEXT("kind"));
            Site.District=Q->GetStringField(TEXT("area"));
            Site.bFast=Q->GetBoolField(TEXT("fast"));
            Site.Match=I;
            Site.Key=TEXT("地/")+Site.Name;
            Site.Chapter=RubySites::Chapter(Refs,Notes,I);
            if (Site.bFast) ++NumFast;
        }
        if (Indices.Contains(Site.Key) || !Nav.Walkable(Site.Point) || !Sources->HasField(Site.Key))
        {
            UE_LOG(LogTemp,Error,TEXT("HL_SITE_INVALID %d %s"),I,*Site.Key);
            return false;
        }
        if (bRoom)
        {
            const auto& Group=Sources->GetArrayField(Site.Key);
            if (Group.Num()!=2) return false;
            const auto& Direct=Group[0]->AsArray();
            if (!Direct.IsEmpty())
            {
                const auto& Book=Concordance->GetObjectField(TEXT("passages"));
                if (!Book || !Book->HasField(Direct[0]->AsString())) return false;
                const auto& Row=Book->GetArrayField(Direct[0]->AsString());
                if (Row.Num()!=3) return false;
                Site.Chapter=int32(Row[0]->AsNumber());
            }
        }
        Indices.Add(Site.Key,I);
        Bins.FindOrAdd(RubySites::Cell(Site.X,Site.Z)).Add(I);
    }
    for (int32 I=0;I<PlaceCount;++I)
    {
        Indices.FindOrAdd(Sites[I].Name,I);
        for (const auto& Alias:Places[I]->AsObject()->GetArrayField(TEXT("alias")))
            Indices.FindOrAdd(Alias->AsString(),I);
    }
    UE_LOG(LogTemp,Display,TEXT("HL_SITES_READY places=%d rooms=%d travel=%d stops=%d notes=%d"),
        PlaceCount,Rooms.Num(),Sites.Num(),NumFast,Notes.Num());
    return true;
}

int32 FRubyJourney::NearestSite(FPoint P) const
{
    int32 Best=INDEX_NONE;
    double D=1.e15;
    for (int32 I=0;I<PlaceCount;++I)
    {
        const auto& A=Sites[I].Point;
        const double R=RubySites::Range(A,P)+(A.Level==P.Level?0.:121.);
        if (R<D){Best=I;D=R;}
    }
    return Best;
}

bool FRubyJourney::Know(int32 Id) const
{
    return Sites.IsValidIndex(Id) && Seen.Contains(Sites[Id].Key);
}
bool FRubyJourney::Visit(int32 Id)
{
    if (Know(Id) || !Sites.IsValidIndex(Id)) return false;
    Seen.Add(Sites[Id].Key);
    if (Sites[Id].bFast) ++Unlocks;
    bDirty=true;
    return true;
}
FString FRubyJourney::Key(int32 Id) const
{
    return Sites.IsValidIndex(Id)?Sites[Id].Key:FString();
}
FString FRubyJourney::Label(int32 Id) const
{
    return Sites.IsValidIndex(Id)?Sites[Id].Name:FString(TEXT("自選位置"));
}
FString FRubyJourney::Place() const
{
    return Sites.IsValidIndex(Here)?Sites[Here].Name:District;
}
FRubyJourney::FGoal FRubyJourney::Goal(int32 Id) const
{
    if (!Sites.IsValidIndex(Id)) return {};
    return {Sites[Id].Point,Id,Sites[Id].Yaw};
}

void FRubyJourney::Scan(bool bForce)
{
    const auto P=Nav.State().At;
    if (!bForce && P.Level==LastScan.Level && RubySites::Range(P,LastScan)<.012) return;
    LastScan=P;
    const auto K=RubySites::Cell(P.X,P.Z);
    const int32 Before=Here;
    Room=Landmark=INDEX_NONE;
    double D=49.;
    int32 Found=INDEX_NONE;
    TArray<int32,TInlineAllocator<12>> Added,Current;
    for (int32 A=-1;A<=1;++A) for (int32 B=-1;B<=1;++B)
    {
        const auto* Cell=Bins.Find(K+FIntPoint(A,B));
        if (!Cell) continue;
        for (int32 I:*Cell)
        {
            const auto& Q=Sites[I];
            if (P.Level!=Q.Point.Level) continue;
            const double DX=P.X-Q.X,DZ=P.Z-Q.Z;
            if (I>=PlaceCount)
            {
                if (Room<0 && FMath::Abs(DX*Q.C-DZ*Q.S)<Q.HalfWidth &&
                    FMath::Abs(DX*Q.S+DZ*Q.C)<Q.HalfDepth)
                {
                    Room=I;
                    Current.Add(I);
                    if (Visit(I)) Added.Add(I);
                }
                continue;
            }
            const double R=DX*DX+DZ*DZ;
            if ((R>=D && R>6.1009) || !Nav.Visible(P,Q.Point) || PC.Doors->Occluder(P,Q.Point)>=0) continue;
            if (R<D){D=R;Landmark=I;}
            if (R<6.1009) Current.Add(I);
            if (R<6.1009 && Visit(I))
            {
                Added.Add(I);
                if (Q.bFast) Found=I;
            }
        }
    }
    Here=Room>=0?Room:Landmark;
    bInside=Room>=0 && Sites[Room].bIndoor;
    const char* Zone=HonglouWalk::Navigator::Zone(P);
    const FString NewDistrict=Zone && *Zone?FString(UTF8_TO_TCHAR(Zone)):Sites[Here>=0?Here:NearestSite(P)].District;
    if (bStarted && !bForce)
    {
        if (Found>=0)
        {
            Cue(TEXT("discover"));
            Announce(Label(Found),RubyLex::English()?TEXT("First visit to this stop"):TEXT("初訪驛點"));
        }
        else if (NewDistrict!=District) Announce(NewDistrict,TEXT("走入"));
        else if (Before!=Here && Room>=0 && Added.Contains(Room))
            Announce(Label(Room),Sites[Room].Building);
    }
    District=NewDistrict;
    // The nearby caption reaches 7 m, but a visit starts within 2.47 m or
    // inside the room. Dispatch once on actual entry for each co-located site.
    if (bStarted)
    {
        TArray<int32,TInlineAllocator<12>> Entering;
        for (int32 I:Current) if (bForce || !Present.Contains(I)) Entering.Add(I);
        Present=Current;
        for (int32 I:Entering)
        {
            const auto& Q=Sites[I];
            PC.OnEnterPlace.Broadcast(Q.Key,Q.Name,Q.Chapter,Added.Contains(I));
        }
    }
}


TArray<FString> AHonglouController::SourcePassageIds(const FString& LocationId,bool IncludeSurroundings) const
{
    TArray<FString> Result;
    if (!Journey || !Journey->Concordance) return Result;
    const auto& Locations=Journey->Concordance->GetObjectField(TEXT("places"));
    if (!Locations || !Locations->HasField(LocationId)) return Result;
    const auto& Groups=Locations->GetArrayField(LocationId);
    if (Groups.Num()!=2) return Result;
    for (int32 Group=0;Group<=(IncludeSurroundings?1:0);++Group)
        for (const auto& Id:Groups[Group]->AsArray()) Result.Add(Id->AsString());
    return Result;
}

bool AHonglouController::ReadSourcePassage(const FString& PassageId,int32& Chapter,FString& Quotation,TArray<FString>& CandidateNames) const
{
    Chapter=0;
    Quotation.Reset();
    CandidateNames.Reset();
    if (!Journey || !Journey->Concordance) return false;
    const auto& Book=Journey->Concordance->GetObjectField(TEXT("passages"));
    if (!Book || !Book->HasField(PassageId)) return false;
    const auto& Row=Book->GetArrayField(PassageId);
    if (Row.Num()!=3) return false;
    Chapter=int32(Row[0]->AsNumber());
    Quotation=Row[1]->AsString();
    for (const auto& NameValue:Row[2]->AsArray()) CandidateNames.Add(NameValue->AsString());
    return true;
}
TArray<FString> AHonglouController::IndexedCharacterIds() const
{
    TArray<FString> Result;
    if (Journey && Journey->Concordance)
        for (const auto& Id:Journey->Concordance->GetArrayField(TEXT("people"))) Result.Add(Id->AsString());
    return Result;
}
