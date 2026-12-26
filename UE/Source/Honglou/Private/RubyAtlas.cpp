#include "RubyAtlas.h"
#include "RubyLanguage.h"

#include "RubyAtlasMath.h"
#include "RubyTypography.h"
#include "RubyGlyphRun.h"
#include "Brushes/SlateColorBrush.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontCache.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace RubyMap
{
    using JObject=TSharedPtr<FJsonObject>;
    using JValue=TSharedPtr<FJsonValue>;
    using JArray=TArray<JValue>;
    static const JArray& ArrayOf(const JObject& Source,const TCHAR* Key)
    {
        static const JArray Empty;
        const JArray* Found=nullptr;
        return (Source && Source->TryGetArrayField(Key,Found) && Found) ? *Found : Empty;
    }

    static FString StringOf(const JObject& O,const TCHAR* K)
    {
        FString Result;
        if (O) { O->TryGetStringField(K,Result); }
        return Result;
    }

    static double NumberOf(const JObject& O,const TCHAR* K)
    {
        double Number=0;
        if (O) { O->TryGetNumberField(K,Number); }
        return Number;
    }

    static FString Join(const JArray& Items)
    {
        TArray<FString> Parts;
        for (const JValue& J : Items)
        {
            if (J && J->Type==EJson::String) { Parts.Add(J->AsString()); }
        }
        return FString::Join(Parts,TEXT("、"));
    }

    static FString Cut(const FString& Text,int32 Count)
    {
        if (Text.Len()<=Count) { return Text; }
        int32 End=Count-1;
        if (End>0 && Text[End-1]>=0xd800 && Text[End-1]<=0xdbff) { --End; }
        return Text.Left(End)+TEXT("…");
    }

    struct FAtlasEntry
    {
        FString Title,Area,Type,Address,Description,Head,HeadEnglish,Keywords;
        TArray<int32> Sources;
        Point Target;
        Footprint Bounds;
        bool bRoom=false,bFast=false,bMain=false,bKnown=false;
    };

    struct FBookHint
    {
        int32 Chapter=0;
        FString Hint,EnglishHint,Keyword,Paragraph;
        int32 Number=0;
    };

    struct FRegion { const TCHAR* Name; V Position; };
    static constexpr FRegion Districts[]={
        {TEXT("大觀園"),{0,-86}}, {TEXT("榮國府"),{-142,211}}, {TEXT("寧國府"),{112,191}},
        {TEXT("京城"),{336,18}}, {TEXT("京郊"),{8,-441}}, {TEXT("外省"),{-590,-75}},
        {TEXT("姑蘇"),{298,589}}, {TEXT("金陵"),{-330,586}}, {TEXT("江南"),{0,612}}, {TEXT("仙境"),{592,25}}
    };
    static constexpr int32 ResultsPerPage=5;
    enum class EPanelExit { Back, Read, Tours };
    struct FStair { V Start, End; double Width; };
    struct FDoorMark { Footprint Box; bool bOpen; };
    struct FFurnishing { V At; FString Mark; int32 Layer; };
    struct FChoice { int32 Id; double Rank; };
    class SAtlasWindow;
}

struct FRubyAtlasState
{
    FRubyAtlas* Host=nullptr;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakPtr<RubyMap::SAtlasWindow> Widget;
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Survey;
    TArray<RubyMap::FAtlasEntry> Sites;
    TArray<RubyMap::FBookHint> Citations;
    TArray<RubyMap::Footprint> Houses,Structure,Windows;
    TArray<RubyMap::FDoorMark> Doors;
    TArray<RubyMap::FFurnishing> Furnishings;
    TArray<RubyMap::FStair> Stairs;
    TArray<int32> Priority,Secondary,Rest;
    TMap<TCHAR,TCHAR> Equiv;
    TMap<uint32,TCHAR> RareEquiv;
    TArray<RubyMap::FChoice> Results;
    TArray<bool> Matches;
    HonglouWalk::Pose Player;
    RubyMap::View View;
    int32 SiteCount=0, Selection=INDEX_NONE, Group=0, Page=0, RoomAtPlayer=INDEX_NONE;
    int32 Pin=INDEX_NONE;
    double SavedZoom=2.28, Distance=0.;
    bool bTarget=false;
    FString Filter,Query,Notice;
    RubyMap::Point Target;
    FRubyAtlas::FTrace Preview;
    TFunction<void()> Refresh;

    FString Fold(const FString& S) const
    {
        FString Out;
        Out.Reserve(S.Len());
        for (int32 I=0;I<S.Len();++I)
        {
            const TCHAR C=S[I];
            if (C>=0xd800 && C<=0xdbff && I+1<S.Len())
            {
                if (const TCHAR* Form=RareEquiv.Find((uint32(C)<<16)|uint32(S[I+1])))
                {
                    Out.AppendChar(*Form);++I;
                    continue;
                }
            }
            if (FCString::Strchr(TEXT(" 　，。？！、•·．《》〈〉／—-【】「」『』\r\n\t"),C)) { continue; }
            if (const TCHAR* Found=Equiv.Find(C)) { Out.AppendChar(*Found); }
            else { Out.AppendChar(FChar::ToLower(C)); }
        }
        return Out;
    }

    bool ReadTexture()
    {
        UTexture2D* Asset=nullptr;
        if (FPackageName::DoesPackageExist(TEXT("/Game/Honglou/Atlas/T_RubyMap")))
        {
            Asset=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Honglou/Atlas/T_RubyMap.T_RubyMap"));
        }
        if (!Asset)
        {
            const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Honglou/Data/MapBase.png"));
            Asset=FImageUtils::ImportFileAsTexture2D(File);
        }
        if (!Asset)
        {
            UE_LOG(LogTemp, Error, TEXT("Honglou atlas: missing T_RubyMap and MapBase.png"));
            return false;
        }
        Texture.Reset(Asset);
        Survey.SetResourceObject(Asset);
        Survey.DrawAs=ESlateBrushDrawType::Image;
        Survey.Tiling=ESlateBrushTileType::NoTile;
        return true;
    }

    bool Load(const RubyMap::JObject& Garden,const RubyMap::JObject& Plan,const RubyMap::JObject& Library)
    {
        using namespace RubyMap;
        const JArray& Marks=ArrayOf(Garden,TEXT("places"));
        const JArray& Rooms=ArrayOf(Garden,TEXT("rooms"));
        const JArray& Info=ArrayOf(Library,TEXT("roominfo"));
        const JArray& Ref=ArrayOf(Library,TEXT("refs"));
        const JArray& Study=ArrayOf(Library,TEXT("roomstudy"));
        if (Marks.IsEmpty() || Marks.Num()!=Ref.Num() || Rooms.Num()!=Info.Num() || Study.Num()!=Rooms.Num()) { return false; }
        const JObject* Table=nullptr;
        if (Library->TryGetObjectField(TEXT("norm"),Table) && Table && Table->IsValid())
        {
            for (const auto& Pair : (*Table)->Values)
            {
                const FString Value=Pair.Value->AsString();
                if (Pair.Key.Len()==1 && Value.Len()==1) { Equiv.Add(GetData(Pair.Key)[0],Value[0]); }
                else if(Pair.Key.Len()==2 && Value.Len()==1 && GetData(Pair.Key)[0]>=0xd800 && GetData(Pair.Key)[0]<=0xdbff)
                {
                    RareEquiv.Add((uint32(GetData(Pair.Key)[0])<<16)|uint32(GetData(Pair.Key)[1]),Value[0]);
                }
            }
        }

        TArray<TArray<FString>> Paragraphs;
        for (const JValue& Book : ArrayOf(Library,TEXT("chapters")))
        {
            auto& Lines=Paragraphs.AddDefaulted_GetRef();
            StringOf(Book->AsObject(),TEXT("body")).ParseIntoArray(Lines,TEXT("\n"),false);
            for (FString& S : Lines) { S=Fold(S); }
        }
        for (const JValue& Item : ArrayOf(Library,TEXT("notes")))
        {
            const JObject O=Item->AsObject();
            FBookHint& Hint=Citations.AddDefaulted_GetRef();
            Hint.Chapter=static_cast<int32>(NumberOf(O,TEXT("n")));
            const int32 Para=static_cast<int32>(NumberOf(O,TEXT("para")))-1;
            if (!Paragraphs.IsValidIndex(Hint.Chapter-1) || !Paragraphs[Hint.Chapter-1].IsValidIndex(Para)) { return false; }
            Hint.Number=Para+1;
            Hint.Paragraph=Paragraphs[Hint.Chapter-1][Para];
            const FString Anchor=StringOf(O,O->HasField(TEXT("text"))?TEXT("text"):TEXT("anchor"));
            Hint.Hint=FString::Printf(TEXT("第%d回　%s"),Hint.Chapter,*Cut(Anchor.Replace(TEXT("\n"),TEXT("　")),28));
            Hint.Keyword=Fold(StringOf(O,TEXT("title"))+TEXT("|")+StringOf(O,TEXT("name"))+
                TEXT("|")+StringOf(O,TEXT("notes"))+TEXT("|")+Join(ArrayOf(O,TEXT("props")))+TEXT("|")+Anchor);
            Hint.Keyword+=Fold(TEXT("|")+RubyLex::Name(StringOf(O,TEXT("title")))+TEXT("|")+RubyLex::Name(StringOf(O,TEXT("name")))+
                TEXT("|")+RubyLex::Name(StringOf(O,TEXT("notes")))+TEXT("|")+RubyLex::EnglishText(Join(ArrayOf(O,TEXT("props")))));
        }
        const TSet<FString> Primary={TEXT("瀟湘館"),TEXT("沁芳亭"),TEXT("蘅蕪苑"),TEXT("櫳翠庵"),TEXT("稻香村"),
            TEXT("怡紅院"),TEXT("藕香榭"),TEXT("秋爽齋"),TEXT("省親別墅牌坊"),TEXT("大觀園"),TEXT("寧國府大門"),
            TEXT("榮國府大門"),TEXT("賈母正房"),TEXT("榮禧堂"),TEXT("天香樓"),TEXT("梨香院"),TEXT("會芳園"),
            TEXT("太虛幻境牌坊"),TEXT("青埂峰"),TEXT("揚州"),TEXT("甄士隱宅"),TEXT("石頭城"),TEXT("京城北門"),
            TEXT("鐵檻寺"),TEXT("平安州"),TEXT("京城"),TEXT("度石入夢"),TEXT("循花入夢"),TEXT("蘆雪庭"),
            TEXT("葫蘆廟"),TEXT("凸碧山莊"),TEXT("暖香塢"),TEXT("滴翠亭")};
        SiteCount=Marks.Num();
        Sites.Reserve(SiteCount+Rooms.Num());
        const auto Attach=[this](FAtlasEntry& E,const JArray& Refs)
        {
            for (const JValue& J : Refs)
            {
                const int32 Index=static_cast<int32>(J->AsNumber());
                if (Citations.IsValidIndex(Index)) { E.Sources.AddUnique(Index); }
            }
        };
        for (int32 I=0; I<SiteCount; ++I)
        {
            const JObject O=Marks[I]->AsObject();
            FAtlasEntry& E=Sites.AddDefaulted_GetRef();
            E.Title=StringOf(O,TEXT("name"));
            E.Head=Fold(E.Title);
            E.Area=StringOf(O,TEXT("area"));
            E.Type=StringOf(O,TEXT("kind"));
            E.Description=StringOf(O,TEXT("desc"));
            E.Target={NumberOf(O,TEXT("x")),NumberOf(O,TEXT("z")),static_cast<int32>(NumberOf(O,TEXT("level")))};
            E.bMain=Primary.Contains(E.Title);
            O->TryGetBoolField(TEXT("fast"),E.bFast);
            E.HeadEnglish=Fold(RubyLex::Name(E.Title));
            E.Keywords=Fold(TEXT("|")+E.Title+TEXT("|")+E.Area+E.Title+TEXT("|")+E.Type+TEXT("|")+E.Description+TEXT("|"))+
                E.HeadEnglish+Fold(TEXT("|")+RubyLex::Name(E.Area)+TEXT("|")+RubyLex::Name(E.Type)+TEXT("|")+RubyLex::EnglishText(E.Description)+TEXT("|"));
            for (const JValue& J : ArrayOf(O,TEXT("alias")))
            {
                E.Keywords+=Fold(J->AsString())+TEXT("|")+Fold(RubyLex::Name(J->AsString()))+TEXT("|");
                if (E.Address.IsEmpty()) { E.Address=TEXT("又稱")+J->AsString(); }
            }
            Attach(E,Ref[I]->AsArray());
            if (E.bMain) { Priority.Add(I); }
            else if (E.bFast) { Secondary.Add(I); }
            else { Rest.Add(I); }
        }
        for (int32 I=0; I<Rooms.Num(); ++I)
        {
            const JObject O=Rooms[I]->AsObject();
            const JArray& T=ArrayOf(O,TEXT("target"));
            const JArray& Meta=Info[I]->AsArray();
            if (T.Num()<3 || Meta.Num()<4) { return false; }
            int32 Owner=static_cast<int32>(Meta[1]->AsNumber());
            if (Owner<0) { Owner=static_cast<int32>(Meta[2]->AsNumber()); }
            if (Owner<0 || Owner>=SiteCount) { return false; }
            FAtlasEntry& E=Sites.AddDefaulted_GetRef();
            E.bRoom=true;
            E.Title=StringOf(O,TEXT("name"));
            E.Head=Fold(E.Title);
            E.Area=Sites[Owner].Area;
            E.Type=Meta[0]->AsString();
            E.Target={T[0]->AsNumber(),T[2]->AsNumber(),static_cast<int32>(NumberOf(O,TEXT("level")))};
            E.Bounds={{NumberOf(O,TEXT("x")),NumberOf(O,TEXT("z"))},NumberOf(O,TEXT("w")),NumberOf(O,TEXT("d")),
                NumberOf(O,TEXT("r")),E.Target.Level};
            const FString Contents=Join(Meta[3]->AsArray());
            E.Address=StringOf(O,TEXT("building"));
            E.Description=E.Address+(Contents.IsEmpty()?FString():TEXT("　·　")+Contents);
            E.HeadEnglish=Fold(RubyLex::Name(E.Title));
            E.Keywords=Fold(TEXT("|")+E.Title+TEXT("|")+E.Area+E.Title+TEXT("|")+E.Type+TEXT("|")+E.Description+TEXT("|"))+
                E.HeadEnglish+Fold(TEXT("|")+RubyLex::Name(E.Area)+TEXT("|")+RubyLex::Name(E.Type)+TEXT("|")+RubyLex::EnglishText(E.Description)+TEXT("|"));
            Attach(E,ArrayOf(Study[I]->AsObject(),TEXT("direct")));
        }
        for (const JValue& J : ArrayOf(Plan,TEXT("structure")))
        {
            const JArray& A=J->AsArray();
            if (A.Num()<6) { return false; }
            Structure.Add(Footprint{{A[1]->AsNumber(),A[2]->AsNumber()},A[3]->AsNumber(),A[4]->AsNumber(),
                A[5]->AsNumber(),static_cast<int>(A[0]->AsNumber())});
        }
        for (const JValue& J : ArrayOf(Plan,TEXT("houses")))
        {
            const JArray& A=J->AsArray();
            if (A.Num()<7) { return false; }
            Houses.Add(Footprint{{A[1]->AsNumber(),A[2]->AsNumber()},A[3]->AsNumber()+.78,A[4]->AsNumber()+.71,
                A[5]->AsNumber(),static_cast<int>(A[6]->AsNumber())});
        }
        for (const JValue& J : ArrayOf(Plan,TEXT("stairs")))
        {
            const JArray& A=J->AsArray();
            if (A.Num()<4 || A[3]->AsArray().Num()<2) { return false; }
            const JArray& B=A[3]->AsArray()[0]->AsArray();
            const JArray& C=A[3]->AsArray()[1]->AsArray();
            if (B.Num()<2 || C.Num()<2) { return false; }
            Stairs.Add(FStair{{B[0]->AsNumber(),B[1]->AsNumber()},{C[0]->AsNumber(),C[1]->AsNumber()},A[2]->AsNumber()});
        }
        for (const JValue& J : ArrayOf(Garden,TEXT("doors")))
        {
            const JObject O=J->AsObject();
            bool bOpen=false;
            O->TryGetBoolField(TEXT("open"),bOpen);
            Doors.Add(FDoorMark{{{NumberOf(O,TEXT("x")),NumberOf(O,TEXT("z"))},NumberOf(O,TEXT("w")),.22,
                NumberOf(O,TEXT("r")),static_cast<int>(NumberOf(O,TEXT("level")))},bOpen});
        }
        for (const JValue& J : ArrayOf(Garden,TEXT("windows")))
        {
            const JArray& A=J->AsArray();
            if (A.Num()<7) { return false; }
            Windows.Add(Footprint{{A[0]->AsNumber(),A[2]->AsNumber()},A[3]->AsNumber(),.119,
                A[5]->AsNumber(),static_cast<int>(A[6]->AsNumber())});
        }
        const TMap<FString,FString> Symbols={{TEXT("bed"),TEXT("床")},{TEXT("bed_plain"),TEXT("床")},
            {TEXT("couch"),TEXT("榻")},{TEXT("desk"),TEXT("案")},{TEXT("desk_plain"),TEXT("案")},
            {TEXT("desk_marble"),TEXT("案")},{TEXT("stove"),TEXT("灶")},{TEXT("books"),TEXT("書")},
            {TEXT("altar"),TEXT("供")},{TEXT("altar_ding"),TEXT("鼎")},{TEXT("wardrobe"),TEXT("櫃")},
            {TEXT("table"),TEXT("桌")},{TEXT("screen"),TEXT("屏")},{TEXT("tea"),TEXT("几")},
            {TEXT("barrel"),TEXT("桶")},{TEXT("floor_vase"),TEXT("瓶")},{TEXT("chest"),TEXT("箱")},
            {TEXT("shelf"),TEXT("架")},{TEXT("rice"),TEXT("米")},{TEXT("rack"),TEXT("架")},
            {TEXT("jar"),TEXT("甕")},{TEXT("plant"),TEXT("盆")},{TEXT("basin"),TEXT("盥")},
            {TEXT("dresser"),TEXT("妝")},{TEXT("dining"),TEXT("席")},{TEXT("kitchen"),TEXT("廚")},
            {TEXT("mirror"),TEXT("鏡")},{TEXT("divider"),TEXT("隔")},{TEXT("chair"),TEXT("椅")},
            {TEXT("stool"),TEXT("凳")}};
        for (const JValue& J : ArrayOf(Garden,TEXT("features")))
        {
            const JObject O=J->AsObject();
            if (StringOf(O,TEXT("kind"))!=TEXT("object")) { continue; }
            if (const FString* Mark=Symbols.Find(StringOf(O,TEXT("name"))))
            {
                Furnishings.Add(FFurnishing{{NumberOf(O,TEXT("x")),NumberOf(O,TEXT("z"))},*Mark,
                    static_cast<int32>(NumberOf(O,TEXT("level")))});
            }
        }
        return !Structure.IsEmpty() && ReadTexture();
    }


    int32 Room(RubyMap::V P,int32 Layer) const
    {
        int32 Best=INDEX_NONE;
        double Score=1.e30;
        for (int32 I=SiteCount; I<Sites.Num(); ++I)
        {
            const auto& E=Sites[I];
            if (E.Target.Level!=Layer || !E.Bounds.Contains(P)) { continue; }
            const double D=(E.Bounds.Center-P).Length();
            if (D<Score) { Best=I; Score=D; }
        }
        return Best;
    }

    void Search()
    {
        using namespace RubyMap;
        const FString Needle=Fold(Query.TrimStartAndEnd());
        const int32 Chapter=Needle.Len()<=3 && Needle.IsNumeric()?FCString::Atoi(*Needle):0;
        const bool bByChapter=Chapter>=1 && Chapter<=120;
        const FString Exact=TEXT("|")+Needle+TEXT("|");
        Matches.Init(false,Citations.Num());
        for (int32 N=0; N<Citations.Num(); ++N)
        {
            const FBookHint& Hint=Citations[N];
            Matches[N]=bByChapter ? Hint.Chapter==Chapter : (Needle.IsEmpty() ||
                Hint.Keyword.Contains(Needle,ESearchCase::CaseSensitive) || Hint.Paragraph.Contains(Needle,ESearchCase::CaseSensitive));
        }
        Results.Reset();
        Page=0;
        for (int32 Id=0; Id<Sites.Num(); ++Id)
        {
            const FAtlasEntry& E=Sites[Id];
            if (!Filter.IsEmpty() && E.Area!=Filter) { continue; }
            if ((Group==1 && !E.bFast) || (Group==2 && !E.bKnown) || (Group==3 && !E.bRoom) ||
                (Group==4 && E.Sources.IsEmpty())) { continue; }
            if (E.bRoom && Group==0 && Needle.IsEmpty()) { continue; }
            int32 Weight=0;
            if (!Needle.IsEmpty())
            {
                if (!bByChapter && (E.Head==Needle || E.HeadEnglish==Needle)) { Weight=0; }
                else if (!bByChapter && E.Keywords.Contains(Exact,ESearchCase::CaseSensitive)) { Weight=1; }
                else if (!bByChapter && (E.Head.Contains(Needle,ESearchCase::CaseSensitive)||E.HeadEnglish.Contains(Needle,ESearchCase::CaseSensitive))) { Weight=2; }
                else if (!bByChapter && E.Keywords.Contains(Needle,ESearchCase::CaseSensitive)) { Weight=3; }
                else
                {
                    bool bFound=false;
                    for (const int32 Ref : E.Sources)
                    {
                        if (Matches[Ref]) { bFound=true; break; }
                    }
                    if (!bFound) { continue; }
                    Weight=bByChapter?0:4;
                }
                if (E.bRoom && Group!=3) { Weight+=2; }
            }
            const double D=(V::Pair(Player.At)-V::Pair(E.Target)).Length();
            Results.Add(FChoice{Id,D+4000.*Weight+(Needle.IsEmpty() && E.bFast?-3.3:0.)});
        }
        Results.Sort([](const FChoice& A,const FChoice& B){ return A.Rank==B.Rank ? A.Id<B.Id : A.Rank<B.Rank; });
    }

    int32 PageCount() const
    {
        return FMath::Max(1,(Results.Num()+RubyMap::ResultsPerPage-1)/RubyMap::ResultsPerPage);
    }

    void UpdateDistance()
    {
        Distance=0.;
        for (size_t I=1; I<Preview.size(); ++I)
        {
            Distance+=std::hypot(Preview[I-1].X-Preview[I].X,Preview[I-1].Z-Preview[I].Z);
        }
    }

    void MakeRoute()
    {
        Preview.clear();
        Notice.Reset();
        if (Host && Host->Route && bTarget)
        {
            Preview=Host->Route(Player.At,Target);
            if (Preview.empty()) { Notice=RubyLex::English()?TEXT("No walking route to this point."):TEXT("此處暫無步行路線。"); }
        }
        if (bTarget && !CanJump())
            Notice=RubyLex::English()?TEXT("No safe landing here. Pick a clear spot."):TEXT("這裡無法安全落腳，請改選空地。");
        UpdateDistance();
    }

    void ClearSelection()
    {
        Selection=INDEX_NONE;
        bTarget=false;
        Preview.clear();
        Distance=0.;
        Notice.Reset();
    }

    void Select(int32 Id,bool bCenter)
    {
        if (!Sites.IsValidIndex(Id)) { ClearSelection(); return; }
        Selection=Id;
        bTarget=true;
        const auto& Entry=Sites[Id];
        Target=Entry.Target;
        if (bCenter)
        {
            const double Scale=Entry.bRoom ? std::max(View.Zoom,20.) : std::clamp(View.Zoom,2.42,5.);
            View.Place(RubyMap::V::Pair(Target),Scale,Target.Level);
        }
        MakeRoute();
    }

    void Home()
    {
        View.Place(RubyMap::V::Pair(Player.At),RoomAtPlayer>=0 ? 17. : 3.25,Player.At.Level);
        Filter.Reset();
        Search();
    }

    void Enter(int32 Id)
    {
        using namespace RubyMap;
        if (!Host) { return; }
        Player=Host->GetPose ? Host->GetPose() : HonglouWalk::Pose{};
        Pin=Host->GetPin ? Host->GetPin() : Pin;
        if (!Sites.IsValidIndex(Pin)) { Pin=INDEX_NONE; }
        for (int32 I=0; I<Sites.Num(); ++I) { Sites[I].bKnown=Host->Visited && Host->Visited(I); }
        RoomAtPlayer=Room(V::Pair(Player.At),Player.At.Level);
        View.Place(V::Pair(Player.At),RoomAtPlayer>=0 ? std::max(SavedZoom,13.) : SavedZoom,Player.At.Level);
        Query.Reset(); Filter.Reset(); Notice.Reset(); Group=0;
        Search();
        ClearSelection();
        if (Id!=INDEX_NONE) { Select(Id,true); return; }
        if (Host->GetRoute) { Preview=Host->GetRoute(); }
        if (!Preview.empty())
        {
            Selection=Host->GetGoal ? Host->GetGoal() : INDEX_NONE;
            if (Selection!=INDEX_NONE && !Sites.IsValidIndex(Selection)) { ClearSelection(); return; }
            bTarget=true;
            Target=Selection==INDEX_NONE ? Preview.back() : Sites[Selection].Target;
            UpdateDistance();
            return;
        }
        int32 Initial=Pin>=0 ? Pin : RoomAtPlayer;
        if (Initial<0 && !Results.IsEmpty()) { Initial=Results[0].Id; }
        Select(Initial,false);
    }

    void Pick(RubyMap::Point P,bool bFree)
    {
        using namespace RubyMap;
        // A failed pick must never leave T armed for the previous location.
        ClearSelection();
        if (P.Level<0 || P.Level>1 || !Land.Contains(V::Pair(P)))
        {
            Notice=RubyLex::English()?TEXT("Outside the map."):TEXT("此處超出輿圖範圍。");
            return;
        }
        if (!bFree && View.Zoom>7.32)
        {
            const int32 RoomId=Room(V::Pair(P),P.Level);
            if (RoomId>=0) { Select(RoomId,false); return; }
        }
        if (!Host || !Host->Nearest) { Notice=RubyLex::English()?TEXT("No walking surface found."):TEXT("此處尚未連接步行路網。"); return; }
        const auto Floor=Host->Nearest(P,std::clamp(9./View.Zoom,.72,3.));
        if (!Floor || Floor->Level!=P.Level) { Notice=TEXT("無可站立的地面，請改選門前或走道。"); return; }
        bTarget=true;
        Target=*Floor;
        MakeRoute();
    }

    bool CanJump() const
    {
        return bTarget && Host && Host->Teleport && Host->CanTeleport && Host->CanTeleport(Selection,Target);
    }

    void EndPanel(RubyMap::EPanelExit Action)
    {
        if (!Host) { return; }
        const int32 Id=Selection;
        TFunction<void(int32)> Read=Host->OnRead;
        TFunction<void()> Tours=Host->OnTours;
        Host->Close();
        if (Action==RubyMap::EPanelExit::Read && Read && Id>=0) { Read(Id); }
        if (Action==RubyMap::EPanelExit::Tours && Tours) { Tours(); }
    }
};

namespace RubyMap
{
    static FLinearColor Dye(uint32 C,float Alpha=1.f)
    {
        FLinearColor Color=FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(C>>16),
            static_cast<uint8>(C>>8),static_cast<uint8>(C)));
        Color.A=Alpha;
        return Color;
    }

    static const FLinearColor Pine=Dye(0x153b38);
    static const FLinearColor Jade=Dye(0x28655a);
    static const FLinearColor Ink=Dye(0x273c34);
    static const FLinearColor Seal=Dye(0xa53e2d);
    static const FLinearColor Dust=Dye(0x71634b);
    static const FLinearColor Gold=Dye(0xc6a66b);
    static const FLinearColor Silk=Dye(0xf1e6cb);
    static const FLinearColor Ivory=Dye(0xfff2d6);
    static const FLinearColor Sun=Dye(0xffdb92);
    static const FLinearColor Pale=Dye(0xe8dbbc);
    static const FLinearColor Brown=Dye(0x896141);
    static FVector2f Screen(V P) { return FVector2f(static_cast<float>(P.X),static_cast<float>(P.Z)); }

    // Map painter. The caller sets the widget clipping, so all primitives,
    // including the label hit regions, share the same viewport transform.
    struct FInk
    {
        const FGeometry& Geometry;
        FSlateWindowElementList& Elements;
        int32 Layer;
        const FSlateBrush* White=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

        FPaintGeometry Geom(R Box) const
        {
            return Geometry.ToPaintGeometry(Screen({Box.W,Box.H}),FSlateLayoutTransform(Screen({Box.X,Box.Z})));
        }
        void Fill(R Box,FLinearColor Color,const FSlateBrush* Brush=nullptr) const
        {
            if (Box.W<=0 || Box.H<=0) { return; }
            FSlateDrawElement::MakeBox(Elements,Layer,Geom(Box),Brush ? Brush : White,ESlateDrawEffect::None,Color);
        }
        void Turn(R Box,double Angle,FLinearColor Color) const
        {
            if (std::abs(Angle)<.00001) { Fill(Box,Color); return; }
            FSlateDrawElement::MakeRotatedBox(Elements,Layer,Geom(Box),White,ESlateDrawEffect::None,
                static_cast<float>(Angle),TOptional<FVector2f>(),FSlateDrawElement::ERotationSpace::RelativeToElement,Color);
        }
        void Path(std::initializer_list<V> Points,FLinearColor Color,float Thickness=1.f) const
        {
            TArray<FVector2f> Vertices;
            Vertices.Reserve(static_cast<int32>(Points.size()));
            for (V P : Points) { Vertices.Add(Screen(P)); }
            FSlateDrawElement::MakeLines(Elements,Layer,Geometry.ToPaintGeometry(),MoveTemp(Vertices),ESlateDrawEffect::None,
                Color,true,Thickness);
        }
        void Edge(R Box,FLinearColor Color,float Width=1.f) const
        {
            Path({{Box.X,Box.Z},{Box.X+Box.W,Box.Z},{Box.X+Box.W,Box.Z+Box.H},{Box.X,Box.Z+Box.H},{Box.X,Box.Z}},Color,Width);
        }
        void Ring(V C,double Radius,FLinearColor Color,float Thickness=1.5f) const
        {
            TArray<FVector2f> Points;
            Points.Reserve(25);
            for (int I=0; I<=24; ++I)
            {
                const double A=I*(6.283185307179586/24.);
                Points.Add(Screen(C+V{std::cos(A),std::sin(A)}*Radius));
            }
            FSlateDrawElement::MakeLines(Elements,Layer,Geometry.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Color,true,Thickness);
        }
        void Diamond(V Center,double Radius,FLinearColor Color) const
        {
            Turn(R::Around(Center,1.4142*Radius,1.4142*Radius),.785398163,Color);
        }
        V Measure(const FString& Text,const FSlateFontInfo& Font) const
        {
            const auto Size=RubyGlyphRun::Measure(Text,Font);
            return {static_cast<double>(Size.X),static_cast<double>(Size.Y)};
        }
        void TextAt(V Center,const FString& Source,int32 Size,FLinearColor Color,bool bBrush=false) const
        {
            const FString Text=RubyLex::Text(Source);
            const FSlateFontInfo Font=bBrush && !RubyLex::English() ? FRubyTypography::Brush(Size) : FRubyTypography::Text(Size);
            const V D=Measure(Text,Font);
            RubyGlyphRun::Draw(Elements,Layer,Geom(R::Around(Center,D.X,D.Z)),Text,Font,ESlateDrawEffect::None,Color);
        }
        void Shape(const Footprint& Box,const View& Camera,FLinearColor Color) const
        {
            Turn(R::Around(Camera.Pixel(Box.Center),std::max(1.2,Box.Width*Camera.Zoom),
                std::max(1.2,Box.Depth*Camera.Zoom)),-Box.Angle,Color);
        }
    };


    struct FMarkHit { R Box; int32 Id; };
    enum EChartTarget : int32 { NoHit=-1, Plus=-3, Minus=-4, FitAll=-5, Ground=-6, Upper=-7, PlayerHere=-8, DistrictFirst=-100 };

    class SGroundPlan final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SGroundPlan) {}
            SLATE_ARGUMENT(TSharedPtr<FRubyAtlasState>, Model)
        SLATE_END_ARGS()
        void Construct(const FArguments& In)
        {
            Data=In._Model;
            SetClipping(EWidgetClipping::ClipToBoundsAlways);
        }
        virtual bool SupportsKeyboardFocus() const override { return true; }
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1020.,872.); }

        void Refresh()
        {
            Hot=NoHit;
            Invalidate(EInvalidateWidgetReason::Paint);
        }

        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
            FSlateWindowElementList& Elements,int32 LayerId,const FWidgetStyle&,bool) const override
        {
            FInk Pen{G,Elements,LayerId};
            auto& Cam=Data->View;
            const auto Size=G.GetLocalSize();
            Cam.Size={static_cast<double>(Size.X),static_cast<double>(Size.Y)};
            Cam.Clamp();
            Hits.Reset(); Reserved.Reset();
            const R Frame=Cam.Screen();
            Pen.Fill(Frame,Dye(0xdac8a1));
            const V A=Cam.Pixel({Land.X,Land.Z}), B=Cam.Pixel({Land.X+Land.W,Land.Z+Land.H});
            const V Lo{std::max(A.X,0.),std::max(A.Z,0.)}, Hi{std::min(B.X,Frame.W),std::min(B.Z,Frame.H)};
            if (Hi.X>Lo.X && Hi.Z>Lo.Z)
            {
                const V WorldExtent=B-A;
                const V U{(Lo.X-A.X)/WorldExtent.X,(Lo.Z-A.Z)/WorldExtent.Z};
                const V W{(Hi.X-A.X)/WorldExtent.X,(Hi.Z-A.Z)/WorldExtent.Z};
                Data->Survey.SetUVRegion(FBox2f(Screen(U),Screen(W)));
                Pen.Fill({Lo.X,Lo.Z,Hi.X-Lo.X,Hi.Z-Lo.Z},FLinearColor::White,&Data->Survey);
            }
            ++Pen.Layer;
            if (Cam.Layer==1) { Pen.Fill(Frame,Dye(0xefe4c7,.65f)); }
            else if (Cam.Zoom<1.1) { Pen.Fill(Frame,Dye(0xefe4c7,.093f)); }
            Interiors(Pen);
            Route(Pen);
            const V Visitor=Cam.Pixel(V::Pair(Data->Player.At));
            Reserved.Add(R::Around(Visitor,44,44));
            Reserved.Add(R{6,8,171,48});
            Reserved.Add(R{Frame.W-77,8,74,240});
            Reserved.Add(R{7,Frame.H-63,255,57});
            Reserved.Add(R{Frame.W-146,Frame.H-70,144,66});
            if (Data->Sites.IsValidIndex(Data->Pin))
            {
                const auto& Pin=Data->Sites[Data->Pin];
                const V P=Cam.Pixel(V::Pair(Pin.Target));
                if (Pin.Target.Level==Cam.Layer && Frame.Contains(P))
                {
                    Pen.Ring(P,15,Ivory,5.f); Pen.Ring(P,15,Seal,2.5f);
                }
            }
            ++Pen.Layer;
            if (Data->Selection>=0) { Spot(Pen,Data->Selection); }
            if (Hot>=0 && Hot!=Data->Selection) { Spot(Pen,Hot); }
            if (Cam.Zoom<1.2 && Cam.Layer==0)
            {
                for (int32 I=0; I<static_cast<int32>(UE_ARRAY_COUNT(Districts)); ++I)
                {
                    const FString Text=Districts[I].Name;
                    const V Center=Cam.Pixel(Districts[I].Position);
                    const R Region=R::Around(Center,RubyLex::English()?Pen.Measure(RubyLex::Name(Text),FRubyTypography::Text(18)).X+24.:Text.Len()*24.+27.,38.);
                    if (!Clear(Region)) { continue; }
                    const int32 Id=DistrictFirst-I;
                    Pen.Fill(Region,(Hot==Id || Data->Filter==Text)?Seal:Pine);
                    Pen.Edge(Region.Grow(-2.5),Gold);
                    Pen.TextAt(Center,Text,18,Ivory,true);
                    Reserved.Add(Region.Grow(4));
                    Hits.Add(FMarkHit{Region,Id});
                }
            }
            if (Cam.Zoom>=.8 || Cam.Layer==1)
            {
                if (Cam.Zoom>=9. || Cam.Layer==1)
                {
                    for (int32 I=Data->SiteCount; I<Data->Sites.Num(); ++I)
                    {
                        if (I!=Data->Selection && I!=Hot) { Spot(Pen,I); }
                    }
                }
                const auto Pass=[this,&Pen](const TArray<int32>& Items)
                {
                    for (int32 I : Items) { if (I!=Data->Selection && I!=Hot) { Spot(Pen,I); } }
                };
                Pass(Data->Priority); Pass(Data->Secondary);
                if (Cam.Zoom>3.21 || Cam.Layer==1) { Pass(Data->Rest); }
            }
            if (Cam.Zoom>32.)
            {
                for (const auto& Object : Data->Furnishings)
                {
                    if (Object.Layer!=Cam.Layer) { continue; }
                    const V P=Cam.Pixel(Object.At);
                    const R Marker=R::Around(P,RubyLex::English()?Pen.Measure(RubyLex::Name(Object.Mark),FRubyTypography::Text(11)).X+8.:21.,21);
                    if (Clear(Marker))
                    {
                        Pen.Fill(Marker,Dye(0xf9efd4,.92f));
                        Pen.TextAt(P,Object.Mark,11,Ink);
                        Reserved.Add(Marker);
                    }
                }
            }
            ++Pen.Layer;
            if (Data->Selection<0 && Data->bTarget && Data->Target.Level==Cam.Layer)
            {
                const V P=Cam.Pixel(V::Pair(Data->Target));
                Pen.Diamond(P,14,Ivory); Pen.Diamond(P,10,Seal); Pen.Diamond(P,4,Ivory);
            }
            if (Frame.Grow(-5.).Contains(Visitor))
            {
                const V Fwd{-std::sin(Data->Player.Yaw),-std::cos(Data->Player.Yaw)};
                const V Side=Fwd.Left();
                const bool bOther=Data->Player.At.Level!=Cam.Layer;
                Pen.Ring(Visitor,9,Ivory,18.f);
                Pen.Ring(Visitor,18,Pine,1.8f);
                const FLinearColor Arrow=bOther ? Dust : Seal;
                Pen.Path({Visitor-Fwd*10.+Side*9.,Visitor+Fwd*13.,Visitor-Fwd*10.-Side*9.,Visitor-Fwd*4.,Visitor-Fwd*10.+Side*9.},Arrow,3.8f);
                Pen.Path({Visitor-Fwd*4.,Visitor+Fwd*10.},Arrow,4.4f);
                if (bOther)
                {
                    Pen.Fill(R::Around(Visitor+V{47,0},52,25),Silk);
                    Pen.TextAt(Visitor+V{47,0},TEXT("異層"),13,Seal);
                }
            }
            ++Pen.Layer;
            Controls(Pen);
            return Pen.Layer;
        }

        virtual FReply OnMouseWheel(const FGeometry& G,const FPointerEvent& E) override
        {
            Data->View.ZoomAt(Local(G,E),std::pow(1.264,static_cast<double>(E.GetWheelDelta())));
            Refresh();
            return FReply::Handled();
        }
        virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
        {
            const V P=Local(G,E);
            if (E.GetEffectingButton()==EKeys::RightMouseButton)
            {
                Data->View.ZoomAt(P,.653);
                Refresh();
                return FReply::Handled().SetUserFocus(SharedThis(this));
            }
            if (E.GetEffectingButton()!=EKeys::LeftMouseButton) { return FReply::Unhandled(); }
            Anchor=P; Initial=Data->View.Center; bMoving=false;
            return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
        }
        virtual FReply OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E) override
        {
            if (E.GetEffectingButton()!=EKeys::LeftMouseButton) { return FReply::Unhandled(); }
            Data->View.ZoomAt(Local(G,E),1.96); Refresh();
            return FReply::Handled().ReleaseMouseCapture();
        }
        virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
        {
            const V P=Local(G,E);
            if (HasMouseCapture())
            {
                const V Delta=P-Anchor;
                bMoving=bMoving || Delta.Length()>4.;
                if (bMoving)
                {
                    Data->View.Center=Initial-Delta/Data->View.Zoom;
                    Data->View.Clamp();
                    Refresh();
                }
                return FReply::Handled();
            }
            const int32 Id=Hit(P);
            if (Hot!=Id) { Hot=Id; Invalidate(EInvalidateWidgetReason::Paint); }
            return FReply::Handled();
        }
        virtual void OnMouseLeave(const FPointerEvent& E) override
        {
            SLeafWidget::OnMouseLeave(E);
            Refresh();
        }
        virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override
        {
            if (!HasMouseCapture() || E.GetEffectingButton()!=EKeys::LeftMouseButton) { return FReply::Unhandled(); }
            const V P=Local(G,E);
            if (!bMoving && (P-Anchor).Length()<=4. && Data->View.Screen().Contains(P)) { Activate(P,Hit(P),E.IsShiftDown()); }
            bMoving=false;
            return FReply::Handled().ReleaseMouseCapture();
        }
        virtual FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override
        {
            return FCursorReply::Cursor(Hot==NoHit ? EMouseCursor::GrabHand : EMouseCursor::Hand);
        }
    private:
        TSharedPtr<FRubyAtlasState> Data;
        mutable TArray<FMarkHit> Hits;
        mutable TArray<R> Reserved;
        int32 Hot=NoHit;
        V Anchor,Initial;
        bool bMoving=false;

        static V Local(const FGeometry& G,const FPointerEvent& E)
        {
            const auto P=G.AbsoluteToLocal(E.GetScreenSpacePosition());
            return {static_cast<double>(P.X),static_cast<double>(P.Y)};
        }
        int32 Hit(V P) const
        {
            for (int32 I=Hits.Num()-1; I>=0; --I) { if (Hits[I].Box.Contains(P)) { return Hits[I].Id; } }
            return NoHit;
        }
        bool Clear(R Box) const
        {
            if (!Data->View.Screen().Grow(-4).Encloses(Box)) { return false; }
            for (const R& B : Reserved) { if (B.Overlaps(Box)) { return false; } }
            return true;
        }
        void Activate(V LocalPoint,int32 Id,bool bFree)
        {
            auto& Cam=Data->View;
            const V Location=Cam.World(LocalPoint);
            if (Id==NoHit || (bFree && (Id>=0 || Id<=DistrictFirst))) { Data->Pick({Location.X,Location.Z,Cam.Layer},bFree); }
            else if (Id>=0) { Data->Select(Id,false); }
            else if (Id<=DistrictFirst)
            {
                const int32 I=DistrictFirst-Id;
                if (I<static_cast<int32>(UE_ARRAY_COUNT(Districts)))
                {
                    Data->Filter=Districts[I].Name;
                    Data->Query.Reset(); Data->Group=0; Data->Search();
                    Data->ClearSelection();
                    Cam.Place(Districts[I].Position,I==3 || I==5 || I==9 ? 1.47 : 2.58,0);
                }
            }
            else if (Id==Ground || Id==Upper)
            {
                Cam.Layer=Id==Upper ? 1 : 0;
                if (Cam.Layer && Cam.Zoom<5.42) { Cam.Zoom=5.42; Cam.Clamp(); }
            }
            else if (Id==Plus || Id==Minus) { Cam.ZoomAt(Cam.Size*.5,Id==Plus ? 1.43 : 1./1.43); }
            else if (Id==FitAll) { Cam.Whole(); }
            else if (Id==PlayerHere) { Data->Home(); }
            if (Data->Refresh) { Data->Refresh(); }
        }
        void Interiors(FInk& Pen) const
        {
            const auto& Cam=Data->View;
            if (Cam.Zoom<7.35) { return; }
            const R Frame=Cam.Visible().Grow(1.6);
            const double U=std::clamp((Cam.Zoom-7.35)/6.05,0.,1.);
            const float Alpha=static_cast<float>(U*U*(3.-2.*U));
            for (const Footprint& House : Data->Houses)
            {
                if (House.Near(Frame)) { Pen.Shape(House,Cam,Dye(0xd4c19c,.94f*Alpha)); }
            }
            ++Pen.Layer;
            for (int32 I=Data->SiteCount; I<Data->Sites.Num(); ++I)
            {
                const auto& E=Data->Sites[I];
                if (E.Target.Level!=Cam.Layer || !E.Bounds.Near(Frame)) { continue; }
                const auto& B=E.Bounds;
                const bool bSelected=Data->Selection==I;
                const auto Tint=Dye(bSelected?0xf1c392:(E.bKnown?0xd8e6ca:0xffefcf),Alpha);
                Pen.Shape(B,Cam,Tint);
                const V C=Cam.Pixel(B.Center),A=B.Axis()*(B.Width*.5*Cam.Zoom),Z=B.Axis().Left()*(B.Depth*.5*Cam.Zoom);
                Pen.Path({C-A-Z,C+A-Z,C+A+Z,C-A+Z,C-A-Z},Dye(bSelected?0xa44023:0x80674d,.82f*Alpha),bSelected?2.2f:1.1f);
            }
            ++Pen.Layer;
            if (Cam.Zoom>8.)
            {
                for (const Footprint& Part : Data->Structure)
                {
                    if (Part.Layer!=Cam.Layer) { continue; }
                    const double Extent=std::max(Part.Width,Part.Depth);
                    if (!Frame.Grow(.72*Extent).Contains(Part.Center)) { continue; }
                    const bool bWall=Extent>1.27 && std::min(Part.Width,Part.Depth)<.514;
                    if (!bWall && Cam.Zoom<12.4) { continue; }
                    Pen.Shape(Part,Cam,bWall?Dye(0x334c46,.93f*Alpha):Dye(0x967253,.69f*Alpha));
                }
            }
            ++Pen.Layer;
            if (Cam.Zoom>12.)
            {
                for (const Footprint& Window : Data->Windows)
                {
                    if (Window.Layer!=Cam.Layer || !Window.Near(Frame)) { continue; }
                    const V C=Cam.Pixel(Window.Center),A=Window.Axis()*(Cam.Zoom*Window.Width*.5);
                    Pen.Path({C-A,C+A},Ivory,4.f);
                    Pen.Path({C-A,C+A},Dye(0x519790),2.2f);
                    if (Cam.Zoom>21.)
                    {
                        for (int K=-2; K<=2; ++K)
                        {
                            const V P=C+A*(K*.5);
                            const V Bar=Window.Axis().Left()*3.1;
                            Pen.Path({P-Bar,P+Bar},Jade,1.2f);
                        }
                    }
                }
            }
            for (int32 I=0; I<Data->Doors.Num(); ++I)
            {
                const auto& Door=Data->Doors[I];
                const Footprint& B=Door.Box;
                if (B.Layer!=Cam.Layer || !B.Near(Frame)) { continue; }
                const bool bOpen=Data->Host && Data->Host->DoorOpen ? Data->Host->DoorOpen(I) : Door.bOpen;
                const V C=Cam.Pixel(B.Center),A=B.Axis()*(B.Width*Cam.Zoom*.5);
                Pen.Path({C-A,C+A},bOpen?Ivory:Seal,bOpen?4.f:3.2f);
                for (int Side : {-1,1})
                {
                    const V Pivot=C+A*Side;
                    Pen.Diamond(Pivot,Cam.Zoom>14. ? 3.8 : 2.35,bOpen?Jade:Seal);
                    if (Cam.Zoom>17.)
                    {
                        const V Tip=bOpen?Pivot+B.Axis().Left()*A.Length():C;
                        Pen.Path({Pivot,Tip},bOpen?Jade:Seal,2.1f);
                    }
                }
            }
            for (const FStair& S : Data->Stairs)
            {
                if (!Frame.Grow(9.).Contains(S.Start)) { continue; }
                const V A=Cam.Pixel(S.Start),B=Cam.Pixel(S.End),Dir=(B-A).Unit();
                const V N=Dir.Left()*(Cam.Zoom*S.Width*.5);
                Pen.Turn(R::Around((A+B)*.5,(B-A).Length(),N.Length()*2.),std::atan2(Dir.Z,Dir.X),Dye(0xe6c99d));
                for (int J=0; J<=12; ++J)
                {
                    const V P=A+(B-A)*(J/12.);
                    Pen.Path({P-N,P+N},Dust,1.f);
                }
                Pen.Path({A,B},Seal,2.3f);
                Pen.Path({B-Dir*8.+Dir.Left()*4.,B,B-Dir*8.-Dir.Left()*4.},Seal,2.6f);
            }
            ++Pen.Layer;
        }
        void Route(FInk& Pen) const
        {
            const auto& Cam=Data->View;
            const auto& Track=Data->Preview;
            for (size_t I=1; I<Track.size(); ++I)
            {
                V A=Cam.Pixel(V::Pair(Track[I-1])),B=Cam.Pixel(V::Pair(Track[I]));
                if (Track[I-1].Level!=Track[I].Level)
                {
                    const V P=Cam.Layer==Track[I].Level ? B : A;
                    if (Cam.Screen().Contains(P)) { Pen.Diamond(P,10,Ivory); Pen.Diamond(P,7,Seal); }
                    continue;
                }
                if (!Clip(Cam.Screen().Grow(5.),A,B) || (B-A).Length()<.1) { continue; }
                const bool bSame=Track[I].Level==Cam.Layer;
                Pen.Path({A,B},Dye(0xfff6dc,bSame?.98f:.47f),6.8f);
                Pen.Path({A,B},Dye(0xa53e2d,bSame?1.f:.39f),3.8f);
                if (bSame)
                {
                    const V D=(B-A).Unit();
                    for (double K=36.; K<(B-A).Length(); K+=56.)
                    {
                        const V P=A+D*K;
                        Pen.Path({P-D*5.+D.Left()*4.,P+D*1.6,P-D*5.-D.Left()*4.},Ivory,2.1f);
                    }
                }
            }
            ++Pen.Layer;
        }


        void Spot(FInk& Pen,int32 Id) const
        {
            const FAtlasEntry& E=Data->Sites[Id];
            const View& Cam=Data->View;
            const V P=Cam.Pixel(V::Pair(E.Target));
            if (E.Target.Level!=Cam.Layer || !Cam.Screen().Contains(P)) { return; }
            const bool bChosen=Data->Selection==Id;
            const bool bHighlight=bChosen || Hot==Id;
            const double Radius=bHighlight ? 8.5 : (E.bFast ? 6.8 : (E.bRoom ? 4.4 : 3.6));
            const R Dot=R::Around(P,Radius*2.+4.,Radius*2.+4.);
            if (!bHighlight && !Clear(Dot)) { return; }
            const bool bLabel=bHighlight || (E.bMain && Cam.Zoom>1.1) || (E.bFast && Cam.Zoom>1.75)
                || (E.bRoom ? Cam.Zoom>15. || Cam.Layer==1 : Cam.Zoom>5.4);
            bool bPlaced=false;
            const FLinearColor Tint=bHighlight ? Seal : (E.bKnown ? Jade : Brown);
            if (bLabel)
            {
                const int32 Size=bHighlight ? 17 : (E.bRoom ? 13 : 15);
                const FString Name=Cut(RubyLex::Text(E.Title),RubyLex::English()?(bHighlight?30:23):(bHighlight?17:12));
                const V Extent=Pen.Measure(Name,RubyLex::English()?FRubyTypography::Text(Size):FRubyTypography::Brush(Size))+V{14.,5.};
                const double DX=Extent.X*.5+Radius+6.,DZ=Extent.Z*.5+Radius+6.;
                for (V Offset : {V{0,-DZ},V{0,DZ},V{DX,0},V{-DX,0},V{DX,-DZ},V{-DX,-DZ}})
                {
                    const R Label=R::Around(P+Offset,Extent.X,Extent.Z);
                    if (!Clear(Label)) { continue; }
                    const FLinearColor Paper=bHighlight ? Seal : (E.bMain ? Pine : Dye(0xfff3d6,.95f));
                    Pen.Fill(Label,Paper);
                    Pen.Edge(Label,bHighlight ? Ivory : Gold);
                    Pen.TextAt(Label.Center(),Name,Size,bHighlight || E.bMain ? Ivory : Ink,true);
                    Reserved.Add(Label.Grow(3.));
                    Hits.Add(FMarkHit{Label,Id});
                    bPlaced=true;
                    break;
                }
            }
            if (!bHighlight && !bPlaced && !E.bFast && !E.bMain && !E.bRoom && Cam.Zoom<5.4) { return; }
            if (E.bFast)
            {
                Pen.Diamond(P,Radius+1.5,Ivory);
                Pen.Diamond(P,Radius,Tint);
                if (E.bKnown) { Pen.Diamond(P,Radius*.43,Ivory); }
            }
            else if (E.bRoom)
            {
                Pen.Fill(Dot,Ivory);
                Pen.Fill(Dot.Grow(-1.5),Tint);
                Pen.Fill(Dot.Grow(-3.8),Ivory);
            }
            else
            {
                Pen.Ring(P,Radius*.65,Ivory,static_cast<float>(Radius+2.));
                Pen.Ring(P,Radius*.5,Tint,static_cast<float>(Radius));
            }
            Reserved.Add(Dot.Grow(2.));
            Hits.Add(FMarkHit{Dot.Grow(2.),Id});
        }

        void Controls(FInk& Pen) const
        {
            const View& Cam=Data->View;
            const double W=Cam.Size.X,H=Cam.Size.Z;
            const auto Badge=[&](R Box,int32 Id,const FString& Label,int32 Size,bool bOn=false)
            {
                Pen.Fill(Box,Hot==Id ? Seal : (bOn ? Jade : Pine));
                Pen.Edge(Box,Gold);
                if(RubyLex::English() && Label==TEXT("回到此身  R"))Pen.TextAt(Box.Center(),TEXT("Locate   R"),13,bOn?Sun:Ivory);
                else if(RubyLex::English() && Label==TEXT("全圖"))Pen.TextAt(Box.Center(),TEXT("Fit"),Size,bOn?Sun:Ivory);
                else Pen.TextAt(Box.Center(),Label,RubyLex::English()?FMath::Min(Size,14):Size,bOn ? Sun : Ivory);
                Hits.Add(FMarkHit{Box,Id});
            };
            Badge({12,13,77,39},Ground,TEXT("地面"),15,Cam.Layer==0);
            Badge({90,13,77,39},Upper,TEXT("樓上"),15,Cam.Layer==1);
            Badge({W-62,76,48,45},Plus,TEXT("+"),22);
            Badge({W-62,122,48,45},Minus,TEXT("−"),22);
            Badge({W-62,171,48,45},FitAll,TEXT("全圖"),13);
            Badge({W-134,H-55,120,41},PlayerHere,TEXT("回到此身  R"),14);
            const V North{W-38,37};
            Pen.Ring(North,13,Pine,26.f);
            Pen.Ring(North,26,Gold,1.7f);
            Pen.Path({North+V{-6.,-8.},North+V{0.,-19.},North+V{6.,-8.}},Sun,2.4f);
            Pen.TextAt(North+V{0.,5.},TEXT("北"),15,Ivory,true);
            double Metres=1.;
            for (double Step : {2.,5.,10.,20.,50.,100.,200.,500.})
            {
                if (Step*Cam.Zoom>90.) { break; }
                Metres=Step;
            }
            const double DX=Metres*Cam.Zoom;
            const V A{24.,H-28.},B=A+V{DX,0.};
            const FString Kind=Cam.Zoom<1.2?TEXT("全域"):(Cam.Zoom<3.2?TEXT("街坊"):(Cam.Zoom<9.?TEXT("院落"):TEXT("室內")));
            Pen.Fill({12,H-51,238,39},Dye(0x153b38,.93f));
            Pen.Path({A-V{0,8},A,B,B-V{0,8}},Ivory,2.f);
            Pen.Path({(A+B)*.5-V{0,4},(A+B)*.5},Ivory,2.f);
            Pen.TextAt({148,H-31},(RubyLex::English()?FString::Printf(TEXT("%d m"),static_cast<int32>(Metres)):FString::Printf(TEXT("%d 米"),static_cast<int32>(Metres))),13,Ivory);
            Pen.TextAt({211,H-31},Kind,15,Sun,true);
        }
    };

    using FNode=TSharedRef<SWidget>;
    using FColumn=TSharedRef<SVerticalBox>;
    using FRow=TSharedRef<SHorizontalBox>;

    static FNode PanelBox(FLinearColor Tint,const FNode& Child,FMargin Pad=FMargin(0))
    {
        return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
            .BorderBackgroundColor(Tint).Padding(Pad)[Child];
    }

    static FNode Script(const FString& Line,int32 Size,FLinearColor Color,bool bBrush=false)
    {
        return SNew(STextBlock).Text(FText::FromString(FRubyTypography::Print(RubyLex::Text(Line)))).ColorAndOpacity(FSlateColor(Color))
            .Font(bBrush && !RubyLex::English() ? FRubyTypography::Brush(Size) : FRubyTypography::Text(Size))
            .TextShapingMethod(ETextShapingMethod::FullShaping);
    }

    static FNode ScaleLine(const FNode& Item,EHorizontalAlignment Side=HAlign_Left)
    {
        return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            .HAlign(Side).VAlign(VAlign_Center)[Item];
    }

    static void RowSlot(const FRow& Row,const FNode& Child,float Width,float Gap=6.f)
    {
        Row->AddSlot().AutoWidth().VAlign(VAlign_Fill).Padding(0,0,Gap,0)
            [SNew(SBox).WidthOverride(Width)[Child]];
    }

    static void Stack(const FColumn& Column,const FNode& Child,float Height,float Below=0.f)
    {
        Column->AddSlot().AutoHeight().Padding(0,0,0,Below)[SNew(SBox).HeightOverride(Height)[Child]];
    }

    static FButtonStyle Palette(FLinearColor Normal,FLinearColor Hover,FLinearColor Down)
    {
        FButtonStyle B;
        B.SetNormal(FSlateColorBrush(Normal)).SetHovered(FSlateColorBrush(Hover)).SetPressed(FSlateColorBrush(Down));
        B.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
        return B;
    }

    static FString MetresLabel(double D)
    {
        return D<1000. ? (RubyLex::English()?FString::Printf(TEXT("%d m"),static_cast<int32>(FMath::RoundToInt(D))):FString::Printf(TEXT("%d 米"),static_cast<int32>(FMath::RoundToInt(D)))) : (RubyLex::English()?FString::Printf(TEXT("%.2f km"),D*.001):FString::Printf(TEXT("%.2f 公里"),D*.001));
    }

    static FString Category(const FAtlasEntry& E)
    {
        const FString Middle=E.Address.IsEmpty() || E.Address==E.Title ? FString() : TEXT("　·　")+E.Address;
        return E.Area+Middle+TEXT("　·　")+(E.Target.Level ? TEXT("樓上") : TEXT("地面"))+TEXT("　·　")+E.Type;
    }


    class SAtlasWindow final : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SAtlasWindow) {}
            SLATE_ARGUMENT(TSharedPtr<FRubyAtlasState>, Model)
        SLATE_END_ARGS()
        void Construct(const FArguments& In)
        {
            Data=In._Model;
            const TWeakPtr<SAtlasWindow> Weak(SharedThis(this));
            Data->Refresh=[Weak]()
            {
                if (const TSharedPtr<SAtlasWindow> Panel=Weak.Pin()) { Panel->Rebuild(); }
            };
            Light=Palette(Pale,Dye(0xdcc69c),Gold);
            Deep=Palette(Pine,Jade,Dye(0x0e2520));
            Red=Palette(Seal,Dye(0xb9553e),Dye(0x842f22));
            Off=Palette(Pale,Pale,Pale);
            Entry=Palette(Silk,Dye(0xead8b4),Gold);

            const FColumn Sheet=SNew(SVerticalBox);
            const FRow Header=SNew(SHorizontalBox);
            RowSlot(Header,PanelBox(Seal,ScaleLine(Script(TEXT("圖"),22,Ivory,true),HAlign_Center)),51,15);
            RowSlot(Header,ScaleLine(Script(TEXT("遊園輿圖"),28,Pine,true)),164,20);
            Header->AddSlot().FillWidth(1.f).Padding(0,0,16,0)
                [ScaleLine(Script(TEXT("雙擊放大　右鍵縮小　拖曳移圖　Tab 換層　／ 搜尋"),15,Dust))];
            RowSlot(Header,Action(TEXT("遊園路線"),[this](){Data->EndPanel(EPanelExit::Tours);},1,
                Data->Host && Data->Host->OnTours),151);
            RowSlot(Header,Action(TEXT("收起路線"),[this](){Clear();}),146);
            RowSlot(Header,Action(TEXT("收圖　Esc"),[this](){Data->EndPanel(EPanelExit::Back);},1),145,0);
            Stack(Sheet,Header,51,14);

            const FRow Middle=SNew(SHorizontalBox);
            Middle->AddSlot().FillWidth(1.f).Padding(0,0,16,0)
                [PanelBox(Gold,SAssignNew(Plan,SGroundPlan).Model(Data),FMargin(2))];
            const FColumn Margin=SNew(SVerticalBox);
            const FRow Find=SNew(SHorizontalBox);
            Find->AddSlot().FillWidth(1.f).Padding(0,0,6,0)
            [
                SAssignNew(Edit,SEditableTextBox)
                .Font(FRubyTypography::Text(17))
                .HintText(FText::FromString(RubyLex::English()?TEXT("Place, phrase or chapter"):TEXT("地名、器物、引文或回次")))
                .ClearKeyboardFocusOnCommit(false)
                .OnTextChanged_Lambda([this](const FText& Text)
                {
                    if (bSync || !Sidebar) { return; }
                    ApplyQuery(Text.ToString());
                })
                .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type Reason)
                {
                    if (Reason==ETextCommit::OnEnter) { Submit(); }
                })
            ];
            RowSlot(Find,Action(TEXT("尋景"),[this](){Submit();},1),74);
            RowSlot(Find,Action(TEXT("清空"),[this]()
            {
                ApplyQuery(FString());
            }),69,0);
            Stack(Margin,Find,46,8);
            Margin->AddSlot().FillHeight(1.f)[SAssignNew(Sidebar,SBox)];
            RowSlot(Middle,Margin,474,0);
            Sheet->AddSlot().FillHeight(1.f)[Middle];

            Sheet->AddSlot().AutoHeight().Padding(0,9,0,0)
            [
                SNew(SBox).HeightOverride(29.f)
                [
                    ScaleLine(Script(RubyLex::English()
                        ? TEXT("Diamond · stop     Square · room     Red ring · saved     Green · visited     |     T travels to any selected place, even on a first visit. Shift-click to pick a spot.")
                        : TEXT("菱形為驛點　方框為房間　朱圈為收藏　青綠為已訪　│　初訪也可按 T 直接傳送　│　按住 Shift 點選任意落腳處　│　圖上距離採遊戲世界縮尺"),14,Dust))
                ]
            ];
            ChildSlot
            [
                PanelBox(Dye(0x071a19,.91f),SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [
                    SNew(SBox).WidthOverride(1560.f).HeightOverride(980.f)
                    [
                        PanelBox(Gold,PanelBox(Silk,Sheet,FMargin(18,14)),FMargin(4))
                    ]
                ],FMargin(15))
            ];
            Rebuild();
        }

        int32 ApplyQuery(const FString& Text)
        {
            Data->Filter.Reset();
            Data->Query=Text;
            Data->Search();
            Data->ClearSelection();
            Rebuild();
            return Data->Results.IsEmpty()?INDEX_NONE:Data->Results[0].Id;
        }

        virtual bool SupportsKeyboardFocus() const override { return true; }

        bool Press(const FKey& Key)
        {
            const bool bTyping=Edit && (Edit->HasKeyboardFocus() || Edit->HasFocusedDescendants());
            if (Key==EKeys::Escape)
            {
                if (bTyping) { FocusMap(); }
                else { Data->EndPanel(EPanelExit::Back); }
                return true;
            }
            if (bTyping) { return false; }
            auto& Cam=Data->View;
            if (Key==EKeys::M) { Data->EndPanel(EPanelExit::Back); return true; }
            if (Key==EKeys::R) { Data->Home(); Rebuild(); return true; }
            if (Key==EKeys::Enter) { Go(false); return true; }
            if (Key==EKeys::F) { Go(true); return true; }
            if (Key==EKeys::T) { Travel(); return true; }
            if (Key==EKeys::Slash) { FocusSearch(); return true; }
            if (Key==EKeys::PageUp || Key==EKeys::PageDown) { Turn(Key==EKeys::PageUp?-1:1); return true; }
            if (Key==EKeys::Tab)
            {
                Cam.Layer=1-Cam.Layer;
                if (Cam.Layer==1 && Cam.Zoom<5.42) { Cam.Zoom=5.42; Cam.Clamp(); }
            }
            else if (Key==EKeys::Home) { Cam.Whole(); }
            else if (Key==EKeys::Left) { Cam.Pan({54,0}); }
            else if (Key==EKeys::Right) { Cam.Pan({-54,0}); }
            else if (Key==EKeys::Up) { Cam.Pan({0,54}); }
            else if (Key==EKeys::Down) { Cam.Pan({0,-54}); }
            else if (Key==EKeys::Add || Key==EKeys::Equals) { Cam.ZoomAt(Cam.Size*.5,1.43); }
            else if (Key==EKeys::Subtract || Key==EKeys::Hyphen) { Cam.ZoomAt(Cam.Size*.5,1./1.43); }
            else { return false; }
            Plan->Refresh();
            return true;
        }
        virtual FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E) override
        {
            if (E.GetKey()==EKeys::Escape || E.GetKey()==EKeys::Tab)
            {
                return Press(E.GetKey()) ? FReply::Handled() : FReply::Unhandled();
            }
            if (E.IsControlDown() && E.GetKey()==EKeys::F) { FocusSearch(); return FReply::Handled(); }
            return FReply::Unhandled();
        }
        virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
        {
            return Press(E.GetKey()) ? FReply::Handled() : FReply::Unhandled();
        }
        virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent& E) override
        {
            if (!FMath::IsNearlyZero(E.GetWheelDelta())) { Turn(E.GetWheelDelta()<0.f ? 1 : -1); }
            return FReply::Handled();
        }
        virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
        {
            if (E.GetEffectingButton()==EKeys::RightMouseButton) { Data->EndPanel(EPanelExit::Back); return FReply::Handled(); }
            return FReply::Handled().SetUserFocus(SharedThis(this),EFocusCause::Mouse);
        }

        void Rebuild()
        {
            Plan->Refresh();
            if (Edit && Edit->GetText().ToString()!=Data->Query)
            {
                TGuardValue<bool> Sync(bSync,true);
                Edit->SetText(FText::FromString(Data->Query));
            }
            const FColumn Page=SNew(SVerticalBox);
            AddResults(Page);
            AddSelection(Page);
            Sidebar->SetContent(Page);
        }

    private:
        TSharedPtr<FRubyAtlasState> Data;
        TSharedPtr<SGroundPlan> Plan;
        TSharedPtr<SEditableTextBox> Edit;
        TSharedPtr<SBox> Sidebar;
        FButtonStyle Light,Deep,Red,Off,Entry;
        bool bSync=false;

        void FocusSearch()
        {
            if (Edit)
            {
                FSlateApplication::Get().SetKeyboardFocus(Edit,EFocusCause::SetDirectly);
                Edit->SelectAllText();
            }
        }
        void FocusMap()
        {
            FSlateApplication::Get().SetKeyboardFocus(SharedThis(this),EFocusCause::SetDirectly);
        }

        FNode Click(const FNode& Label,TFunction<void()> Fn,const FButtonStyle& Style,bool bEnabled)
        {
            return SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(7,2))
                .IsEnabled(bEnabled).IsFocusable(false).HAlign(HAlign_Fill).VAlign(VAlign_Center)
                .OnClicked_Lambda([this,Fn=MoveTemp(Fn)]()
                {
                    FocusMap();
                    Fn();
                    return FReply::Handled();
                })[Label];
        }
        FNode Action(const FString& Title,TFunction<void()> Fn,int32 Tone=0,bool bEnabled=true,int32 Size=15)
        {
            const auto Color=bEnabled ? (Tone ? Ivory : Ink) : Dust;
            return Click(ScaleLine(Script(Title,Size,Color),HAlign_Center),MoveTemp(Fn),
                !bEnabled ? Off : (Tone==2 ? Red : (Tone ? Deep : Light)),bEnabled);
        }
        void Submit()
        {
            FocusMap();
            const int32 First=Data->Page*ResultsPerPage;
            if (Data->Results.IsValidIndex(First)) { Data->Select(Data->Results[First].Id,true); }
            Rebuild();
        }
        void Turn(int32 Delta)
        {
            Data->Page=FMath::Clamp(Data->Page+Delta,0,Data->PageCount()-1);
            Rebuild();
        }
        void Go(bool bAuto)
        {
            if (!Data->bTarget || Data->Preview.empty() || !Data->Host || !Data->Host->StartWalk) { return; }
            if (Data->Host->StartWalk(Data->Selection,Data->Target,bAuto)) { Data->EndPanel(EPanelExit::Back); return; }
            Data->Notice=TEXT("未能開始引導，請重新選點。"); Rebuild();
        }
        void Travel()
        {
            if (!Data->CanJump()) { return; }
            if (Data->Host->Teleport(Data->Selection,Data->Target)) { Data->EndPanel(EPanelExit::Back); return; }
            Data->Notice=RubyLex::English()?TEXT("Unable to travel here. Choose another spot."):TEXT("此處暫時無法傳送，請重新選點。");
            Rebuild();
        }
        void Clear()
        {
            if (Data->Host && Data->Host->ClearRoute) { Data->Host->ClearRoute(); }
            Data->ClearSelection();
            Data->Notice=TEXT("已收起路線。"); Rebuild();
        }
        void Bookmark()
        {
            if (!Data->Sites.IsValidIndex(Data->Selection)) { return; }
            Data->Pin=Data->Pin==Data->Selection ? INDEX_NONE : Data->Selection;
            if (Data->Host && Data->Host->SetPin) { Data->Host->SetPin(Data->Pin); }
            Data->Notice=Data->Pin<0 ? TEXT("已取消收藏。") : TEXT("已收藏，再開圖時可循朱圈尋回。");
            Rebuild();
        }


        void AddResults(const FColumn& Page)
        {
            const FRow Tabs=SNew(SHorizontalBox);
            static const TCHAR* const Groups[]={TEXT("尋址"),TEXT("驛點"),TEXT("已訪"),TEXT("房間"),TEXT("原文")};
            for (int32 I=0; I<static_cast<int32>(UE_ARRAY_COUNT(Groups)); ++I)
            {
                Tabs->AddSlot().FillWidth(1.f).Padding(0,0,I==4?0.f:5.f,0)
                [
                    Action(Groups[I],[this,I](){Data->Group=I; Data->Search(); Rebuild();},Data->Group==I ? 1 : 0)
                ];
            }
            Stack(Page,Tabs,39,8);
            for (int32 I=0; I<ResultsPerPage; ++I)
            {
                const int32 K=I+Data->Page*ResultsPerPage;
                if (!Data->Results.IsValidIndex(K))
                {
                    if (I==0)
                    {
                        Stack(Page,ScaleLine(Script(TEXT("沒有相符的地點。"),19,Pine,true)),60);
                    }
                    else if (I==1)
                    {
                        Stack(Page,ScaleLine(Script(TEXT("可用別名、房內器物或數字回次再試。"),15,Dust)),60);
                    }
                    else { Stack(Page,SNew(SSpacer),60); }
                    continue;
                }
                const int32 Id=Data->Results[K].Id;
                const FAtlasEntry& E=Data->Sites[Id];
                const bool bOn=Id==Data->Selection;
                const FLinearColor Major=bOn ? Ivory : Ink, Minor=bOn ? Pale : Dust;
                const FColumn Name=SNew(SVerticalBox);
                const FString CategoryMark=Id==Data->Pin ? TEXT("藏　") : (E.bFast ? TEXT("驛　") : (E.bRoom?TEXT("室　"):TEXT("景　")));
                Stack(Name,ScaleLine(Script(E.Title,18,Major,true)),29);
                Stack(Name,ScaleLine(Script(Category(E),13,Minor)),22);
                const FColumn Away=SNew(SVerticalBox);
                const FString Distance=MetresLabel((V::Pair(E.Target)-V::Pair(Data->Player.At)).Length());
                const FString Visited=E.bKnown ? TEXT("已訪") : TEXT("未到訪");
                Stack(Away,ScaleLine(Script(Distance,14,Major),HAlign_Right),28);
                Stack(Away,ScaleLine(Script(Visited,13,Minor),HAlign_Right),23);
                const FRow Card=SNew(SHorizontalBox);
                RowSlot(Card,ScaleLine(Script(CategoryMark,15,bOn ? Sun : (E.bKnown?Jade:Seal),true)),38,4);
                Card->AddSlot().FillWidth(1.f).Padding(0,0,6,0)[Name];
                RowSlot(Card,Away,94,0);
                Stack(Page,Click(Card,[this,Id](){Data->Select(Id,true); Rebuild();},bOn?Deep:Entry,true),58,2);
            }
            const FRow Index=SNew(SHorizontalBox);
            RowSlot(Index,Action(TEXT("上頁"),[this](){Turn(-1);},0,Data->Page>0),78);
            const FString Numbers=(RubyLex::English()?FString::Printf(TEXT("%d / %d · %d results"),Data->Page+1,Data->PageCount(),Data->Results.Num()):FString::Printf(TEXT("%d / %d　共 %d 處"),Data->Page+1,Data->PageCount(),Data->Results.Num()));
            if (!Data->Filter.IsEmpty())
            {
                Index->AddSlot().FillWidth(1.f).Padding(0,0,6,0)
                [
                    Action(Data->Filter+TEXT("　")+Numbers+TEXT("　清除"),[this](){Data->Filter.Reset();Data->Search();Rebuild();},0,true,13)
                ];
            }
            else { Index->AddSlot().FillWidth(1.f)[ScaleLine(Script(Numbers,14,Dust),HAlign_Center)]; }
            RowSlot(Index,Action(TEXT("下頁"),[this](){Turn(1);},0,Data->Page+1<Data->PageCount()),78,0);
            Stack(Page,Index,37,12);
            Stack(Page,PanelBox(Gold,SNew(SSpacer)),1,8);
        }

        void AddSelection(const FColumn& Page)
        {
            const bool bSelected=Data->Sites.IsValidIndex(Data->Selection);
            const bool bPath=Data->bTarget && !Data->Preview.empty();
            const FAtlasEntry* E=bSelected ? &Data->Sites[Data->Selection] : nullptr;
            FString Title=Data->bTarget ? TEXT("自由選點") : TEXT("任選一處");
            FString Sub=Data->bTarget ? (Data->Target.Level ? TEXT("樓上") : TEXT("地面")) : TEXT("點地圖或右欄地名，預覽路線");
            FString Info=Data->bTarget
                ? (RubyLex::English()?TEXT("Choose a walking guide, follow the route or press T to travel here."):TEXT("已對準可站立的地面。可選步行引導、循路漫遊，或按 T 直接傳送。"))
                : (RubyLex::English()?TEXT("Select a place or room. Press Tab to change floors, then T to travel."):TEXT("可選景點或房間。按 Tab 換層，選定後按 T 直接傳送。"));
            FString Citation;
            if (E)
            {
                Title=E->Title;
                Sub=Category(*E);
                Info=E->Description;
                if (!E->Sources.IsEmpty())
                {
                    int32 First=E->Sources[0];
                    for (const int32 Ref : E->Sources)
                    {
                        if (Data->Matches.IsValidIndex(Ref) && Data->Matches[Ref]) { First=Ref; break; }
                    }
                    Citation=RubyLex::English()?Data->Citations[First].EnglishHint:Data->Citations[First].Hint;
                }
                else { Citation=TEXT("此處無直接引文，可查地點考據。"); }
            }
            const FRow Caption=SNew(SHorizontalBox);
            Caption->AddSlot().FillWidth(1.f).Padding(0,0,6,0)[ScaleLine(Script(Title,24,Pine,true))];
            if (bPath)
            {
                RowSlot(Caption,Action(TEXT("全程　")+MetresLabel(Data->Distance),[this]()
                {
                    Data->View.Follow(Data->Preview); Plan->Refresh();
                },0,true,14),147,0);
            }
            Stack(Page,Caption,43,3);
            Stack(Page,ScaleLine(Script(Sub,15,Seal)),28,4);
            // Fixed two-line summary without cutting surrogate pairs. Full
            // notes and references remain accessible through the reader.
            Info=RubyLex::Text(Info);
            const int32 Span=RubyLex::English()?42:22;
            int32 BreakAt=FMath::Min(Span,Info.Len());
            if(RubyLex::English() && BreakAt<Info.Len())
            {
                while(BreakAt>24 && Info[BreakAt]!=TCHAR(' '))--BreakAt;
            }
            if (BreakAt>0 && Info[BreakAt-1]>=0xd800 && Info[BreakAt-1]<=0xdbff) { --BreakAt; }
            Stack(Page,ScaleLine(Script(Info.Left(BreakAt),15,Ink)),27);
            Stack(Page,ScaleLine(Script(Cut(Info.Mid(BreakAt).TrimStart(),Span),15,Ink)),27,6);
            Stack(Page,ScaleLine(Script(Citation,14,Dust)),28,3);
            const FString Status=Data->Notice.IsEmpty() ? (bPath ? TEXT("按全程可看完整路線，淡色路段位於另一層。") : FString()) : Data->Notice;
            Stack(Page,ScaleLine(Script(Status,14,Data->Notice.IsEmpty()?Jade:Seal)),27);
            Page->AddSlot().FillHeight(1.f)[SNew(SSpacer)];
            const bool bWalk=bPath && Data->Host && Data->Host->StartWalk;
            const FRow Walk=SNew(SHorizontalBox);
            Walk->AddSlot().FillWidth(1.f).Padding(0,0,6,0)
                [Action(TEXT("步行引導　Enter"),[this](){Go(false);},1,bWalk,17)];
            Walk->AddSlot().FillWidth(1.f)
                [Action(TEXT("循路漫遊　F"),[this](){Go(true);},2,bWalk,17)];
            Stack(Page,Walk,51,7);
            const FRow Bar=SNew(SHorizontalBox);
            const FString Jump=RubyLex::English()?TEXT("Travel   T"):TEXT("直接傳送　T");
            Bar->AddSlot().FillWidth(1.f).Padding(0,0,6,0)
                [Action(Jump,[this](){Travel();},1,Data->CanJump(),16)];
            Bar->AddSlot().FillWidth(1.f).Padding(0,0,6,0)
                [Action(TEXT("原文對讀"),[this](){Data->EndPanel(EPanelExit::Read);},0,bSelected && Data->Host && Data->Host->OnRead)];
            Bar->AddSlot().FillWidth(1.f)
                [Action(bSelected && Data->Selection==Data->Pin?TEXT("取消收藏"):TEXT("收藏"),[this](){Bookmark();},0,bSelected)];
            Stack(Page,Bar,47);
        }
    };
}

FRubyAtlas::FRubyAtlas()=default;
FRubyAtlas::~FRubyAtlas()
{
    Shutdown();
}

bool FRubyAtlas::Initialize(const TSharedPtr<FJsonObject>& Garden,const TSharedPtr<FJsonObject>& Plan,
                            const TSharedPtr<FJsonObject>& Literature)
{
    if (!Garden || !Plan || !Literature) { return false; }
    TSharedPtr<FRubyAtlasState> Loaded=MakeShared<FRubyAtlasState>();
    Loaded->Host=this;
    if (!Loaded->Load(Garden,Plan,Literature))
    {
        UE_LOG(LogTemp,Error,TEXT("Honglou atlas: incomplete map or incompatible register"));
        return false;
    }
    Shutdown();
    State=MoveTemp(Loaded);
    return true;
}

void FRubyAtlas::BindPassages(TFunctionRef<FString(int32)> Translate)
{
    if(!State)return;
    int32 Filled=0;
    for(int32 I=0;I<State->Citations.Num();++I)
    {
        auto& Row=State->Citations[I];
        const FString Passage=Translate(I);
        Row.EnglishHint=FString::Printf(TEXT("Ch. %d  ·  ¶%d"),Row.Chapter,Row.Number);
        if(Passage.IsEmpty())continue;
        Row.EnglishHint+=TEXT("   ")+RubyMap::Cut(Passage,37);
        Row.Paragraph+=TEXT("|")+State->Fold(Passage);
        ++Filled;
    }
    UE_LOG(LogTemp,Display,TEXT("HL_ATLAS_PASSAGES linked=%d all=%d"),Filled,State->Citations.Num());
}

void FRubyAtlas::Open(int32 Selection)
{
    if (!State || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) { return; }
    State->Enter(Selection);
    TSharedPtr<RubyMap::SAtlasWindow> Panel=State->Widget.Pin();
    if (!Panel)
    {
        Panel=SNew(RubyMap::SAtlasWindow).Model(State);
        State->Widget=Panel;
        State->Viewport=GEngine->GameViewport;
        GEngine->GameViewport->AddViewportWidgetContent(Panel.ToSharedRef(),19000);
    }
    else { Panel->Rebuild(); }
    FSlateApplication::Get().SetKeyboardFocus(Panel,EFocusCause::SetDirectly);
}

bool FRubyAtlas::IsOpen() const
{
    return State.IsValid() && State->Widget.IsValid();
}

bool FRubyAtlas::HandleKey(const FKey& Key)
{
    const TSharedPtr<RubyMap::SAtlasWindow> Panel=State ? State->Widget.Pin() : nullptr;
    return Panel.IsValid() && Panel->Press(Key);
}

int32 FRubyAtlas::FindText(const FString& Query)
{
    const TSharedPtr<RubyMap::SAtlasWindow> Panel=State ? State->Widget.Pin() : nullptr;
    return Panel.IsValid()?Panel->ApplyQuery(Query):INDEX_NONE;
}

bool FRubyAtlas::SelectPoint(FPoint Position)
{
    const TSharedPtr<RubyMap::SAtlasWindow> Panel=State ? State->Widget.Pin() : nullptr;
    if (!Panel) return false;
    State->Pick(Position,true);
    if (State->bTarget)
        State->View.Place(RubyMap::V::Pair(State->Target),State->View.Zoom,State->Target.Level);
    Panel->Rebuild();
    return State->CanJump();
}

void FRubyAtlas::Close()
{
    if (!State) { return; }
    const TSharedPtr<RubyMap::SAtlasWindow> Panel=State->Widget.Pin();
    State->Widget.Reset();
    State->Refresh=nullptr;
    if (!Panel) { return; }
    State->SavedZoom=std::clamp(State->View.Zoom,1.42,25.);
    if (UGameViewportClient* Viewport=State->Viewport.Get())
    {
        if (FSlateApplication::IsInitialized()) { Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef()); }
    }
    State->Viewport.Reset();
    if (OnClosed)
    {
        TFunction<void()> Closed=OnClosed;
        Closed();
    }
}

void FRubyAtlas::Shutdown()
{
    if (!State) { return; }
    State->Host=nullptr;
    State->Refresh=nullptr;
    const TSharedPtr<RubyMap::SAtlasWindow> Panel=State->Widget.Pin();
    State->Widget.Reset();
    if (UGameViewportClient* Viewport=State->Viewport.Get())
    {
        if (Panel && FSlateApplication::IsInitialized()) { Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef()); }
    }
    State.Reset();
}
