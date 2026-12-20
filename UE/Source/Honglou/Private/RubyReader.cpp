#include "RubyReader.h"
#include "RubyLanguage.h"
#include "RubyGlyphRun.h"

#include "RubyTypography.h"
#include "Brushes/SlateColorBrush.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Fonts/FontCache.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace RubyBook
{
    using FObject = TSharedPtr<FJsonObject>;
    using FValue = TSharedPtr<FJsonValue>;
    using FArray = TArray<FValue>;

    static bool ReadObject(const FString& File, FObject& Out)
    {
        FString Json;
        if (!FFileHelper::LoadFileToString(Json, *File)) { return false; }
        TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
        return FJsonSerializer::Deserialize(Reader, Out) && Out.IsValid();
    }

    static FString Str(const FObject& O, const TCHAR* K)
    {
        FString S;
        if (O) { O->TryGetStringField(K, S); }
        return S;
    }

    static int32 Num(const FObject& O, const TCHAR* K, int32 IfMissing=INDEX_NONE)
    {
        int32 N = IfMissing;
        if (O) { O->TryGetNumberField(K, N); }
        return N;
    }

    static const FArray& Arr(const FObject& O, const TCHAR* K)
    {
        static const FArray Empty;
        const FArray* List=nullptr;
        return (O && O->TryGetArrayField(K, List) && List) ? *List : Empty;
    }

    static TArray<int32> Indices(const FArray& Values, int32 Count)
    {
        TArray<int32> Out;
        for (const FValue& V : Values)
        {
            if (V && V->Type == EJson::Number)
            {
                const int32 I = static_cast<int32>(V->AsNumber());
                if (I >= 0 && I < Count) { Out.Add(I); }
            }
        }
        return Out;
    }

    static FString Join(const FArray& Values)
    {
        TArray<FString> Fields;
        for (const FValue& V : Values)
        {
            if (V && V->Type == EJson::String) { Fields.Add(V->AsString()); }
            else if (V && V->Type == EJson::Number) { Fields.Add(FString::FromInt(static_cast<int32>(V->AsNumber()))); }
        }
        return FString::Join(Fields, TEXT("、"));
    }

    // External start/end offsets count Unicode scalars; FString indexes UTF-16
    // code units on Windows. Never search a normalized string with source offsets.
    static bool High(TCHAR C) { return C >= 0xd800 && C <= 0xdbff; }
    static bool Low(TCHAR C) { return C >= 0xdc00 && C <= 0xdfff; }

    static int32 Next(const FString& S, int32 I)
    {
        if (I >= S.Len()) { return S.Len(); }
        return I + ((High(S[I]) && I+1<S.Len() && Low(S[I+1])) ? 2 : 1);
    }

    static int32 Prev(const FString& S, int32 I)
    {
        if (I <= 0) { return 0; }
        return I - ((I>=2 && Low(S[I-1]) && High(S[I-2])) ? 2 : 1);
    }

    static int32 Advance(const FString& S, int32 I, int32 By)
    {
        while (By>0 && I<S.Len()) { I=Next(S,I); --By; }
        while (By<0 && I>0) { I=Prev(S,I); ++By; }
        return I;
    }

    static FString Short(const FString& Text, int32 Width)
    {
        const FString Shown=RubyLex::Text(Text);
        const int32 Edge=Advance(Shown,0,RubyLex::English()?FMath::FloorToInt(Width*1.73):Width);
        return Edge==Shown.Len() ? Shown : (Shown.Left(Prev(Shown,Edge)) + TEXT("…"));
    }

    static FString InLine(const FString& Text)
    {
        return Text.Replace(TEXT("\r"),TEXT("")).Replace(TEXT("\n"),TEXT("　"));
    }

    struct FSpan
    {
        int32 Start=0;
        int32 End=0;
    };

    static TArray<FSpan> BreakLines(const FString& S, int32 Columns)
    {
        static const TCHAR* Opening=TEXT("「『（〔【《〈［“‘");
        static const TCHAR* Closing=TEXT("，。！？：；、」』）》】〕〉…．］”’");
        TArray<FSpan> Rows;
        for (int32 I=0; I<S.Len(); )
        {
            int32 End=I;
            for (int32 K=0; K<Columns && End<S.Len(); ++K)
            {
                const TCHAR Ch=S[End];
                End=Next(S,End);
                if (Ch=='\n') { break; }
            }
            // Preserve every original character, including intentional paragraph
            // breaks. Move the last phrase onto the next line if it would start
            // with punctuation or leave an opening quote on its own.
            if (End<S.Len() && End>I && S[End-1]!='\n')
            {
                if (S[End]=='\n') { ++End; }
                else
                {
                    const int32 Floor=Advance(S,I,Columns/2);
                    while (End>Floor && (FCString::Strchr(Closing,S[End]) ||
                           FCString::Strchr(Opening,S[Prev(S,End)])))
                    {
                        End=Prev(S,End);
                    }
                }
            }
            if (End<=I) { End=Next(S,I); }
            Rows.Add(FSpan{I,End});
            I=End;
        }
        return Rows;
    }

    struct FTranslation
    {
        FSpan Source;
        FString Translation;
    };
    struct FVolume
    {
        FString Title, Body, URL, Query,Heading;
        TArray<FTranslation> Pairs;
        TArray<int32> UnitAtScalar;
        TArray<int32> UnitAtFolded;
        TArray<int32> Notes;

        bool Locate(const FObject& Entry, const FString& Quote, FSpan& Out) const
        {
            const int32 A=Num(Entry,TEXT("start"));
            const int32 B=Num(Entry,TEXT("end"));
            if (Quote.IsEmpty() || B<=A || !UnitAtScalar.IsValidIndex(A) || !UnitAtScalar.IsValidIndex(B))
            {
                return false;
            }
            Out={UnitAtScalar[A],UnitAtScalar[B]};
            return Body.Mid(Out.Start,Out.End-Out.Start).Equals(Quote,ESearchCase::CaseSensitive);
        }
    };

    struct FNote
    {
        FString Name, Type, Detail, Props, Confidence, Query;
        int32 Chapter=0, Para=0, Site=INDEX_NONE;
        FSpan At;
    };

    struct FPlace
    {
        FString Name, Subtitle, Description, Items, Observation, Scope, Caution, Eras, Query;
        int32 Parent=INDEX_NONE;
        TArray<int32> Direct, Related, Exhibits;
        bool bRoom=false;
    };

    struct FSource
    {
        int32 Chapter=0;
        FString Anchor;
        FSpan At;
    };

    struct FExhibit
    {
        FString Title, Group, Citation, URL, Feature, Recreation, Limits, Query;
        TArray<FSource> Sources;
        TArray<int32> Places;
    };

    enum class EMode : uint8 { Novel, Place, Art, Search, About };
    enum class EKind : uint8 { Novel, Place, Note, Art };
    struct FResult
    {
        EKind Kind=EKind::Novel;
        int32 Index=0;
        FSpan At;
        int32 Pair=INDEX_NONE;
        FSpan Words{};
    };
    class SRubyFolio;
}

struct FRubyReaderState
{
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakPtr<RubyBook::SRubyFolio> Widget;
    TFunction<void(int32)> Dismiss;
    FString DataDirectory;
    int32 SiteCount=0;
    TArray<RubyBook::FVolume> Volumes;
    TArray<RubyBook::FPlace> Places;
    TArray<RubyBook::FNote> Notes;
    TArray<RubyBook::FExhibit> Art;
    TMap<TCHAR,TCHAR> Equivalents;
    TMap<uint32,TCHAR> RareEquivalents;
    int32 SizeLevel=1,ReadingMode=0;
    TFunction<void(int32)> SetBook;
    // A per-chapter reading position, independent of world or character saves.
    TArray<int32> ReadingPositions;
    FString LastSearch;

    FString Fold(const FString& S, TArray<int32>* Back=nullptr) const
    {
        static const TCHAR* Ignore=TEXT(" 　，、•·．《》〈〉。／—-【】|\r\n\t「」『』；：！？");
        FString Out;
        Out.Reserve(S.Len());
        if (Back) { Back->Reset(S.Len()+1); }
        for (int32 I=0; I<S.Len(); ++I)
        {
            const TCHAR C=S[I];
            if (FCString::Strchr(Ignore,C)) { continue; }
            // Index the original UTF-16 scalar once, even when a two-unit
            // historical form and its one-unit modern spelling compare equal.
            if (RubyBook::High(C) && I+1<S.Len() && RubyBook::Low(S[I+1]))
            {
                const uint32 Pair=(uint32(C)<<16)|uint32(S[I+1]);
                if (const TCHAR* Form=RareEquivalents.Find(Pair))
                {
                    Out.AppendChar(*Form);
                    if (Back) { Back->Add(I); }
                    ++I;
                    continue;
                }
            }
            const TCHAR* Repl=Equivalents.Find(C);
            Out.AppendChar(Repl ? *Repl : FChar::ToLower(C));
            if (Back) { Back->Add(I); }
        }
        if (Back) { Back->Add(S.Len()); }
        return Out;
    }

    bool Load(const FString& Directory)
    {
        using namespace RubyBook;
        FObject Library;
        if (!ReadObject(FPaths::Combine(Directory,TEXT("literature.json")),Library)) { return false; }
        const FObject* Norm=nullptr;
        if (Library->TryGetObjectField(TEXT("norm"),Norm) && Norm && Norm->IsValid())
        {
            for (const auto& Pair : (*Norm)->Values)
            {
                const FString V=Pair.Value->AsString();
                if (Pair.Key.Len()==1 && V.Len()==1) { Equivalents.Add(GetData(Pair.Key)[0],V[0]); }
                else if (Pair.Key.Len()==2 && V.Len()==1 && High(GetData(Pair.Key)[0]) && Low(GetData(Pair.Key)[1]))
                {
                    RareEquivalents.Add((uint32(GetData(Pair.Key)[0])<<16)|uint32(GetData(Pair.Key)[1]),V[0]);
                }
            }
        }

        for (const FValue& Value : Arr(Library,TEXT("chapters")))
        {
            const FObject O=Value->AsObject();
            if (Num(O,TEXT("n"))!=Volumes.Num()+1) { return false; }
            FVolume& Book=Volumes.AddDefaulted_GetRef();
            Book.Title=Str(O,TEXT("title"));
            Book.Body=Str(O,TEXT("body"));
            Book.URL=Str(O,TEXT("url"));
            if (Book.Title.IsEmpty() || Book.Body.IsEmpty()) { return false; }
            Book.UnitAtScalar.Reserve(Book.Body.Len()+1);
            for (int32 I=0; I<Book.Body.Len(); I=Next(Book.Body,I))
            {
                Book.UnitAtScalar.Add(I);
            }
            Book.UnitAtScalar.Add(Book.Body.Len());
            Book.Query=Fold(Book.Body,&Book.UnitAtFolded);
        }
        if (Volumes.Num()!=120) { return false; }
        ReadingPositions.Init(0,Volumes.Num());
        FObject Bilingual;
        if (!ReadObject(Directory/TEXT("NovelEN.json"),Bilingual))return false;
        const auto& Chapters=Arr(Bilingual,TEXT("chapters"));
        if(Chapters.Num()!=Volumes.Num())return false;
        int32 Paired=0,ChapterCount=0;
        for(int32 V=0;V<Volumes.Num();++V)
        {
            FVolume& Book=Volumes[V];
            const FObject O=Chapters[V]->AsObject();
            if(Num(O,TEXT("n"))!=V+1)return false;
            Book.Heading=Str(O,TEXT("heading"));
            int32 PrevEnd=0;
            for(const FValue& Row:Arr(O,TEXT("pairs")))
            {
                const FArray& Fields=Row->AsArray();
                if(Fields.Num()!=3)return false;
                const int32 First=int32(Fields[0]->AsNumber()),Last=First+int32(Fields[1]->AsNumber());
                const FString Text=Fields[2]->AsString();
                if(First<PrevEnd || Last<=First || Last>Book.Body.Len() || Text.IsEmpty() ||
                   !Book.Body.Mid(PrevEnd,First-PrevEnd).TrimStartAndEnd().IsEmpty())return false;
                Book.Pairs.Add(FTranslation{{First,Last},Text});
                ++Paired;PrevEnd=Last;
            }
            if(!Book.Pairs.IsEmpty())
            {
                if(!Book.Body.Mid(PrevEnd).TrimStartAndEnd().IsEmpty())return false;
                ++ChapterCount;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("HL_BILINGUAL chapters=%d pairs=%d"),ChapterCount,Paired);

        const FArray& SiteRefs=Arr(Library,TEXT("refs"));
        SiteCount=SiteRefs.Num();
        for (const FValue& Value : Arr(Library,TEXT("notes")))
        {
            const FObject O=Value->AsObject();
            FNote& N=Notes.AddDefaulted_GetRef();
            N.Chapter=Num(O,TEXT("n"),0)-1;
            N.Para=Num(O,TEXT("para"),0);
            const bool bVerse=O && O->HasField(TEXT("title"));
            N.Name=Str(O,bVerse?TEXT("title"):TEXT("name"));
            N.Type=Str(O,bVerse?TEXT("type"):TEXT("level"));
            N.Detail=bVerse ? (FString(TEXT("所繫地點　"))+Str(O,TEXT("place"))) : Str(O,TEXT("notes"));
            N.Props=Join(Arr(O,TEXT("props")));
            N.Confidence=Str(O,TEXT("certainty"));
            const TArray<int32> M=Indices(Arr(O,TEXT("match")),SiteCount);
            if (M.IsEmpty() || !Volumes.IsValidIndex(N.Chapter)) { return false; }
            N.Site=M[0];
            FVolume& Book=Volumes[N.Chapter];
            if (!Book.Locate(O,Str(O,bVerse?TEXT("text"):TEXT("anchor")),N.At))
            {
                UE_LOG(LogTemp, Error, TEXT("Honglou anchor mismatch in chapter %d, note %d"), N.Chapter+1,Notes.Num()-1);
                return false;
            }
            Book.Notes.Add(Notes.Num()-1);
            N.Query=Fold(N.Name+TEXT("|")+N.Type+TEXT("|")+N.Detail+TEXT("|")+N.Props);
            N.Query+=Fold(RubyLex::EnglishText(N.Name)+TEXT("|")+RubyLex::EnglishText(N.Detail)+TEXT("|")+RubyLex::EnglishText(N.Props));
        }

        for (const FValue& Value : Arr(Library,TEXT("art")))
        {
            const FObject O=Value->AsObject();
            FExhibit& A=Art.AddDefaulted_GetRef();
            A.Title=Str(O,TEXT("title"));
            A.Group=Str(O,TEXT("category"));
            A.Citation=Str(O,TEXT("source"));
            A.URL=Str(O,TEXT("url"));
            A.Feature=Str(O,TEXT("feature"));
            A.Recreation=Str(O,TEXT("implementation"));
            A.Limits=Str(O,TEXT("limits"));
            A.Places=Indices(Arr(O,TEXT("match")),SiteCount);
            A.Query=Fold(A.Title+TEXT("|")+A.Group+TEXT("|")+A.Citation+TEXT("|")+A.Feature+
                         TEXT("|")+A.Recreation+TEXT("|")+A.Limits+TEXT("|")+Join(Arr(O,TEXT("places"))));
            A.Query+=Fold(RubyLex::EnglishText(A.Title)+TEXT("|")+RubyLex::EnglishText(A.Group)+TEXT("|")+
                RubyLex::EnglishText(A.Feature)+TEXT("|")+RubyLex::EnglishText(A.Recreation)+TEXT("|")+RubyLex::EnglishText(A.Citation));
            for (const FValue& Ref : Arr(O,TEXT("references")))
            {
                const FObject R=Ref->AsObject();
                FSource& Source=A.Sources.AddDefaulted_GetRef();
                Source.Chapter=Num(R,TEXT("n"),0)-1;
                Source.Anchor=Str(R,TEXT("anchor"));
                if (!Volumes.IsValidIndex(Source.Chapter) || !Volumes[Source.Chapter].Locate(R,Source.Anchor,Source.At))
                {
                    return false;
                }
            }
        }
        for (FVolume& Book : Volumes)
        {
            Book.UnitAtScalar.Empty();
            Book.Notes.Sort([this](int32 A,int32 B) { return Notes[A].At.Start<Notes[B].At.Start; });
        }

        FObject Garden;
        if (!ReadObject(FPaths::Combine(Directory,TEXT("garden.json")),Garden)) { return false; }
        const FArray& Sites=Arr(Garden,TEXT("places"));
        const FArray& Rooms=Arr(Garden,TEXT("rooms"));
        const FArray& Info=Arr(Library,TEXT("roominfo"));
        const FArray& Study=Arr(Library,TEXT("roomstudy"));
        if (Sites.Num()!=SiteCount || Sites.IsEmpty() || Rooms.Num()!=Info.Num() || Rooms.Num()!=Study.Num()) { return false; }
        Places.Reserve(SiteCount+Rooms.Num());
        for (int32 I=0; I<Sites.Num(); ++I)
        {
            const FObject O=Sites[I]->AsObject();
            FPlace& Loc=Places.AddDefaulted_GetRef();
            Loc.Name=Str(O,TEXT("name"));
            Loc.Subtitle=Str(O,TEXT("area"))+TEXT("　·　")+Str(O,TEXT("kind"));
            Loc.Description=Str(O,TEXT("desc"));
            Loc.Direct=Indices(SiteRefs[I]->AsArray(),Notes.Num());
            Loc.Query=Fold(Loc.Name+TEXT("|")+Loc.Subtitle+TEXT("|")+Join(Arr(O,TEXT("alias")))+TEXT("|")+Loc.Description);
        }
        for (int32 I=0; I<Art.Num(); ++I)
        {
            for (const int32 P : Art[I].Places) { Places[P].Exhibits.AddUnique(I); }
        }
        for (int32 I=0; I<Rooms.Num(); ++I)
        {
            const FObject O=Rooms[I]->AsObject();
            const FObject Detail=Study[I]->AsObject();
            const FArray& Fixed=Info[I]->AsArray();
            if (Fixed.Num()<4 || !Detail) { return false; }
            FPlace& Loc=Places.AddDefaulted_GetRef();
            Loc.bRoom=true;
            Loc.Name=Str(O,TEXT("name"));
            Loc.Subtitle=Str(O,TEXT("building"))+TEXT("　·　")+Fixed[0]->AsString();
            const int32 Floor=Num(O,TEXT("level"),0)+1;
            if (Floor>1) { Loc.Subtitle+=FString::Printf(TEXT("　·　%d 樓"),Floor); }
            Loc.Items=Join(Fixed[3]->AsArray());
            Loc.Parent=static_cast<int32>(Fixed[1]->AsNumber());
            if (Loc.Parent<0) { Loc.Parent=static_cast<int32>(Fixed[2]->AsNumber()); }
            Loc.Scope=Str(Detail,TEXT("scope"));
            Loc.Caution=Str(Detail,TEXT("limits"));
            Loc.Observation=Str(Detail,TEXT("observation"));
            Loc.Eras=Join(Arr(Detail,TEXT("eras")));
            Loc.Direct=Indices(Arr(Detail,TEXT("direct")),Notes.Num());
            Loc.Related=Indices(Arr(Detail,TEXT("related")),Notes.Num());
            if (Loc.Parent>=0 && Loc.Parent<SiteCount) { Loc.Exhibits=Places[Loc.Parent].Exhibits; }
            Loc.Query=Fold(Loc.Name+TEXT("|")+Loc.Subtitle+TEXT("|")+Loc.Items+TEXT("|")+Loc.Observation);
        }
        for(auto& Loc:Places)
        {
            Loc.Query+=Fold(RubyLex::EnglishText(Loc.Name)+TEXT("|")+RubyLex::EnglishText(Loc.Subtitle)+TEXT("|")+
                RubyLex::EnglishText(Loc.Items)+TEXT("|")+RubyLex::EnglishText(Loc.Description));
        }
        DataDirectory=Directory;
        return true;
    }
};


namespace RubyBook
{
    // All measurements below are in reference canvas units. A single scale
    // box maps the book, page menus and hit targets into the viewport.
    static FLinearColor Pigment(uint32 RGB, float Alpha=1.f)
    {
        FLinearColor Out=FLinearColor::FromSRGBColor(FColor(
            static_cast<uint8>(RGB>>16),static_cast<uint8>(RGB>>8),static_cast<uint8>(RGB)));
        Out.A=Alpha;
        return Out;
    }

    static const FLinearColor Ink=Pigment(0x183c39);
    static const FLinearColor BodyInk=Pigment(0x313931);
    static const FLinearColor InkLight=Pigment(0x22665b);
    static const FLinearColor Dust=Pigment(0x6f634d);
    static const FLinearColor Red=Pigment(0xa43e2c);
    static const FLinearColor Gold=Pigment(0xcdab70);
    static const FLinearColor Cream=Pigment(0xffefcd);
    static const FLinearColor Paper=Pigment(0xf8f1df);
    static const FLinearColor Ivory=Pigment(0xefe5cc);
    static const FLinearColor Faint=Pigment(0xd6c5a1);
    static constexpr int32 PageLength=8;
    using FNode=TSharedRef<SWidget>;
    using FColumn=TSharedRef<SVerticalBox>;
    using FRow=TSharedRef<SHorizontalBox>;

    static FNode PaintBox(FLinearColor Color, const FNode& Child, FMargin Pad=FMargin(0))
    {
        return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
               .BorderBackgroundColor(Color).Padding(Pad)[Child];
    }

    static FNode Type(const FString& Line, int32 Size, FLinearColor Color, bool bBrush=false, bool bWrap=false)
    {
        return SNew(STextBlock)
            .Text(FText::FromString(FRubyTypography::Print(RubyLex::Text(Line)))).ColorAndOpacity(FSlateColor(Color))
            .Font(bBrush && !RubyLex::English() ? FRubyTypography::Brush(Size) : FRubyTypography::Text(Size))
            .TextShapingMethod(ETextShapingMethod::FullShaping)
            .AutoWrapText(bWrap).LineHeightPercentage(bWrap?1.31f:1.0f);
    }

    static FNode Fit(const FNode& Item)
    {
        return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            .HAlign(HAlign_Left).VAlign(VAlign_Center)[Item];
    }

    static FNode Sized(const FNode& Child, float Width, float Height)
    {
        return SNew(SBox).WidthOverride(Width).HeightOverride(Height)[Child];
    }

    static void Divider(const FColumn& To, FLinearColor Color=Faint, float After=12.f)
    {
        To->AddSlot().AutoHeight().Padding(0,0,0,After)
        [ SNew(SBox).HeightOverride(1.f)[PaintBox(Color,SNew(SSpacer))] ];
    }

    static void Para(const FColumn& To, const FString& S, int32 Size=16, FLinearColor Color=BodyInk, float Gap=12.f)
    {
        if (S.IsEmpty()) { return; }
        To->AddSlot().AutoHeight().Padding(0,0,10,Gap)[Type(S,Size,Color,false,true)];
    }

    static void Part(const FColumn& To, const FString& Title, const FString& Text)
    {
        if (Text.IsEmpty()) { return; }
        To->AddSlot().AutoHeight().Padding(0,1,0,4)[Type(Title,21,InkLight,true)];
        Para(To,Text,16,BodyInk,14.f);
    }

    static void Push(const FRow& To, const FNode& Child, float Width, float Height=45.f, float Gap=10.f)
    {
        To->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,Gap,0)[Sized(Child,Width,Height)];
    }

    static FString ChapterLabel(int32 Index)
    {
        return (RubyLex::English()?FString::Printf(TEXT("Chapter %d"),Index+1):FString::Printf(TEXT("第 %d 回"),Index+1));
    }

    static FButtonStyle PaintButton(FLinearColor Normal, FLinearColor Hover, FLinearColor Pressed)
    {
        FButtonStyle Style;
        Style.SetNormal(FSlateColorBrush(Normal)).SetHovered(FSlateColorBrush(Hover)).SetPressed(FSlateColorBrush(Pressed));
        Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
        return Style;
    }

    class SRubyFolio final : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SRubyFolio) {}
            SLATE_ARGUMENT(TSharedPtr<FRubyReaderState>, Library)
        SLATE_END_ARGS()

        void Construct(const FArguments& Arguments)
        {
            Data=Arguments._Library;
            Quiet=PaintButton(Pigment(0xe8ddc2),Pigment(0xddcba5),Pigment(0xd1b987));
            Loud=PaintButton(Ink,InkLight,Pigment(0x0c2c29));
            Head=PaintButton(Pigment(0x204942),Pigment(0x31675b),Ink);
            Chosen=PaintButton(Cream,Paper,Gold);
            Seal=PaintButton(Red,Pigment(0xb8543d),Pigment(0x8e3629));
            Unavailable=PaintButton(Pigment(0xe5dece),Pigment(0xe5dece),Pigment(0xe5dece));
            ChildSlot
            [
                PaintBox(Pigment(0x071a19,.89f),
                    SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                    [
                        SNew(SBox).WidthOverride(1500.f).HeightOverride(920.f)
                        [
                            PaintBox(Gold,SNew(SBox).Padding(3.f)[SAssignNew(Canvas,SBox)],FMargin(1.f))
                        ]
                    ],FMargin(18))
            ];
        }

        void Begin(int32 Chapter, int32 Room, int32 Site, int32 Start, int32 Length)
        {
            Volume=FMath::Clamp(Chapter-1,0,Data->Volumes.Num()-1);
            if (Start>=0 && Length>0) { GoBook(Volume,Start,Start+Length); return; }
            int32 Id=Site;
            if (Room>=0 && Room<Data->Places.Num()-Data->SiteCount) { Id=Data->SiteCount+Room; }
            if (Data->Places.IsValidIndex(Id)) { GoPlace(Id); }
            else { GoBook(Volume); }
        }

        bool Lookup(const FString& Term,int32 Occurrence)
        {
            Query(Term);
            if(!Found[0].IsValidIndex(Occurrence))return false;
            const auto Hit=Found[0][Occurrence];
            Choose(Hit);
            return Mode==EMode::Novel && Volume==Hit.Index && CurrentPage<PageCount() &&
                (Hit.Pair<0 || (FindPair==Hit.Pair && FindText.End>FindText.Start));
        }

        virtual bool SupportsKeyboardFocus() const override { return true; }

        virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& E) override
        {
            if (E.GetKey()==EKeys::Escape)
            {
                Exit(INDEX_NONE);
                return FReply::Handled();
            }
            if (E.IsControlDown() && E.GetKey()==EKeys::F)
            {
                ShowSearch();
                return FReply::Handled();
            }
            return FReply::Unhandled();
        }

        virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
        {
            return Press(E.GetKey()) ? FReply::Handled() : FReply::Unhandled();
        }

        virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent& E) override
        {
            if (Mode==EMode::Novel && !FMath::IsNearlyZero(E.GetWheelDelta()))
            {
                Turn(E.GetWheelDelta()<0.f ? 1 : -1);
            }
            return FReply::Handled();
        }

        virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override
        {
            return FReply::Handled().SetUserFocus(SharedThis(this),EFocusCause::Mouse);
        }

        bool Press(const FKey& Key)
        {
            if (Key==EKeys::Escape) { Exit(INDEX_NONE); return true; }
            if (Edit && (Edit->HasKeyboardFocus() || Edit->HasFocusedDescendants())) { return false; }
            if (Key==EKeys::F) { ShowSearch(); return true; }
            if (Key==EKeys::Left || Key==EKeys::PageUp) { Turn(-1); return true; }
            if (Key==EKeys::Right || Key==EKeys::PageDown || Key==EKeys::SpaceBar) { Turn(1); return true; }
            if (Mode==EMode::Novel)
            {
                if(Key==EKeys::B){ReadAs((Data->ReadingMode+1)%3);return true;}
                if (Key==EKeys::Home) { CurrentPage=0; Draw(); return true; }
                if (Key==EKeys::End) { CurrentPage=PageCount()-1; Draw(); return true; }
                if (Key==EKeys::Add || Key==EKeys::Equals) { ResizeBook(1); return true; }
                if (Key==EKeys::Subtract || Key==EKeys::Hyphen) { ResizeBook(-1); return true; }
            }
            return false;
        }

    private:
        TSharedPtr<FRubyReaderState> Data;
        TSharedPtr<SBox> Canvas;
        TSharedPtr<SEditableTextBox> Edit;
        FButtonStyle Quiet,Loud,Head,Chosen,Seal,Unavailable;
        EMode Mode=EMode::Novel;
        int32 Volume=0, Place=INDEX_NONE, Exhibit=0, ActiveNote=INDEX_NONE, ListPage=0;
        TArray<int32> Refs;
        TArray<FSpan> Lines;
        FSpan Mark;
        int32 CurrentPage=0, RowsPerPage=14, FontSize=18;
        float RowHeight=41.f;
        FString SearchTerm;
        bool bSearched=false;
        TArray<FResult> Found[4];
        int32 Group=0, SearchPage=0;
        FString CopyStatus;

        FNode Click(const FNode& Label, TFunction<void()> Fn, const FButtonStyle& Style, bool bEnabled=true)
        {
            return SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(8,2))
                .IsEnabled(bEnabled).IsFocusable(false).HAlign(HAlign_Fill).VAlign(VAlign_Center)
                .OnClicked_Lambda([Fn=MoveTemp(Fn)]()
                {
                    Fn();
                    return FReply::Handled();
                })[Label];
        }

        FNode Button(const FString& Label, TFunction<void()> Fn, bool bStrong=false, bool bEnabled=true, int32 Size=15)
        {
            const FLinearColor Color=!bEnabled?Dust:(bStrong?Cream:Ink);
            return Click(SNew(SBox).HAlign(HAlign_Center)[Fit(Type(Label,Size,Color))],MoveTemp(Fn),
                         bEnabled?(bStrong?Loud:Quiet):Unavailable,bEnabled);
        }

        void Exit(int32 Id)
        {
            if (Data->Dismiss)
            {
                TFunction<void(int32)> Notify=Data->Dismiss;
                Notify(Id);
            }
        }

        #include "RubyParallel.inl"
        int32 PageCount() const { return FMath::Max(1,(Lines.Num()+RowsPerPage-1)/RowsPerPage); }
        int32 PageStart() const
        {
            const int32 At=CurrentPage*RowsPerPage;
            return Lines.IsValidIndex(At) ? Lines[At].Start : 0;
        }

        int32 NearbyNote() const
        {
            int32 Result=INDEX_NONE;
            int32 Distance=MAX_int32;
            const int32 Raw=Mark.End>Mark.Start ? Mark.Start : PageStart();
            for (const int32 Id : Data->Volumes[Volume].Notes)
            {
                const int32 Gap=FMath::Abs(Data->Notes[Id].At.Start-Raw);
                if (Gap<Distance) { Result=Id; Distance=Gap; }
            }
            return Result;
        }

        void LayoutBook(int32 At)
        {
            const int32 Choice=Data->SizeLevel;
            FontSize=Choice==0 ? 16 : (Choice==1 ? 19 : 23);
            RowsPerPage=Choice==0 ? 17 : (Choice==1 ? 14 : 12);
            RowHeight=604.f/static_cast<float>(RowsPerPage);
            const auto& Current=Data->Volumes[Volume];
            ReadingMode=Current.Pairs.IsEmpty()?0:Data->ReadingMode;
            ParallelRows.Reset();
            if(ReadingMode)TwoColumns(Current,Choice==0?18:(Choice==1?15:12));
            else Lines=BreakLines(Current.Body, Choice==0?45:(Choice==1?38:31));
            CurrentPage=0;
            for (int32 I=0; I<Lines.Num(); ++I)
            {
                if (At>=Lines[I].Start && At<Lines[I].End) { CurrentPage=I/RowsPerPage; break; }
            }
        }

        void ResizeBook(int32 Delta)
        {
            const int32 Current=Mark.End>Mark.Start?Mark.Start:PageStart();
            Data->SizeLevel=FMath::Clamp(Data->SizeLevel+Delta,0,2);
            LayoutBook(Current);
            Draw();
        }

        void GoBook(int32 Index, int32 At=INDEX_NONE, int32 End=0)
        {
            if (!Data->Volumes.IsValidIndex(Index)) { return; }
            Volume=Index;
            FindPair=INDEX_NONE;FindText={};
            Mode=EMode::Novel;
            ListPage=Volume/PageLength;
            Mark=At!=INDEX_NONE && End>At ? FSpan{At,End} : FSpan{};
            LayoutBook(At==INDEX_NONE ? Data->ReadingPositions[Index] : At);
            Draw();
        }

        void GoPlace(int32 Index, int32 Reference=INDEX_NONE)
        {
            if (!Data->Places.IsValidIndex(Index)) { return; }
            Place=Index;
            const FPlace& Loc=Data->Places[Index];
            Mode=EMode::Place;
            Refs=Loc.Direct;
            for (const int32 Ref : Loc.Related) { Refs.AddUnique(Ref); }
            ActiveNote=Refs.Contains(Reference) ? Reference : (Refs.IsEmpty()?INDEX_NONE:Refs[0]);
            ListPage=FMath::Max(0,Refs.IndexOfByKey(ActiveNote))/PageLength;
            if (!Loc.Exhibits.IsEmpty()) { Exhibit=Loc.Exhibits[0]; }
            Draw();
        }

        void GoArt(int32 Index)
        {
            if (!Data->Art.IsValidIndex(Index)) { return; }
            Exhibit=Index;
            Mode=EMode::Art;
            ListPage=Index/PageLength;
            Draw();
        }

        void GoNote(int32 Id)
        {
            if (!Data->Notes.IsValidIndex(Id)) { return; }
            const FNote& N=Data->Notes[Id];
            GoBook(N.Chapter,N.At.Start,N.At.End);
        }

        void Turn(int32 Step)
        {
            if (Mode==EMode::Novel)
            {
                const int32 NewPage=CurrentPage+Step;
                if (NewPage>=PageCount() || NewPage<0)
                {
                    const int32 NewVolume=Volume+Step;
                    if (!Data->Volumes.IsValidIndex(NewVolume)) { return; }
                    Volume=NewVolume;
                    ListPage=Volume/PageLength;
                    LayoutBook(0);
                    CurrentPage=Step>0 ? 0 : PageCount()-1;
                }
                else { CurrentPage=NewPage; }
                Mark={};FindPair=INDEX_NONE;FindText={};
            }
            else if (Mode==EMode::Search)
            {
                SearchPage=FMath::Clamp(SearchPage+Step,0,FMath::Max(0,Found[Group].Num()-1)/PageLength);
            }
            else if (Mode==EMode::Place && !Refs.IsEmpty())
            {
                const int32 NextIndex=FMath::Clamp(Refs.IndexOfByKey(ActiveNote)+Step,0,Refs.Num()-1);
                ActiveNote=Refs[NextIndex];
                ListPage=NextIndex/PageLength;
            }
            else if (Mode==EMode::Art && !Data->Art.IsEmpty())
            {
                Exhibit=FMath::Clamp(Exhibit+Step,0,Data->Art.Num()-1);
                ListPage=Exhibit/PageLength;
            }
            else { return; }
            Draw();
        }

        void Tab(EMode To)
        {
            if (To==EMode::Novel)
            {
                if (Mode==EMode::Place && ActiveNote!=INDEX_NONE) { GoNote(ActiveNote); }
                else { GoBook(Volume); }
            }
            else if (To==EMode::Place)
            {
                if (Data->Places.IsValidIndex(Place)) { GoPlace(Place,ActiveNote); }
                else
                {
                    const int32 Id=NearbyNote();
                    GoPlace(Id==INDEX_NONE ? 0 : Data->Notes[Id].Site,Id);
                }
            }
            else if (To==EMode::Art) { GoArt(Exhibit); }
            else if (To==EMode::Search) { ShowSearch(); }
            else { Mode=To; Draw(); }
        }

        FNode Top()
        {
            FRow Bar=SNew(SHorizontalBox);
            Push(Bar,PaintBox(Red,SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [Type(TEXT("甲"),26,Cream,true)]),48,49,16);
            Push(Bar,Fit(Type(TEXT("園中對讀"),32,Cream,true)),224,61,18);
            struct FTab { const TCHAR* Title; EMode Kind; float Width; };
            const FTab Tabs[]={{TEXT("此景原文"),EMode::Place,154},{TEXT("程甲本全文"),EMode::Novel,178},
                {TEXT("建築與器用"),EMode::Art,178},{TEXT("檢索"),EMode::Search,117},{TEXT("凡例"),EMode::About,109}};
            for (const FTab& Item : Tabs)
            {
                const bool bHere=Mode==Item.Kind;
                const EMode Value=Item.Kind;
                Push(Bar,Click(SNew(SBox).HAlign(HAlign_Center)[Fit(Type(Item.Title,16,bHere?Ink:Cream))],
                    [this,Value](){ Tab(Value); },bHere?Chosen:Head),Item.Width,47,8);
            }
            Bar->AddSlot().FillWidth(1.f)[SNew(SSpacer)];
            Push(Bar,Click(SNew(SBox).HAlign(HAlign_Center)[Type(TEXT("返回　Esc"),15,Cream)],
                [this](){ Exit(INDEX_NONE); },Seal),148,47,0);
            return PaintBox(Ink,Bar,FMargin(27,10));
        }

        FNode ListTile(const FString& Title, const FString& Caption, bool bSelected, TFunction<void()> Action)
        {
            FColumn Pair=SNew(SVerticalBox);
            Pair->AddSlot().AutoHeight().Padding(7,1,6,2)[Fit(Type(Short(Title,14),15,bSelected?Cream:Ink))];
            Pair->AddSlot().AutoHeight().Padding(7,0,6,1)[Fit(Type(Short(Caption,17),13,bSelected?Gold:Dust))];
            return Click(Pair,MoveTemp(Action),bSelected?Loud:Quiet);
        }

        FNode Pager(int32 Current, int32 Total, bool bResults)
        {
            const int32 Last=FMath::Max(0,Total-1)/PageLength;
            FRow Row=SNew(SHorizontalBox);
            Push(Row,Button(TEXT("上一列"),[this,bResults]()
            {
                if (bResults) { Turn(-1); } else { --ListPage; Draw(); }
            },false,Current>0,14),94,42,0);
            Row->AddSlot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
                [Type(FString::Printf(TEXT("%d / %d"),Current+1,Last+1),14,Dust)];
            Push(Row,Button(TEXT("下一列"),[this,bResults]()
            {
                if (bResults) { Turn(1); } else { ++ListPage; Draw(); }
            },false,Current<Last,14),94,42,0);
            return Row;
        }

        FNode Catalogue()
        {
            FColumn Left=SNew(SVerticalBox);
            const int32 Count=Mode==EMode::Novel ? Data->Volumes.Num() : Mode==EMode::Place ? Refs.Num() : Data->Art.Num();
            ListPage=FMath::Clamp(ListPage,0,FMath::Max(0,Count-1)/PageLength);
            const FString Heading=Mode==EMode::Novel ? TEXT("回目") : Mode==EMode::Place ? TEXT("原文索引") : TEXT("清代器用");
            Left->AddSlot().AutoHeight().Padding(5,1,0,12)[Fit(Type(RubyLex::English()?(FString::FromInt(Count)+TEXT("  ")+(Mode==EMode::Novel?TEXT("chapters"):Mode==EMode::Place?TEXT("passages"):TEXT("objects"))):Heading+TEXT("　")+FString::FromInt(Count),22,Red,true))];
            Divider(Left);
            const int32 First=ListPage*PageLength;
            for (int32 I=First; I<FMath::Min(First+PageLength,Count); ++I)
            {
                FString Label,Sub;
                bool bCurrent=false;
                if (Mode==EMode::Novel)
                {
                    TArray<FString> Split;
                    Data->Volumes[I].Title.ParseIntoArray(Split,TEXT("　"),true);
                    Label=ChapterLabel(I)+(Split.Num()>1 ? TEXT("　")+Split[1] : TEXT(""));
                    Sub=Split.Num()>2 ? Split[2] : Data->Volumes[I].Title;
                    if(RubyLex::English())
                    {
                        Label=ChapterLabel(I);
                        Sub=Data->Volumes[I].Heading;
                        int32 Cut=0;
                        Cut=Sub.Find(TEXT(" · "));
                        if(Cut>=0)Sub=Sub.Mid(Cut+3);
                    }
                    bCurrent=I==Volume;
                }
                else if (Mode==EMode::Place)
                {
                    const FNote& N=Data->Notes[Refs[I]];
                    Label=ChapterLabel(N.Chapter)+TEXT("　")+N.Name;
                    const FString Source=I<Data->Places[Place].Direct.Num()?TEXT("") : TEXT("同宅　");
                    Sub=Source+N.Type+TEXT(" · ")+N.Confidence+(RubyLex::English()?FString::Printf(TEXT("  · ¶%d"),N.Para):FString::Printf(TEXT(" · 第%d段"),N.Para));
                    bCurrent=Refs[I]==ActiveNote;
                }
                else
                {
                    Label=Data->Art[I].Title;
                    Sub=Data->Art[I].Group;
                    bCurrent=I==Exhibit;
                }
                Left->AddSlot().AutoHeight().Padding(0,0,0,7)[SNew(SBox).HeightOverride(72)
                    [ListTile(Label,Sub,bCurrent,[this,I]()
                    {
                        if (Mode==EMode::Novel) { GoBook(I); }
                        else if (Mode==EMode::Place && Refs.IsValidIndex(I)) { ActiveNote=Refs[I]; Draw(); }
                        else if (Mode==EMode::Art) { GoArt(I); }
                    })]];
            }
            if (Count==0) { Para(Left,TEXT("此間未另繫可定位的原文。可查看陳設記錄與同類器用。"),15,Dust); }
            Left->AddSlot().FillHeight(1)[SNew(SSpacer)];
            Left->AddSlot().AutoHeight()[Pager(ListPage,Count,false)];
            return Left;
        }


        FNode ReadVolume()
        {
            const FVolume& Book=Data->Volumes[Volume];
            Data->ReadingPositions[Volume]=PageStart();
            FColumn Col=SNew(SVerticalBox);
            FRow Title=SNew(SHorizontalBox);
            Title->AddSlot().FillWidth(1).Padding(0,0,12,0)
                [SNew(SBox).HeightOverride(59.f)[Fit(Type(ReadingMode==1?Book.Heading:Book.Title,25,Ink,true))]];
            if(!Book.Pairs.IsEmpty())
            {
                Push(Title,Button(TEXT("繁中"),[this](){ReadAs(0);},ReadingMode==0,true,14),70,40,5);
                Push(Title,Button(TEXT("English"),[this](){ReadAs(1);},ReadingMode==1,true,14),92,40,5);
                Push(Title,Button(RubyLex::English()?TEXT("Both  B"):TEXT("對讀  B"),[this](){ReadAs(2);},ReadingMode==2,true,14),102,40,14);
            }
            Push(Title,Button(TEXT("小字"),[this](){ResizeBook(-1);},false,Data->SizeLevel>0,14),74,40,6);
            Push(Title,Button(TEXT("大字"),[this](){ResizeBook(1);},false,Data->SizeLevel<2,14),74,40,0);
            Col->AddSlot().AutoHeight().Padding(0,0,0,10)[Title];
            Divider(Col,Faint,13.f);

            const int32 First=CurrentPage*RowsPerPage;
            for (int32 I=First; I<FMath::Min(First+RowsPerPage,Lines.Num()); ++I)
            {
                if(ReadingMode && ParallelRows.IsValidIndex(I))
                {
                    Col->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(RowHeight)[SpreadRow(Book,I)]];
                    continue;
                }
                const FSpan& At=Lines[I];
                const FString Row=Book.Body.Mid(At.Start,At.End-At.Start).Replace(TEXT("\n"),TEXT("")).Replace(TEXT("\r"),TEXT(""));
                const bool bMatch=Mark.End>At.Start && Mark.Start<At.End;
                const int32 A=FMath::Max(At.Start,Mark.Start);
                const int32 B=FMath::Min(At.End,Mark.End);
                const FString Highlight=bMatch ? Book.Body.Mid(A,B-A).TrimStartAndEnd() : FString();
                FNode Glyphs=SNew(STextBlock).Text(FText::FromString(FRubyTypography::Print(Row)))
                    .Font(FRubyTypography::Text(FontSize)).AutoWrapText(false)
                    .TextShapingMethod(ETextShapingMethod::FullShaping)
                    .ColorAndOpacity(FSlateColor(bMatch?Red:BodyInk))
                    .HighlightColor(FLinearColor(.81f,.63f,.26f,.25f))
                    .HighlightText(FText::FromString(FRubyTypography::Print(Highlight)));
                FNode Content=Fit(Glyphs);
                if (bMatch) { Content=PaintBox(Pigment(0xf2dfb5),Content); }
                Col->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(RowHeight)[Content]];
            }
            Col->AddSlot().FillHeight(1)[SNew(SSpacer)];
            Divider(Col,Faint,13.f);
            FRow Foot=SNew(SHorizontalBox);
            Push(Foot,Button(TEXT("上一頁"),[this](){Turn(-1);},false,Volume>0 || CurrentPage>0),116);
            const int32 Near=NearbyNote();
            if (Near!=INDEX_NONE)
            {
                Push(Foot,Button(TEXT("對讀　")+Short(Data->Notes[Near].Name,9),[this,Near]()
                {
                    GoPlace(Data->Notes[Near].Site,Near);
                }),235);
            }
            Foot->AddSlot().FillWidth(1).VAlign(VAlign_Center).HAlign(HAlign_Center)
                [Type((RubyLex::English()?FString::Printf(TEXT("Chengjia · Chapter %d · %d / %d"),Volume+1,CurrentPage+1,PageCount()):FString::Printf(TEXT("程甲本　·　第 %d 回　·　%d / %d"),Volume+1,CurrentPage+1,PageCount())),15,Dust)];
            Push(Foot,Button(TEXT("下一頁"),[this](){Turn(1);},true,
                CurrentPage+1<PageCount() || Volume+1<Data->Volumes.Num()),116,45,0);
            Col->AddSlot().AutoHeight()[Foot];
            return Col;
        }

        FNode ReadLocation()
        {
            const FPlace& Loc=Data->Places[Place];
            FColumn Col=SNew(SVerticalBox);
            FRow Title=SNew(SHorizontalBox);
            Title->AddSlot().FillWidth(1)[SNew(SBox).HeightOverride(57)[Fit(Type(Loc.Name,29,Ink,true))]];
            Push(Title,Button(TEXT("輿圖定位"),[this](){ Exit(Place); },true),152,46,0);
            Col->AddSlot().AutoHeight()[Title];
            Para(Col,Loc.Subtitle+(Loc.Scope.IsEmpty()?FString():TEXT("　·　")+Loc.Scope),15,Dust,11);
            Divider(Col);
            FColumn Contents=SNew(SVerticalBox);
            if (Data->Notes.IsValidIndex(ActiveNote))
            {
                const FNote& N=Data->Notes[ActiveNote];
                const FVolume& Book=Data->Volumes[N.Chapter];
                const bool bRelated=!Loc.Direct.Contains(ActiveNote);
                const int32 Before=Advance(Book.Body,N.At.Start,-56);
                const int32 After=Advance(Book.Body,N.At.End,87);
                const FString Excerpt=(Before>0?FString(TEXT("…")):FString())+
                    Book.Body.Mid(Before,After-Before)+(After<Book.Body.Len()?TEXT("…"):TEXT(""));
                const FString Passage=Book.Body.Mid(N.At.Start,N.At.End-N.At.Start);
                Para(Contents,Book.Title,18,Red,5);
                const FString Origin=bRelated?TEXT("同宅參照　"):TEXT("");
                Para(Contents,Origin+N.Name+TEXT("　·　")+N.Type+TEXT("　·　繫地")+N.Confidence+
                    (RubyLex::English()?FString::Printf(TEXT("  · ¶%d"),N.Para):FString::Printf(TEXT("　·　第 %d 段"),N.Para)),14,Dust,11);
                Contents->AddSlot().AutoHeight().Padding(0,0,12,12)
                    [PaintBox(Ivory,SNew(STextBlock).Text(FText::FromString(FRubyTypography::Print(InLine(Excerpt))))
                        .AutoWrapText(true).TextShapingMethod(ETextShapingMethod::FullShaping)
                        .LineHeightPercentage(1.32f).Font(FRubyTypography::Text(18))
                        .HighlightText(FText::FromString(FRubyTypography::Print(InLine(Passage))))
                        .HighlightColor(FLinearColor(.83f,.53f,.21f,.42f))
                        .ColorAndOpacity(FSlateColor(BodyInk)),FMargin(21,16))];
                if(RubyLex::English() || Data->ReadingMode!=0)
                {
                    for(const auto& Pair:Book.Pairs)
                    {
                        if(Pair.Source.End>N.At.Start && Pair.Source.Start<N.At.End)
                            Para(Contents,Pair.Translation,16,Ink,12);
                    }
                }
                Para(Contents,N.Detail,16,Ink,8);
                if (bRelated) { Para(Contents,TEXT("這段文字涉及同宅，不能據此斷定所述器物就在本室。"),14,Red); }
                if (!N.Props.IsEmpty()) { Para(Contents,TEXT("小說器物索引　")+N.Props,15,Dust); }
            }
            if (!Loc.Description.IsEmpty()) { Part(Contents,TEXT("園中所見"),Loc.Description); }
            if (Loc.bRoom)
            {
                Part(Contents,TEXT("室內陳設"),Loc.Items.IsEmpty()?FString(TEXT("目前未辨出獨立陳設。")):Loc.Items);
                Part(Contents,TEXT("章回對照"),Loc.Observation);
                if (!Loc.Eras.IsEmpty()) { Para(Contents,TEXT("關聯回次　")+Loc.Eras,14,Dust,8); }
                Para(Contents,Loc.Caution,15,Red);
            }
            if (Refs.IsEmpty() && !Loc.bRoom)
            {
                Para(Contents,TEXT("這個地點沒有可單獨定位的原文。房間、用具與行走空間依場景需要推想。"),16,Dust);
            }
            Col->AddSlot().FillHeight(1.f).Padding(0,0,0,10)[SNew(SScrollBox)+SScrollBox::Slot()[Contents]];
            Divider(Col);
            FRow Foot=SNew(SHorizontalBox);
            Push(Foot,Button(TEXT("查看本回全文"),[this](){ GoNote(ActiveNote); },true,ActiveNote!=INDEX_NONE),180);
            Push(Foot,Button(Loc.Exhibits.IsEmpty()?TEXT("全部器用"):TEXT("相關器用"),[this]()
            {
                const TArray<int32>& Links=Data->Places[Place].Exhibits;
                GoArt(Links.IsEmpty()?0:Links[0]);
            },false,!Data->Art.IsEmpty()),146);
            if (Loc.bRoom && Data->Places.IsValidIndex(Loc.Parent))
            {
                Push(Foot,Button(TEXT("對照　")+Short(Data->Places[Loc.Parent].Name,10),
                    [this](){GoPlace(Data->Places[Place].Parent);}),246);
            }
            Foot->AddSlot().FillWidth(1).HAlign(HAlign_Right).VAlign(VAlign_Center)
                [Type(TEXT("原文採維基文庫程甲本"),13,Dust)];
            Col->AddSlot().AutoHeight()[Foot];
            return Col;
        }

        FNode ReadExhibit()
        {
            const FExhibit& Item=Data->Art[Exhibit];
            FColumn Col=SNew(SVerticalBox);
            Col->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(60)[Fit(Type(Item.Title,28,Ink,true))]];
            Para(Col,Item.Group+TEXT("　·　")+Item.Citation,15,Red);
            Divider(Col);
            FColumn Details=SNew(SVerticalBox);
            Part(Details,TEXT("實物"),Item.Feature);
            Part(Details,TEXT("園中"),Item.Recreation);
            Part(Details,TEXT("考證界線"),Item.Limits);
            for (const FSource& Source : Item.Sources)
            {
                const FString Label=ChapterLabel(Source.Chapter)+TEXT("　")+Short(InLine(Source.Anchor),31);
                Details->AddSlot().AutoHeight().Padding(0,0,12,7)
                    [SNew(SBox).HeightOverride(43)[Button(Label,[this,Source]()
                    {
                        GoBook(Source.Chapter,Source.At.Start,Source.At.End);
                    })]];
            }
            for (const int32 Id : Item.Places)
            {
                FRow Row=SNew(SHorizontalBox);
                Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Type(Data->Places[Id].Name,17,Ink)];
                Push(Row,Button(TEXT("此景對讀"),[this,Id](){GoPlace(Id);},true),134,41);
                Push(Row,Button(TEXT("輿圖定位"),[this,Id](){Exit(Id);}),134,41,0);
                Details->AddSlot().AutoHeight().Padding(4,6,12,4)[Row];
            }
            Para(Details,Item.URL,13,Dust);
            Col->AddSlot().FillHeight(1.f).Padding(0,0,0,12)[SNew(SScrollBox)+SScrollBox::Slot()[Details]];
            Divider(Col);
            FRow Buttons=SNew(SHorizontalBox);
            Push(Buttons,Button(TEXT("上一篇"),[this](){Turn(-1);},false,Exhibit>0),118);
            Push(Buttons,Button(TEXT("下一篇"),[this](){Turn(1);},false,Exhibit+1<Data->Art.Num()),118);
            Buttons->AddSlot().FillWidth(1).VAlign(VAlign_Center).HAlign(HAlign_Center)
                [Type(CopyStatus.IsEmpty()?TEXT("可離線閱讀，資料出處見各篇。"):CopyStatus,14,Dust)];
            Push(Buttons,Button(TEXT("複製來源網址"),[this]()
            {
                FPlatformApplicationMisc::ClipboardCopy(*Data->Art[Exhibit].URL);
                CopyStatus=TEXT("已複製來源網址");
                Draw();
            },true,!Item.URL.IsEmpty()),182,44,0);
            Col->AddSlot().AutoHeight()[Buttons];
            return Col;
        }

        void Query(const FString& Raw)
        {
            SearchTerm=Raw.TrimStartAndEnd();
            Data->LastSearch=SearchTerm;
            for (TArray<FResult>& V : Found) { V.Reset(); }
            Group=0;
            SearchPage=0;
            const FString Needle=Data->Fold(SearchTerm);
            bSearched=!Needle.IsEmpty();
            if (!bSearched) { return; }
            const int32 ChapterNumber=Needle.Len()<=3 && Needle.IsNumeric()?FCString::Atoi(*Needle):0;
            for (int32 I=0; I<Data->Volumes.Num(); ++I)
            {
                const FVolume& Book=Data->Volumes[I];
                if (ChapterNumber==I+1 || Data->Fold(Book.Title).Contains(Needle,ESearchCase::CaseSensitive) || Data->Fold(Book.Heading).Contains(Needle,ESearchCase::CaseSensitive))
                {
                    Found[0].Add(FResult{EKind::Novel,I,{0,0}});
                }
                int32 From=0;
                while (From<Book.Query.Len())
                {
                    const int32 Offset=Book.Query.Find(Needle,ESearchCase::CaseSensitive,ESearchDir::FromStart,From);
                    if (Offset==INDEX_NONE) { break; }
                    const int32 EndUnit=Next(Book.Body,Book.UnitAtFolded[Offset+Needle.Len()-1]);
                    Found[0].Add(FResult{EKind::Novel,I,{Book.UnitAtFolded[Offset],EndUnit}});
                    // Includes overlapping occurrences and advances past both
                    // halves of a supplementary character in one step.
                    From=Next(Book.Query,Offset);
                }
                if(!ChapterNumber && SearchTerm.Len()>1 && SearchTerm[0]<0x3000)
                {
                    for(int32 N=0;N<Book.Pairs.Num();++N)
                    {
                        const auto& P=Book.Pairs[N];
                        int32 Pos=0;
                        while(Pos<P.Translation.Len())
                        {
                            const int32 At=P.Translation.Find(SearchTerm,ESearchCase::IgnoreCase,ESearchDir::FromStart,Pos);
                            if(At<0)break;
                            Found[0].Add(FResult{EKind::Novel,I,P.Source,N,{At,At+SearchTerm.Len()}});
                            Pos=At+SearchTerm.Len();
                        }
                    }
                }
            }
            for (int32 I=0; I<Data->Places.Num(); ++I)
            {
                const FPlace& Loc=Data->Places[I];
                if (Loc.Query.Contains(Needle,ESearchCase::CaseSensitive))
                {
                    Found[1].Add(FResult{EKind::Place,I,{}});
                }
            }
            for (int32 I=0; I<Data->Notes.Num(); ++I)
            {
                if (Data->Notes[I].Query.Contains(Needle,ESearchCase::CaseSensitive))
                {
                    Found[2].Add(FResult{EKind::Note,I,{}});
                }
            }
            for (int32 I=0; I<Data->Art.Num(); ++I)
            {
                if (Data->Art[I].Query.Contains(Needle,ESearchCase::CaseSensitive))
                {
                    Found[3].Add(FResult{EKind::Art,I,{}});
                }
            }
            for (int32 I=0; I<4; ++I) { if (!Found[I].IsEmpty()) { Group=I; break; } }
        }

        void ShowSearch()
        {
            Mode=EMode::Search;
            if (!bSearched && !Data->LastSearch.IsEmpty()) { Query(Data->LastSearch); }
            Draw();
            if (Edit && FSlateApplication::IsInitialized())
            {
                FSlateApplication::Get().SetKeyboardFocus(Edit,EFocusCause::SetDirectly);
            }
        }

        void Choose(const FResult& Hit)
        {
            switch (Hit.Kind)
            {
                case EKind::Novel:
                    if(Hit.Pair==INDEX_NONE)GoBook(Hit.Index,Hit.At.Start,Hit.At.End);
                    else
                    {
                        if(Data->ReadingMode==0)Data->ReadingMode=2;
                        GoBook(Hit.Index,Hit.At.Start,Hit.At.End);
                        FindPair=Hit.Pair;FindText=Hit.Words;
                        for(int32 N=0;N<ParallelRows.Num();++N)
                        {
                            const auto& R=ParallelRows[N];
                            if(R.Pair==Hit.Pair && R.Words.Start<=FindText.Start && R.Words.End>FindText.Start)
                            {CurrentPage=N/RowsPerPage;break;}
                        }
                        Draw();
                    }
                    break;
                case EKind::Note: GoPlace(Data->Notes[Hit.Index].Site,Hit.Index); break;
                case EKind::Place: GoPlace(Hit.Index); break;
                case EKind::Art: GoArt(Hit.Index); break;
            }
        }

        FNode SearchOptions()
        {
            FColumn Left=SNew(SVerticalBox);
            Left->AddSlot().AutoHeight().Padding(0,2,0,14)[Type(TEXT("查找線索"),24,Ink,true)];
            Divider(Left);
            const TCHAR* Sections[]={TEXT("回目與正文"),TEXT("地點與房間"),TEXT("場景與題詠"),TEXT("建築與器用")};
            for (int32 I=0; I<4; ++I)
            {
                Left->AddSlot().AutoHeight().Padding(0,0,0,9)[SNew(SBox).HeightOverride(55)
                    [Button(FString::Printf(TEXT("%s　·　%d"),Sections[I],Found[I].Num()),
                        [this,I](){Group=I; SearchPage=0; Draw();},I==Group,true,16)]];
            }
            Left->AddSlot().AutoHeight().Padding(0,14,0,4)[Type(TEXT("讀法"),19,Red,true)];
            Para(Left,TEXT("輸入數字可找回目。全文逐次列出命中位置，異體與部分繁簡字通查，顯示保留底本文字。"),15,Dust);
            Para(Left,TEXT("點選一筆即可翻到原段或相應房間。回到檢索可續看結果。"),15,Dust);
            return Left;
        }

        FNode Results()
        {
            FColumn Main=SNew(SVerticalBox);
            FRow Form=SNew(SHorizontalBox);
            Form->AddSlot().FillWidth(1).Padding(0,0,12,0)
            [
                SNew(SBox).HeightOverride(52)
                [
                    SAssignNew(Edit,SEditableTextBox)
                    .Font(FRubyTypography::Text(18))
                    .HintText(FText::FromString(RubyLex::Text(TEXT("輸入回次、地名、器物或原文"))))
                    .Text(FText::FromString(SearchTerm))
                    .ClearKeyboardFocusOnCommit(true)
                    .OnTextCommitted_Lambda([this](const FText& Value,ETextCommit::Type Reason)
                    {
                        if (Reason==ETextCommit::OnEnter) { Query(Value.ToString()); Draw(); }
                    })
                ]
            ];
            Push(Form,Button(TEXT("檢索"),[this](){if (Edit) { Query(Edit->GetText().ToString()); Draw(); }},true),116,52,7);
            Push(Form,Button(TEXT("清空"),[this](){Query(FString()); ShowSearch();}),100,52,0);
            Main->AddSlot().AutoHeight().Padding(0,0,0,12)[Form];
            Divider(Main);
            const TArray<FResult>& Hits=Found[Group];
            if (!bSearched)
            {
                Para(Main,TEXT("可以從這些字詞開始"),19,Ink);
                const TCHAR* Examples[]={TEXT("瀟湘館"),TEXT("𤫫瓟斚"),TEXT("金陵十二釵"),TEXT("四十回"),TEXT("孔雀金線"),TEXT("櫳翠庵耳房")};
                for (const TCHAR* Sample : Examples)
                {
                    const FString Term=RubyLex::Text(Sample);
                    Main->AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(SBox).HeightOverride(49)
                        [Button(Term,[this,Term](){ Query(Term); Draw(); })]];
                }
            }
            else if (Hits.IsEmpty())
            {
                Para(Main,TEXT("此類沒有符合的條目。可切換左側分類，或縮短搜尋詞。"),18,Dust);
            }
            const int32 First=SearchPage*PageLength;
            for (int32 I=First; I<FMath::Min(First+PageLength,Hits.Num()); ++I)
            {
                const FResult Hit=Hits[I];
                FString A,B;
                if (Hit.Kind==EKind::Novel)
                {
                    const FVolume& Book=Data->Volumes[Hit.Index];
                    A=Hit.At.End>Hit.At.Start ? ChapterLabel(Hit.Index) : TEXT("回目　")+ChapterLabel(Hit.Index);
                    const int32 Prefix=Advance(Book.Body,Hit.At.Start,-12);
                    B=Hit.At.End>Hit.At.Start ? InLine(Book.Body.Mid(Prefix,Advance(Book.Body,Hit.At.End,24)-Prefix)) : Book.Title;
                    if(Book.Pairs.IsValidIndex(Hit.Pair))
                    {
                        A+=TEXT(" · EN");
                        const int32 Start=FMath::Max(0,Hit.Words.Start-24);
                        B=Book.Pairs[Hit.Pair].Translation.Mid(Start,Hit.Words.End-Start+55);
                    }
                }
                else if (Hit.Kind==EKind::Place)
                {
                    const FPlace& Loc=Data->Places[Hit.Index];
                    A=Loc.Name;
                    B=Loc.Subtitle+TEXT("　")+Loc.Items;
                }
                else if (Hit.Kind==EKind::Note)
                {
                    const FNote& N=Data->Notes[Hit.Index];
                    A=ChapterLabel(N.Chapter)+TEXT("　")+N.Name;
                    B=N.Type+TEXT("　")+N.Detail+TEXT("　")+N.Props;
                }
                else
                {
                    A=Data->Art[Hit.Index].Title;
                    B=Data->Art[Hit.Index].Group+TEXT("　")+Data->Art[Hit.Index].Feature;
                }
                FColumn Pair=SNew(SVerticalBox);
                Pair->AddSlot().AutoHeight().Padding(9,0,0,2)[Fit(Type(Short(A,39),16,Ink))];
                Pair->AddSlot().AutoHeight().Padding(9,0,0,0)[Fit(Type(Short(B,46),14,Dust))];
                Main->AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(SBox).HeightOverride(68)
                    [Click(Pair,[this,Hit](){Choose(Hit);},Quiet)]];
            }
            Main->AddSlot().FillHeight(1)[SNew(SSpacer)];
            if (!Hits.IsEmpty()) { Main->AddSlot().AutoHeight()[Pager(SearchPage,Hits.Num(),true)]; }
            return Main;
        }


        FNode AboutMenu()
        {
            FColumn Left=SNew(SVerticalBox);
            Left->AddSlot().AutoHeight().Padding(0,1,0,14)[Type(TEXT("原書與園景"),23,Ink,true)];
            Divider(Left);
            Para(Left,(RubyLex::English()?FString::Printf(TEXT("Chengjia · %d chapters\nScenes and verse · %d\nLandmarks · %d\nInteriors · %d\nStudies · %d"),
                Data->Volumes.Num(),Data->Notes.Num(),Data->SiteCount,Data->Places.Num()-Data->SiteCount,Data->Art.Num()):FString::Printf(TEXT("程甲本　%d 回\n場景及題詠　%d 筆\n地標　%d 處\n室內　%d 筆\n考據　%d 篇"),
                Data->Volumes.Num(),Data->Notes.Num(),Data->SiteCount,Data->Places.Num()-Data->SiteCount,Data->Art.Num())),17,Ink);
            Part(Left,TEXT("操作"),TEXT("左右鍵或翻頁鍵換頁。\nF 開啟檢索。\nEsc 返回。"));
            Left->AddSlot().FillHeight(1)[SNew(SSpacer)];
            Left->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(48)
                [Button(TEXT("續讀　")+ChapterLabel(Volume),[this](){GoBook(Volume);},true)]];
            return Left;
        }

        FNode AboutText()
        {
            FColumn Col=SNew(SVerticalBox);
            Col->AddSlot().AutoHeight().Padding(0,0,0,15)[Type(TEXT("凡例"),29,Ink,true)];
            Divider(Col);
            Part(Col,TEXT("程甲本"),TEXT("正文取自維基文庫《紅樓夢》（程甲本），保留所收錄的回目、標點與字形。頁碼依畫面字級重排，與影印本頁碼不同。全文頁以左右鍵、滾輪或下方按鈕翻頁，同一次遊戲記住各回讀到的位置。"));
            Part(Col,TEXT("場景與書證"),TEXT("索引把原段與遊戲空間相連。明示指地名在選文中出現，推定依上下文定位。詩詞與題聯所繫地點亦可出自推定。原文器物索引與室內現有的模型分欄顯示，兩者不能互相代替。"));
            Part(Col,TEXT("同宅與時序"),TEXT("同宅選段可幫助理解所在院落，未必發生在目前房間。人物先後遷居，同一房間會合陳不同回次的器物。遊戲中的動線與部分尺寸經過調整。"));
            Part(Col,TEXT("器用與字體"),TEXT("建築與器用依所列館藏或研究資料參照形制。書法題字用 MasaFont 毛筆字型，正文用霞鶩文楷，缺字依序參照所附字型及生僻字庫。詳見隨附授權。"));
            Para(Col,TEXT("正文來源　維基文庫《紅樓夢》（程甲本）"),14,Dust);
            Col->AddSlot().AutoHeight().Padding(0,5,0,5)
                [SNew(SBox).HeightOverride(46)[Button(TEXT("複製本回來源網址"),[this]()
                {
                    FPlatformApplicationMisc::ClipboardCopy(*Data->Volumes[Volume].URL);
                    CopyStatus=TEXT("已複製本回來源網址");
                    Draw();
                },true,!Data->Volumes[Volume].URL.IsEmpty())]];
            Para(Col,CopyStatus,14,Dust);
            return SNew(SScrollBox)+SScrollBox::Slot()[Col];
        }

        void Draw()
        {
            Edit.Reset();
            FColumn Outer=SNew(SVerticalBox);
            Outer->AddSlot().AutoHeight()[Top()];
            FRow Spread=SNew(SHorizontalBox);
            FNode Menu=Mode==EMode::Search ? SearchOptions() : Mode==EMode::About ? AboutMenu() : Catalogue();
            FNode Page=Mode==EMode::Novel ? ReadVolume() : Mode==EMode::Place ? ReadLocation() :
                Mode==EMode::Art ? ReadExhibit() : Mode==EMode::Search ? Results() : AboutText();
            Spread->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(379.f)[PaintBox(Ivory,Menu,FMargin(21,22))]];
            Spread->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(2.f)[PaintBox(Faint,SNew(SSpacer))]];
            Spread->AddSlot().FillWidth(1)[PaintBox(Paper,Page,FMargin(32,22,32,22))];
            Outer->AddSlot().FillHeight(1.f)[Spread];
            Canvas->SetContent(Outer);
            CopyStatus.Reset();
            if (FSlateApplication::IsInitialized() && Data->Widget.IsValid())
            {
                FSlateApplication::Get().SetKeyboardFocus(SharedThis(this),EFocusCause::SetDirectly);
            }
        }
    };
}

FString FRubyReader::EnglishPassage(int32 Index) const
{
    if(!State || !State->Notes.IsValidIndex(Index))return FString();
    const auto& N=State->Notes[Index];
    const auto& Book=State->Volumes[N.Chapter];
    FString Out;
    for(const auto& P:Book.Pairs)
    {
        if(P.Source.End<=N.At.Start)continue;
        if(P.Source.Start>=N.At.End)break;
        if(!Out.IsEmpty())Out+=TEXT(" ");
        Out+=P.Translation;
    }
    return Out;
}

bool FRubyReader::FindText(const FString& Term,int32 Occurrence)
{
    const auto Panel=State?State->Widget.Pin():nullptr;
    return Panel && Panel->Lookup(Term,Occurrence);
}

FRubyReader::FRubyReader()=default;
FRubyReader::~FRubyReader()
{
    Shutdown();
}

bool FRubyReader::Initialize(const FString& ContentPath, const FString& FontPath)
{
    if (!FRubyTypography::Initialize(FontPath)) { return false; }
    if (State && State->DataDirectory==ContentPath) { return true; }
    TSharedPtr<FRubyReaderState> Loaded=MakeShared<FRubyReaderState>();
    if (!Loaded->Load(ContentPath))
    {
        UE_LOG(LogTemp,Error,TEXT("Honglou: unable to verify the annotated edition at %s"),*ContentPath);
        return false;
    }
    Shutdown();
    State=MoveTemp(Loaded);
    State->SetBook=[this](int32 Which){if(SwitchBook)SwitchBook(Which);};
    State->Dismiss=[this](int32 Location)
    {
        TFunction<void(int32)> Destination=OnLocationSelected;
        Close();
        if (Location>=0 && Destination) { Destination(Location); }
    };
    return true;
}

void FRubyReader::Open(int32 Chapter, int32 RoomIndex, int32 SiteIndex,int32 Offset,int32 Units)
{
    if (!State || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) { return; }
    TSharedPtr<RubyBook::SRubyFolio> Panel=State->Widget.Pin();
    if (!Panel.IsValid())
    {
        Panel=SNew(RubyBook::SRubyFolio).Library(State);
        State->Widget=Panel;
        State->Viewport=GEngine->GameViewport;
        GEngine->GameViewport->AddViewportWidgetContent(Panel.ToSharedRef(),20000);
    }
    State->ReadingMode=BookMode?FMath::Clamp(BookMode(),0,2):0;
    Panel->Begin(Chapter,RoomIndex,SiteIndex,Offset,Units);
    FSlateApplication::Get().SetKeyboardFocus(Panel,EFocusCause::SetDirectly);
}

bool FRubyReader::IsOpen() const
{
    return State.IsValid() && State->Widget.IsValid();
}

bool FRubyReader::HandleKey(const FKey& Key)
{
    const TSharedPtr<RubyBook::SRubyFolio> Panel=State ? State->Widget.Pin() : nullptr;
    return Panel.IsValid() && Panel->Press(Key);
}

void FRubyReader::Close()
{
    if (!State) { return; }
    const TSharedPtr<RubyBook::SRubyFolio> Panel=State->Widget.Pin();
    State->Widget.Reset();
    if (!Panel) { return; }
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

void FRubyReader::Shutdown()
{
    if (!State) { return; }
    State->Dismiss=nullptr;
    const TSharedPtr<RubyBook::SRubyFolio> Panel=State->Widget.Pin();
    State->Widget.Reset();
    if (UGameViewportClient* Viewport=State->Viewport.Get())
    {
        if (Panel && FSlateApplication::IsInitialized()) { Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef()); }
    }
    State.Reset();
}
