#include "RubyTale.h"
#include "RubyLanguage.h"
#include "RubyJourney.h"
#include "Dom/JsonObject.h"
#include "RubyCabinet.h"

namespace RubyTaleData
{
using J=TSharedPtr<FJsonObject>;
static int32 I(const J& O,const TCHAR* K,int32 D=-1)
{
    int32 V;
    return O && O->TryGetNumberField(K,V)?V:D;
}
static FString T(const J& O,const TCHAR* K)
{
    FString V;
    if(O)O->TryGetStringField(K,V);
    return V;
}
static const TArray<TSharedPtr<FJsonValue>>& List(const J& O,const TCHAR* K)
{
    static const TArray<TSharedPtr<FJsonValue>> Empty;
    const TArray<TSharedPtr<FJsonValue>>* P=nullptr;
    return O && O->TryGetArrayField(K,P) && P?*P:Empty;
}
}
bool FRubyTale::Bind(const TSharedPtr<FJsonObject>& Doc,const TSharedPtr<FJsonObject>& Cast,FRubyJourney& World)
{
    using namespace RubyTaleData;
    if (!Doc || !Cast || I(Doc,TEXT("version"))!=1) return false;
    bFull=Doc->GetBoolField(TEXT("full"));
    if (!bFull) return false;
    Players.Add(FPlayer{TEXT("說書人"),TEXT("章回全本"),TEXT("ddb879"),FString(),FString()});
    for (const auto& V:List(Doc,TEXT("cast")))
    {
        auto O=V->AsObject();
        if (I(O,TEXT("id"))!=Players.Num()) return false;
        FPlayer A{T(O,TEXT("name")),T(O,TEXT("byname")),T(O,TEXT("ink")),T(O,TEXT("token")),T(O,TEXT("invitation"))};
        if (A.Name.IsEmpty() || A.Name==TEXT("賈母") || A.Name==TEXT("賈政") || A.Name==TEXT("劉姥姥")) return false;
        Players.Add(MoveTemp(A));
    }
    if (Players.Num()!=18) return false;
    Bodies.AddDefaulted();
    for (const auto& V:List(Cast,TEXT("actors")))
    {
        const auto O=V->AsObject();
        const int32 Id=I(O,TEXT("id")),Person=I(O,TEXT("person"));
        if (Id!=Bodies.Num() || Person<1 || Person>Id) return false;
        FBody M{Person,T(O,TEXT("name")),T(O,TEXT("variant")),O->GetNumberField(TEXT("eyes")),O->GetNumberField(TEXT("attitude"))};
        if (Id<18 && M.Name!=Players[Id].Name) return false;
        if (Id==Person) Names.Add(M.Name,Id);
        Bodies.Add(MoveTemp(M));
    }
    if (Bodies.Num()<32 || Names.FindRef(TEXT("賈母"))!=18) return false;
    const auto& Book=List(World.Literature,TEXT("chapters"));
    if (Book.Num()!=120) return false;
    TArray<FString> Original;
    int32 Total=0;
    for (const auto& V:List(Doc,TEXT("chapters")))
    {
        auto O=V->AsObject();
        FPart P{I(O,TEXT("n")),I(O,TEXT("first")),I(O,TEXT("count")),T(O,TEXT("title")),T(O,TEXT("lead"))};
        if (P.Number!=Chapters.Num()+1 || P.Number>120 || P.Count<1 || P.First!=Total) return false;
        Total+=P.Count;
        Original.Add(T(Book[P.Number-1]->AsObject(),TEXT("body")));
        Chapters.Add(MoveTemp(P));
    }
    if (Chapters.Num()!=120) return false;
    for (const auto& V:List(Doc,TEXT("beats")))
    {
        auto O=V->AsObject();
        FBeat B;
        B.Ch=I(O,TEXT("n"));B.Ordinal=I(O,TEXT("ordinal"));B.Site=I(O,TEXT("site"));
        B.bStaged=O->HasField(TEXT("present"));
        B.Hour=I(O,TEXT("hour"),1);B.Weather=I(O,TEXT("climate"),0);
        B.Mood=I(O,TEXT("mood"),0);B.Feature=I(O,TEXT("feature"),0);
        B.Note=T(O,TEXT("note"));B.Light=I(O,TEXT("light"),0);
        for(const auto& A:List(O,TEXT("present")))
        {
            int32 Person=0;
            if(!A->TryGetNumber(Person) || !Bodies.IsValidIndex(Person) || Person<1 || B.OnStage.Contains(Person))return false;
            B.OnStage.Add(Person);
        }
        if(B.OnStage.Num()>4 || B.Hour<0 || B.Hour>3 || B.Weather<0 || B.Weather>4)return false;
        B.Offset=I(O,TEXT("offset"));B.Units=I(O,TEXT("units"));
        B.Key=T(O,TEXT("key"));B.Location=T(O,TEXT("location"));B.Title=T(O,TEXT("title"));
        B.Setup=T(O,TEXT("setup"));B.Quote=T(O,TEXT("quote"));B.Speaker=T(O,TEXT("speaker"));
        B.After=T(O,TEXT("after"));B.Cue=T(O,TEXT("cue"));B.Limit=T(O,TEXT("limit"));
        if (B.Key.IsEmpty() || Keys.Contains(B.Key) || !Chapters.IsValidIndex(B.Ch-1) ||
            B.Ordinal<1 || B.Ordinal>Chapters[B.Ch-1].Count || Chapters[B.Ch-1].First+B.Ordinal!=Beats.Num()+1 ||
            !World.Sites.IsValidIndex(B.Site) || World.Key(B.Site)!=B.Location ||
            B.Offset<0 || B.Units<1 || B.Units!=B.Quote.Len() ||
            Original[B.Ch-1].Mid(B.Offset,B.Units)!=B.Quote)
        {
            UE_LOG(LogTemp,Error,TEXT("HL_TALE_SOURCE_FAIL %s at %d %d %s site=%s offset=%d len=%d actual=%d"),
                *B.Key,B.Ch,B.Ordinal,*B.Location,*World.Key(B.Site),B.Offset,B.Units,B.Quote.Len());
            return false;
        }
        for (const auto& Role:List(O,TEXT("roles")))
        {
            auto R=Role->AsObject();
            FVoice A{I(R,TEXT("id")),T(R,TEXT("want")),T(R,TEXT("act")),T(R,TEXT("voice"))};
            if (!Players.IsValidIndex(A.Id) || A.Id<1 || B.Role(A.Id) || A.Act.IsEmpty() || A.Reply.IsEmpty() || A.Want.IsEmpty())return false;
            B.Roles.Add(MoveTemp(A));
        }
        if (B.Roles.IsEmpty() && B.Cue.IsEmpty())return false;
        Keys.Add(B.Key,Beats.Num());
        Beats.Add(MoveTemp(B));
    }
    if (Beats.Num()!=Total) return false;
    for (const auto& V:List(Doc,TEXT("tracks")))
    {
        int32 R=Tracks.Num(),Prev=-1;
        TArray<int32> Line;
        for (const auto& W:V->AsArray())
        {
            int32 K=0;
            if (!W->TryGetNumber(K) || K<=Prev || !Beats.IsValidIndex(K) || (R>0 && !Beats[K].Role(R))) return false;
            Line.Add(K);Prev=K;
        }
        if (Line.IsEmpty() || (!R && Line.Num()!=Total))return false;
        Tracks.Add(MoveTemp(Line));
    }
    if (Tracks.Num()!=Players.Num())return false;
    int32 Perspectives=0;
    for(const auto& B:Beats)Perspectives+=B.Roles.Num();
    int32 Found=0;
    for(int32 R=1;R<Tracks.Num();++R)Found+=Tracks[R].Num();
    if (Found!=Perspectives)return false;
    UE_LOG(LogTemp,Display,TEXT("HL_TALE_BOUND chapters=%d scenes=%d views=%d routes=%d people=%d"),Chapters.Num(),Total,Found,Tracks.Num(),Names.Num());
    Recent.SetNum(Players.Num());
    return true;
}

void FRubyTale::Scan(FRubyCabinet& Cabinet)
{
    const int32 Was=Cabinet.Route;
    Latest=INDEX_NONE;
    for(int32 R=0;R<Players.Num();++R)
    {
        Cabinet.UseBook(R);
        auto& H=Recent[R];
        H=FRecent{};
        H.Slot=Cabinet.Newest();
        if(H.Slot>=0)
        {
            const auto& S=Cabinet.Heading[H.Slot];H.Stamp=S.Stamp;H.Name=S.Name;H.Date=S.Date;
            if (Latest<0 || Recent[Latest].Stamp<H.Stamp) Latest=R;
        }
    }
    Cabinet.UseBook(Was);
}
void FRubyTale::Close()
{
    Notice.Reset();Route=INDEX_NONE;Step=Phase=Actor=0;bNear=false;bOverShoulder=true;
    Sheet=ESheet::Index;RestoreShot();
}
void FRubyTale::RestoreShot(){Angle=0.;bLongShot=false;}
FString FRubyTale::TrackName(int32 Index) const
{
    return Index>0 && Players.IsValidIndex(Index)?Players[Index].Name:RubyLex::Text(TEXT("章回全本"));
}
FString FRubyTale::CurrentTitle() const
{
    if (!Active())return FString();
    const auto& B=Beat();
    return bEnglish?FString::Printf(TEXT("Ch. %d   %s"),B.Ch,*B.Title):FString::Printf(TEXT("第%d回　%s"),B.Ch,*B.Title);
}
FString FRubyTale::ActionName() const
{
    if (!Active())return FString();
    return Voice()?Voice()->Act:Beat().Cue;
}
bool FRubyTale::Start(int32 Line,int32 Pos)
{
    if(!Valid(Line,Pos))return false;
    Route=Line;Step=Pos;bNear=false;Phase=0;
    Actor=Route?Line:(FirstVoice()?FirstVoice()->Id:0);
    Sheet=ESheet::Scene;
    RestoreShot();
    return true;
}
void FRubyTale::Record(FRubyEntry& E) const
{
    E.Route=Route;E.bOverShoulder=bOverShoulder;
    if (!Active())return;
    E.Beat=Beat().Key;E.Actor=Actor;E.Phase=Phase;
    const FBeat& Origin=Original(Id());
    E.Name=FString::Printf(TEXT("第%d回　%s"),Origin.Ch,*Origin.Title)+TEXT("　")+E.Name;
    E.District=(Route?(bEnglish?OtherPlayers[Route].Name:Players[Route].Name):FString(TEXT("章回全本")))+TEXT("　")+E.District;
}
bool FRubyTale::Restore(const FRubyEntry& E,bool bApply)
{
    if(E.Route<0)return !Active();
    const int32* Absolute=Keys.Find(E.Beat);
    if (!Absolute || !Tracks.IsValidIndex(E.Route) || E.Phase<0 || E.Phase>2) return false;
    const int32 Next=Tracks[E.Route].Find(*Absolute);
    const FBeat& B=Beats[*Absolute];
    if(Next<0 || (E.Route>0 && E.Actor!=E.Route) || (E.Actor==0?!B.Roles.IsEmpty():!B.Role(E.Actor)) ||
       (E.Phase==2 && Next!=Tracks[E.Route].Num()-1))return false;
    if (bApply)
    {
        Start(E.Route,Next);Actor=E.Actor;Phase=E.Phase;bOverShoulder=E.bOverShoulder;
        Sheet=Phase==2?ESheet::End:ESheet::Scene;
    }
    return true;
}
int32 FRubyTale::StagePerson() const
{
    if(!Active())return Sheet==ESheet::Cast?Select:0;
    if(Sheet==ESheet::End || Phase==2)return Route;
    if(Beat().bStaged)
    {
        const auto& Here=Beat().OnStage;
        const int32 Speaker=Names.FindRef(Beat().Speaker);
        if(Here.IsEmpty())return 0;
        if(Phase==1 && Here.Contains(Speaker))return Speaker;
        if(Here.Contains(Actor))return Actor;
        if(Actor==16 && Here.Contains(31))return 31;
        return Here[0];
    }
    if(Phase==1)
    {
        const int32 Person=Names.FindRef(Beat().Speaker);
        if (Person>0 && !HasPrelude() && !(Beat().Ch==1 && Beat().Ordinal<9))return Person;
    }
    if(Actor)return Actor;
    const int32 Speaker=Names.FindRef(Beat().Speaker);
    if (Speaker>0 && !(Beat().Ch==1 && Beat().Ordinal<9))return Speaker;
    return 0;
}
int32 FRubyTale::DressOf(int32 Person) const
{
    if (!Active() || Person<=0) return Person;
    const auto& B=Beat();
    const int32 Ch=B.Ch;
    int32 Picked=Person;
    if (Person==16 && Ch==1) Picked=31;
    if (Person==13 && Ch>=3 && (Ch!=3 || B.Offset>=5800)) Picked=32;
    if (Person==9 && (Ch==68 || Ch==69)) Picked=33;
    if (Person==18 && Ch==40) Picked=34;
    if (Person==20 && Ch==40) Picked=35;
    if (Ch==49 || Ch==50)
    {
        if(Person==1) Picked=36;
        if(Person==2) Picked=37;
        if(Person==5) Picked=38;
    }
    return Bodies.IsValidIndex(Picked) && Bodies[Picked].Person==Person ? Picked:Person;
}


bool FRubyTale::LoadEnglish(const TSharedPtr<FJsonObject>& Doc)
{
    using namespace RubyTaleData;
    if(!Doc || bEnglish || I(Doc,TEXT("version"))!=1 || Players.Num()!=18 || Chapters.Num()!=120)return false;
    const auto& People=List(Doc,TEXT("cast"));
    const auto& Parts=List(Doc,TEXT("chapters"));
    const auto& Scenes=List(Doc,TEXT("beats"));
    if(People.Num()+1!=Players.Num() || Parts.Num()!=Chapters.Num() || Scenes.Num()!=Beats.Num())return false;
    auto P=Players;auto H=Chapters;auto V=Beats;
    P[0].Name=TEXT("Narrator");P[0].Byname=TEXT("Full Story");
    for(int32 K=1;K<P.Num();++K)
    {
        const auto O=People[K-1]->AsObject();
        if(I(O,TEXT("id"))!=K)return false;
        auto& A=P[K];
        A.Name=T(O,TEXT("name"));A.Byname=T(O,TEXT("byname"));A.Token=T(O,TEXT("token"));A.Invitation=T(O,TEXT("invitation"));
        if(A.Name.IsEmpty() || A.Invitation.IsEmpty())return false;
    }
    for(int32 K=0;K<H.Num();++K)
    {
        const auto O=Parts[K]->AsObject();
        if(I(O,TEXT("n"))!=K+1 || I(O,TEXT("first"))!=H[K].First || I(O,TEXT("count"))!=H[K].Count)return false;
        H[K].Title=T(O,TEXT("title"));H[K].Lead=T(O,TEXT("lead"));
        if(H[K].Title.IsEmpty())return false;
    }
    for(int32 K=0;K<V.Num();++K)
    {
        const auto O=Scenes[K]->AsObject();
        auto& B=V[K];
        if(T(O,TEXT("key"))!=B.Key || I(O,TEXT("offset"))!=B.Offset || I(O,TEXT("units"))!=B.Units ||
           I(O,TEXT("site"))!=B.Site || T(O,TEXT("location"))!=B.Location || I(O,TEXT("n"))!=B.Ch ||
           I(O,TEXT("ordinal"))!=B.Ordinal)return false;
        // Speaker is a canonical cast key. Translate it at the display boundary.
        B.Title=T(O,TEXT("title"));B.Setup=T(O,TEXT("setup"));B.Quote=T(O,TEXT("quote"));
        B.After=T(O,TEXT("after"));B.Cue=T(O,TEXT("cue"));B.Limit=T(O,TEXT("limit"));B.Note=T(O,TEXT("note"));
        if(B.Title.IsEmpty() || B.Quote.IsEmpty())return false;
        const auto& R=List(O,TEXT("roles"));
        if(R.Num()!=B.Roles.Num())return false;
        for(int32 J=0;J<R.Num();++J)
        {
            auto Q=R[J]->AsObject();
            FVoice& Role=B.Roles[J];
            if(I(Q,TEXT("id"))!=Role.Id)return false;
            Role.Want=T(Q,TEXT("want"));Role.Act=T(Q,TEXT("act"));Role.Reply=T(Q,TEXT("voice"));
            if(Role.Reply.IsEmpty()||Role.Act.IsEmpty()||Role.Want.IsEmpty())return false;
        }
    }
    for(int32 K=0;K<V.Num();++K)
    {
        RubyLex::Register(FString::Printf(TEXT("第%d回　%s"),Beats[K].Ch,*Beats[K].Title),
            FString::Printf(TEXT("Ch. %d   %s"),V[K].Ch,*V[K].Title));
    }
    OtherPlayers=MoveTemp(P); OtherChapters=MoveTemp(H); OtherBeats=MoveTemp(V);
    UE_LOG(LogTemp,Display,TEXT("HL_EN_BOUND chapters=%d scenes=%d"),OtherChapters.Num(),OtherBeats.Num());
    return true;
}
void FRubyTale::Language(bool bWanted)
{
    if(bEnglish==bWanted || OtherBeats.IsEmpty())return;
    Swap(Players,OtherPlayers);
    Swap(Chapters,OtherChapters);
    Swap(Beats,OtherBeats);
    bEnglish=bWanted;
}

