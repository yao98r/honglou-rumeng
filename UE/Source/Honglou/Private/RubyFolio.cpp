#include "RubyFolio.h"
#include "RubyWeatherText.h"
#include "RubyLanguage.h"
#include "RubyTale.h"

#include "RubyCabinet.h"
#include "RubyTypography.h"
#include "RubyGlyphRun.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtrTemplates.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SLeafWidget.h"

#include <algorithm>
#include <cmath>

namespace RubyMenu
{
    using EPage=FRubyFolio::EPage;
    using EAction=FRubyFolio::EAction;
    using JObject=TSharedPtr<FJsonObject>;
    using JArray=TArray<TSharedPtr<FJsonValue>>;

    static const JArray& Items(const JObject& Obj,const TCHAR* Field)
    {
        static const JArray Empty;
        const JArray* Out=nullptr;
        return (Obj && Obj->TryGetArrayField(Field,Out) && Out) ? *Out : Empty;
    }
    static FString FieldText(const JObject& Obj,const TCHAR* Field)
    {
        FString Value;
        if (Obj) { Obj->TryGetStringField(Field,Value); }
        return Value;
    }

    struct FTrip
    {
        FString Title,Description;
        TArray<FString> Names;
        TArray<int32> Stops;
    };

    enum class EArt : int32 { Title,Seal,Silk,Jade,Wash,Sprig,Count };
    struct FPicture
    {
        TStrongObjectPtr<UTexture2D> Asset;
        FSlateBrush Brush;
        void Load(const FString& Name)
        {
            const FString Path=TEXT("/Game/Honglou/Textures/")+Name;
            if (FPackageName::DoesPackageExist(Path))
            {
                const FString Ref=Path+TEXT(".")+Name;
                if (UTexture2D* Image=LoadObject<UTexture2D>(nullptr,*Ref))
                {
                    Asset.Reset(Image);
                    Brush.SetResourceObject(Image);
                    Brush.DrawAs=ESlateBrushDrawType::Image;
                    Brush.Tiling=ESlateBrushTileType::NoTile;
                }
            }
        }
    };

    enum class EOp : int32
    {
        None,Back,Open,Begin,Continue,Resume,Quit,Front,Atlas,Reader,Photo,
        Scene,Slot,TourIndex,TourStart,Option,Slider,Reset,Confirm,Cancel,Drama,Language
    };
    enum class EPrompt : int32 { None,Quit,Front,Begin,Overwrite,Load,Reset };
    enum class ESetting : int32
    {
        Hour,Climate,Clock,SkyMode,Quality,Cap,Fov,Sensitivity,Sway,Master,Music,Ambient,FX,Narration,Dialogue,
        Interface,Caption,VolumeLanguage,Fullscreen,Reverse,Minimap,Guide,Hud,Subtitles,AutoCamera,FirstPerson
    };
    struct FCommand
    {
        EOp Op=EOp::None;
        int32 Arg=INDEX_NONE;
        int32 Choice=0;
        bool operator==(const FCommand&) const=default;
        static FCommand Open(EPage Page) { return {EOp::Open,static_cast<int32>(Page)}; }
        static FCommand Slider(ESetting Key) { return {EOp::Slider,static_cast<int32>(Key)}; }
        static FCommand Set(ESetting Key,int32 Value) { return {EOp::Option,static_cast<int32>(Key),Value}; }
    };

    struct FBoxArea
    {
        double X=0.,Y=0.,W=0.,H=0.;
        double Right() const { return X+W; }
        double Base() const { return Y+H; }
        double CX() const { return X+W*.5; }
        double CY() const { return Y+H*.5; }
        FBoxArea Inset(double DX,double DY) const { return {X+DX,Y+DY,W-2.*DX,H-2.*DY}; }
        FBoxArea Down(double Delta) const { return {X,Y+Delta,W,H}; }
        bool Contains(double A,double B) const { return A>=X && B>=Y && A<=Right() && B<=Base(); }
    };
    struct FLink { FBoxArea Bounds; FCommand Command; };
    struct FScale
    {
        double Lo,Hi,Step,Tick;
        double ToUnits(double Fraction) const
        {
            return std::clamp(std::round((Lo+(Hi-Lo)*Fraction)/Step)*Step,Lo,Hi);
        }
        double Fraction(double Value) const { return std::clamp((Value-Lo)/(Hi-Lo),0.,1.); }
        static FScale For(ESetting Key)
        {
            if (Key==ESetting::Fov) { return {48.,90.,1.,2.}; }
            if (Key==ESetting::Sensitivity) { return {.08,1.,.01,.05}; }
            return {0.,1.,.01,.05};
        }
    };

    static double& Dial(FRubyPreferences& P,ESetting Key)
    {
        switch (Key)
        {
            case ESetting::Fov:return P.Fov;
            case ESetting::Sensitivity:return P.Sensitivity;
            case ESetting::Sway:return P.Sway;
            case ESetting::Master:return P.Master;
            case ESetting::Music:return P.Music;
            case ESetting::Ambient:return P.Ambient;
            case ESetting::FX:return P.FX;
            case ESetting::Narration:return P.Narration;
            case ESetting::Dialogue:return P.Dialogue;
            default:checkNoEntry();return P.Master;
        }
    }
    static void SetOption(FRubyPreferences& P,ESetting Key,int32 Value)
    {
        switch (Key)
        {
            case ESetting::Hour:P.Hour=Value;break;
            case ESetting::Climate:P.Climate=Value;break;
            case ESetting::SkyMode:
                P.WeatherMode=Value;
                break;
            case ESetting::Clock:P.bAmbientClock=Value!=0;break;
            case ESetting::Quality:P.Quality=Value;break;
            case ESetting::Cap:P.Cap=Value;break;
            case ESetting::Interface:P.bEnglish=P.bEnglishSubs=Value!=0;break;
            case ESetting::Caption:P.bEnglishSubs=Value!=0;break;
            case ESetting::VolumeLanguage:P.BookLanguage=FMath::Clamp(Value,0,2);break;
            case ESetting::Fullscreen:P.bFullscreen=Value!=0;break;
            case ESetting::Reverse:P.bReverse=Value!=0;break;
            case ESetting::AutoCamera:P.bAssistCamera=Value!=0;break;
            case ESetting::FirstPerson:P.bFirstPerson=Value!=0;break;
            case ESetting::Minimap:P.bMinimap=Value!=0;break;
            case ESetting::Guide:P.bGuide=Value!=0;break;
            case ESetting::Hud:P.bHud=Value!=0;break;
            case ESetting::Subtitles:P.bSubtitles=Value!=0;break;
            default:checkNoEntry();break;
        }
    }
    static const TCHAR* const HourNames[]={TEXT("清晨"),TEXT("白晝"),TEXT("斜陽"),TEXT("月夜")};
    static const TCHAR* const EnHours[]={TEXT("Dawn"),TEXT("Day"),TEXT("Dusk"),TEXT("Night")};
    static const TCHAR* const Climates[]={TEXT("春和"),TEXT("荷夏"),TEXT("秋色"),TEXT("冬日")};
    static const TCHAR* const EnSeasons[]={TEXT("Spring"),TEXT("Summer"),TEXT("Autumn"),TEXT("Winter")};
    static const TCHAR* const SlotNames[]={TEXT("自動記錄"),TEXT("第一卷"),TEXT("第二卷"),TEXT("第三卷")};
    static const TCHAR* const Seasons[]={TEXT("停留此時"),TEXT("隨時間流轉")};
    static const TCHAR* const Qualities[]={TEXT("輕量"),TEXT("均衡"),TEXT("精緻"),TEXT("極景")};
    static const TCHAR* const Limits[]={TEXT("不限"),TEXT("60"),TEXT("90"),TEXT("120")};
    class SMenu;
}

struct FRubyFolioState
{
    FRubyFolio* Host=nullptr;
    FRubyCabinet* Cabinet=nullptr;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakPtr<RubyMenu::SMenu> Widget;
    TArray<RubyMenu::FTrip> Trips;
    TArray<int32> Fast;
    RubyMenu::FPicture Art[static_cast<int32>(RubyMenu::EArt::Count)];
    FRubyFolio::FContext Snapshot;
    TArray<FRubyFolio::EPage> History;
    FRubyFolio::EPage Page=FRubyFolio::EPage::Front;
    RubyMenu::EPrompt Prompt=RubyMenu::EPrompt::None;
    int32 Remembered=INDEX_NONE, Tour=0, Known=0;
    FString Status;
    bool bDirty=false, bCancelToHost=false;

    bool Load(const TSharedPtr<FJsonObject>& Garden)
    {
        using namespace RubyMenu;
        const JArray& Sites=Items(Garden,TEXT("places"));
        const JArray& Rooms=Items(Garden,TEXT("rooms"));
        const FString Path=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Honglou/Data/tours.json"));
        FString Raw;
        if (!FFileHelper::LoadFileToString(Raw,*Path)) { return false; }
        const TSharedRef<TJsonReader<>> Reader=TJsonReaderFactory<>::Create(Raw);
        JObject Book;
        if (!FJsonSerializer::Deserialize(Reader,Book) || !Book) { return false; }
        int32 Version=0,Count=0,RoomCount=0;
        if (!Book->TryGetNumberField(TEXT("format"),Version) || Version!=1 ||
            !Book->TryGetNumberField(TEXT("places"),Count) || Sites.Num()!=Count ||
            !Book->TryGetNumberField(TEXT("rooms"),RoomCount) || Rooms.Num()!=RoomCount) { return false; }
        for (int32 I=0; I<Count; ++I)
        {
            bool bFast=false;
            const JObject Place=Sites[I]->AsObject();
            if (Place && Place->TryGetBoolField(TEXT("fast"),bFast) && bFast) { Fast.Add(I); }
        }
        for (const auto& Value : Items(Book,TEXT("routes")))
        {
            const JObject Obj=Value->AsObject();
            FTrip& T=Trips.AddDefaulted_GetRef();
            T.Title=FieldText(Obj,TEXT("name"));
            T.Description=FieldText(Obj,TEXT("description"));
            const JArray& IDs=Items(Obj,TEXT("indices"));
            const JArray& Names=Items(Obj,TEXT("stops"));
            if (T.Title.IsEmpty() || T.Description.IsEmpty() || IDs.Num()!=Names.Num() ||
                IDs.Num()<2 || IDs.Num()>10) { return false; }
            for (int32 I=0; I<IDs.Num(); ++I)
            {
                int32 Id=INDEX_NONE;
                if (!IDs[I]->TryGetNumber(Id) || Id<0 || Id>=Count+RoomCount) { return false; }
                const JObject Place=Id<Count ? Sites[Id]->AsObject() : Rooms[Id-Count]->AsObject();
                const FString Name=FieldText(Place,TEXT("name"));
                if (Name.IsEmpty() || Name!=Names[I]->AsString()) { return false; }
                T.Names.Add(Name); T.Stops.Add(Id);
            }
        }
        const TCHAR* const Names[]={TEXT("T_UI_Title"),TEXT("T_UI_Seal"),TEXT("T_UI_Silk"),
                                   TEXT("T_UI_Jade"),TEXT("T_UI_Wash"),TEXT("T_UI_Sprig")};
        static_assert(UE_ARRAY_COUNT(Names)==static_cast<int32>(EArt::Count));
        for (int32 I=0; I<static_cast<int32>(EArt::Count); ++I) { Art[I].Load(Names[I]); }
        return Trips.Num()==9;
    }

    void Refresh()
    {
        if (!Host || !Cabinet) { return; }
        Snapshot=Host->GetContext ? Host->GetContext() : FRubyFolio::FContext{};
        if (Snapshot.Hour<0) { Snapshot.Hour=Cabinet->Settings.Hour; }
        if (Snapshot.Climate<0) { Snapshot.Climate=Cabinet->Settings.Climate; }
        if (Page==FRubyFolio::EPage::Pause)
        {
            Known=0;
            for (const int32 Id : Fast) { if (Host->Visited && Host->Visited(Id)) { ++Known; } }
        }
        if (Page==FRubyFolio::EPage::Save || Page==FRubyFolio::EPage::Load || Page==FRubyFolio::EPage::Front)
        {
            Cabinet->Refresh();
        }
    }

    void Persist()
    {
        if (!bDirty || !Cabinet) { return; }
        bDirty=false;
        if (!Cabinet->SaveSettings()) { Status=Cabinet->Issue; }
    }

    void Apply(bool bCommit)
    {
        bDirty=true;
        Status.Reset();
        if (Host && Host->OnSettings) { Host->OnSettings(); }
        if (bCommit) { Persist(); }
    }

    void Sound(const TCHAR* Key)
    {
        if (Host && Host->OnSound) { Host->OnSound(FString(Key)); }
    }

    void Finish(FRubyFolio::EAction Action,int32 Id=INDEX_NONE,bool bAuto=false)
    {
        if (!Host) { return; }
        TFunction<void(FRubyFolio::EAction,int32,bool)> Notify=Host->OnAction;
        Host->Close();
        if (Notify) { Notify(Action,Id,bAuto); }
    }
};


namespace RubyMenu
{
    // Pointer and keyboard activation use this same command path. No action
    // behind a confirmation dialog is dispatchable while it is displayed.
    struct FDispatch
    {
        FRubyFolioState& S;

        void Push(EPage Next)
        {
            if (Next==S.Page) { return; }
            S.Persist();
            S.History.Add(S.Page);
            S.Page=Next;
            S.Status.Reset();
            S.Prompt=EPrompt::None;
            if (Next==EPage::Tours) { S.Tour=0; }
            S.Refresh();
        }

        void Back()
        {
            if (S.Prompt!=EPrompt::None)
            {
                S.Prompt=EPrompt::None;
                if (S.bCancelToHost) { S.bCancelToHost=false; S.Finish(EAction::Back); }
                return;
            }
            if (!S.History.IsEmpty())
            {
                S.Persist();
                S.Page=S.History.Pop();
                S.Status.Reset();
                S.Refresh();
            }
            else if (S.Page==EPage::Drama && S.Host->OnDrama)
            { S.Host->OnDrama(int32(FRubyTale::ECmd::Back),0); }
            else if (S.Page==EPage::Front) { S.Prompt=EPrompt::Quit; }
            else { S.Finish(S.Page==EPage::Pause ? EAction::Resume : EAction::Back); }
        }

        void Save(int32 Id)
        {
            if (Id<1 || Id>3 || !S.Host || !S.Cabinet || S.Cabinet->bReadOnly) { return; }
            if (S.Host->OnSave && S.Host->OnSave(Id))
            {
                S.Cabinet->Refresh();
                S.Sound(TEXT("save"));
                S.Status=FString(TEXT("已寫入"))+SlotNames[Id];
            }
            else
            {
                S.Status=S.Cabinet->Issue.IsEmpty() ? FString(TEXT("未能寫入，請檢查本機存檔資料夾。")) : S.Cabinet->Issue;
            }
        }

        void Slot(int32 Id)
        {
            if (Id<0 || Id>3 || !S.Cabinet) { return; }
            S.Remembered=Id;
            const bool bPresent=S.Cabinet->Present(Id);
            if (S.Page==EPage::Save && Id>0 && !S.Cabinet->bReadOnly)
            {
                if (bPresent || S.Cabinet->Heading[Id].bDamaged) { S.Prompt=EPrompt::Overwrite; }
                else { Save(Id); }
            }
            else if (S.Page==EPage::Load && bPresent)
            {
                if (S.Snapshot.bStarted) { S.Prompt=EPrompt::Load; }
                else { S.Finish(EAction::Load,Id); }
            }
        }

        void Confirm()
        {
            const EPrompt Previous=S.Prompt;
            S.Prompt=EPrompt::None;
            S.bCancelToHost=false;
            switch (Previous)
            {
                case EPrompt::Quit:S.Finish(EAction::Quit);break;
                case EPrompt::Front:S.Finish(EAction::Front);break;
                case EPrompt::Begin:S.Finish(EAction::Begin);break;
                case EPrompt::Load:S.Finish(EAction::Load,S.Remembered);break;
                case EPrompt::Overwrite:Save(S.Remembered);break;
                case EPrompt::Reset:
                    S.Cabinet->Settings=FRubyPreferences{};
                    S.Apply(true);
                    if (S.Status.IsEmpty()) { S.Status=TEXT("已還原預設。"); }
                    break;
                default:break;
            }
        }

        void Run(FCommand C)
        {
            if (!S.Host || !S.Cabinet) { return; }
            if (C.Op==EOp::Back || C.Op==EOp::Cancel) { Back(); return; }
            if (S.Prompt!=EPrompt::None)
            {
                if (C.Op==EOp::Confirm) { Confirm(); }
                return;
            }
            if (C.Op==EOp::None || C.Op==EOp::Confirm || C.Op==EOp::Slider) { return; }
            if (C.Op!=EOp::Scene && C.Op!=EOp::Quit) { S.Sound(C.Op==EOp::Open ? TEXT("page") : TEXT("mark")); }
            switch (C.Op)
            {
                case EOp::Language:{
                    auto& V=S.Cabinet->Settings;
                    V.bEnglish=!V.bEnglish;
                    V.bEnglishSubs=V.bEnglish;
                    if(V.BookLanguage!=2)V.BookLanguage=V.bEnglish?1:0;
                    S.Apply(true);
                    S.Refresh();
                    break;
                }
                case EOp::Drama:if(S.Host->OnDrama)S.Host->OnDrama(C.Arg,C.Choice);break;
                case EOp::Open:Push(static_cast<EPage>(C.Arg));break;
                case EOp::Begin:
                    if (S.Cabinet->Present(0) || S.Cabinet->Heading[0].bDamaged) { S.Prompt=EPrompt::Begin; }
                    else { S.Finish(EAction::Begin); }
                    break;
                case EOp::Continue:
                    {
                        const int32 Newest=S.Cabinet->Newest();
                        if (Newest>=0) { S.Finish(EAction::Load,Newest); }
                        else { Run({EOp::Begin}); }
                    }
                    break;
                case EOp::Resume:S.Finish(EAction::Resume);break;
                case EOp::Quit:S.Prompt=EPrompt::Quit;break;
                case EOp::Front:S.Prompt=EPrompt::Front;break;
                case EOp::Reset:S.Prompt=EPrompt::Reset;break;
                case EOp::Atlas:S.Finish(EAction::Atlas,C.Arg);break;
                case EOp::Reader:S.Finish(EAction::Reader);break;
                case EOp::Photo:S.Finish(EAction::Photo);break;
                case EOp::Scene:
                    if (S.Host->OnScene) { S.Host->OnScene(C.Arg); S.Refresh(); }
                    break;
                case EOp::Slot:Slot(C.Arg);break;
                case EOp::TourIndex:
                    if (S.Trips.IsValidIndex(C.Arg)) { S.Tour=C.Arg; }
                    break;
                case EOp::TourStart:
                    if (S.Trips.IsValidIndex(S.Tour)) { S.Finish(EAction::Tour,S.Tour,C.Choice!=0); }
                    break;
                case EOp::Option:
                    SetOption(S.Cabinet->Settings,static_cast<ESetting>(C.Arg),C.Choice);
                    S.Apply(true);
                    if (S.Page==EPage::Pause && C.Arg==static_cast<int32>(ESetting::FirstPerson))
                        S.Finish(EAction::Resume);
                    break;
                default:break;
            }
        }
    };

    static FLinearColor Colour(uint32 Code,float A=1.f)
    {
        FLinearColor Out=FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Code>>16),
            static_cast<uint8>(Code>>8),static_cast<uint8>(Code)));
        Out.A=A;return Out;
    }
    static const FLinearColor Ink=Colour(0x1d3832),Pine=Colour(0x143e37),Sea=Colour(0x28655b),
        Red=Colour(0xa53e2d),Gold=Colour(0xc29e5c),Brass=Colour(0xb89e66),Muted=Colour(0x695e48),
        Paper=Colour(0xf4e8cc),Light=Colour(0xfff2d6),Honey=Colour(0xffdb94),Leaf=Colour(0xc8e1cf);

    enum class EJustify { Center,Left,Right };
    struct FPainter
    {
        const FGeometry& Geometry;
        FSlateWindowElementList& Elements;
        int32 Layer;
        FRubyFolioState& State;
        double Scale=1.,W=0.,H=0.;
        const FSlateBrush* White=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
        TSharedRef<FSlateFontMeasure> FontMeasure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

        FPainter(const FGeometry& In,FSlateWindowElementList& Out,int32 Initial,FRubyFolioState& Data)
            :Geometry(In),Elements(Out),Layer(Initial),State(Data)
        {
            const auto Size=Geometry.GetLocalSize();
            const double DX=static_cast<double>(Size.X),DY=static_cast<double>(Size.Y);
            Scale=std::max(.001,std::min(DX/1480.,DY/920.));
            W=DX/Scale; H=DY/Scale;
        }
        FPaintGeometry At(FBoxArea Box,double Ratio=1.) const
        {
            return Geometry.ToPaintGeometry(FVector2f(static_cast<float>(Box.W),static_cast<float>(Box.H)),
                FSlateLayoutTransform(static_cast<float>(Scale*Ratio),FVector2f(static_cast<float>(Box.X*Scale),
                    static_cast<float>(Box.Y*Scale))));
        }
        void Fill(FBoxArea Box,FLinearColor Tint,const FSlateBrush* Brush=nullptr)
        {
            if (Box.W<=0. || Box.H<=0.) { return; }
            FSlateDrawElement::MakeBox(Elements,Layer,At(Box),Brush ? Brush : White,ESlateDrawEffect::None,Tint);
        }
        bool Image(EArt Id,FBoxArea Box,float Opacity=1.f)
        {
            const FPicture& Picture=State.Art[static_cast<int32>(Id)];
            if (!Picture.Asset.IsValid()) { return false; }
            Fill(Box,FLinearColor(1,1,1,Opacity),&Picture.Brush);
            return true;
        }
        void Rule(double X,double Y,double Width,FLinearColor C=Brass,double Height=1.)
        {
            Fill({X,Y,Width,Height},C);
        }
        void Edge(FBoxArea R,FLinearColor C,double Width=1.)
        {
            Rule(R.X,R.Y,R.W,C,Width); Rule(R.X,R.Base()-Width,R.W,C,Width);
            Fill({R.X,R.Y,Width,R.H},C); Fill({R.Right()-Width,R.Y,Width,R.H},C);
        }
        void Corner(FBoxArea R,FLinearColor C,double Length=14.)
        {
            for (double X : {R.X,R.Right()-Length})
            {
                Rule(X,R.Y,Length,C,2.); Rule(X,R.Base()-2.,Length,C,2.);
            }
            for (double Y : {R.Y,R.Base()-Length})
            {
                Fill({R.X,Y,2.,Length},C); Fill({R.Right()-2.,Y,2.,Length},C);
            }
        }
        void Jewel(double X,double Y,double Radius,FLinearColor C)
        {
            const double D=Radius*.70710678;
            FSlateDrawElement::MakeRotatedBox(Elements,Layer,At({X-D,Y-D,D*2.,D*2.}),White,ESlateDrawEffect::None,
                .78539816f,TOptional<FVector2f>(),FSlateDrawElement::ERotationSpace::RelativeToElement,C);
        }
        void Text(FBoxArea R,const FString& SourceValue,int32 Points,FLinearColor C,bool bBrush=false,
                  EJustify Justify=EJustify::Center)
        {
            const FString Value=RubyLex::Text(SourceValue);
            if (Value.IsEmpty() || R.W<=0. || R.H<=0.) { return; }
            const FSlateFontInfo Face=bBrush && !RubyLex::English() ? FRubyTypography::Brush(Points) : FRubyTypography::Text(Points);
            const auto Size=RubyGlyphRun::Measure(Value,Face);
            const double TW=std::max(1.,static_cast<double>(Size.X)),TH=std::max(1.,static_cast<double>(Size.Y));
            const double Fit=std::min({1.,R.W/(TW+2.),R.H/(TH+1.)});
            const double X=Justify==EJustify::Left ? R.X : (Justify==EJustify::Right ? R.Right()-TW*Fit : R.CX()-.5*TW*Fit);
            const double Y=R.CY()-.5*TH*Fit;
            RubyGlyphRun::Draw(Elements,Layer,At({X,Y,TW,TH},Fit),Value,Face,ESlateDrawEffect::None,C);
        }
    };


    // Every actionable shape is registered by the same function that paints it.
    // A stable command, rather than a row number, identifies the hot control.
    struct FPage
    {
        FRubyFolioState& S;
        FPainter& P;
        TArray<FLink>& Links;
        FCommand Hot;
        FBoxArea Center(double Width,double Height) const
        {
            return {(P.W-Width)*.5,(P.H-Height)*.5,Width,Height};
        }
        void Link(FBoxArea R,FCommand C) { Links.Add(FLink{R,C}); }
        void Left(FBoxArea R,const FString& T,int32 Size,FLinearColor InkColour=Ink,bool bBrush=false)
        {
            P.Text(R,T,Size,InkColour,bBrush,EJustify::Left);
        }

        void Paragraph(FBoxArea R,const FString& T,int32 Size,FLinearColor C,int32 Lines,bool bCenter=false)
        {
            if (T.IsEmpty() || Lines<1) { return; }
            if(RubyLex::English())
            {
                TArray<FString> Parts;
                RubyLex::Split(RubyLex::Text(T),R.W,Lines,Size,Parts);
                const double Gap=FMath::Min(R.H/FMath::Max(Parts.Num(),1),Size*1.86);
                const double Base=R.Y+(bCenter?(R.H-Gap*Parts.Num())*.5:0.);
                for(int32 I=0;I<Parts.Num();++I)
                    P.Text({R.X,Base+Gap*I,R.W,Gap},Parts[I],Size,C,false,bCenter?EJustify::Center:EJustify::Left);
                return;
            }
            const int32 Cols=std::max(1,static_cast<int32>(R.W/(Size*1.38)));
            int32 First=0;
            const double Step=R.H/Lines;
            for (int32 Line=0; Line<Lines && First<T.Len(); ++Line)
            {
                const int32 Span=bCenter ? FMath::Min(Cols,(T.Len()-First+Lines-Line-1)/(Lines-Line)) : Cols;
                int32 Last=Line+1==Lines ? T.Len() : FMath::Min(First+Span,T.Len());
                if (Last<T.Len() && FCString::Strchr(TEXT("。，！？、」』），》"),T[Last])) { ++Last; }
                if (Last<T.Len() && Last>First && T[Last-1]>=0xd800 && T[Last-1]<=0xdbff) { ++Last; }
                P.Text({R.X,R.Y+Line*Step,R.W,Step},T.Mid(First,Last-First),Size,C,false,
                    bCenter ? EJustify::Center : EJustify::Left);
                First=Last;
            }
        }

        void Seal(FBoxArea R)
        {
            if (!P.Image(EArt::Seal,R))
            {
                P.Fill(R,Red);
                P.Edge(R.Inset(3,3),Paper);
                P.Text(R.Inset(6,6),TEXT("夢"),26,Light,true);
            }
        }
        void PaperCard(FBoxArea R)
        {
            P.Fill(R.Down(7),Colour(0x051d1a,.43f));
            ++P.Layer;
            if (!P.Image(EArt::Silk,R)) { P.Fill(R,Paper); }
            ++P.Layer;
            P.Edge(R.Inset(5,5),Brass);
            P.Corner(R.Inset(9,9),Brass,22.);
            ++P.Layer;
        }
        void Button(FBoxArea R,const FString& Label,FCommand C,int32 Tone=0,bool bEnabled=true,int32 Size=16,bool bBrush=false)
        {
            const bool bOver=bEnabled && Hot==C;
            const bool bDark=bEnabled && (Tone>0 || bOver);
            const FLinearColor Base=!bEnabled ? Colour(0x645639,.055f) :
                (Tone==2 ? (bOver?Colour(0xbb513b):Red) : (bOver?Sea:(Tone==1?Pine:Colour(0x725b33,.099f))));
            P.Fill(R,Base);
            if (bOver) { P.Corner(R.Inset(3,3),Honey,10.); }
            else if (!Tone && bEnabled) { P.Edge(R,Colour(0x9d8249,.39f)); }
            P.Text(R.Inset(8,3),Label,Size,!bEnabled ? Muted : (bDark?Light:Ink),bBrush);
            if (bEnabled) { Link(R,C); }
        }

        void Veil(float Opacity=.56f)
        {
            P.Fill({0,0,P.W,P.H},Colour(0x071916,Opacity));++P.Layer;
        }

        void Frame(FBoxArea R,const FString& Label,const FString& Sub)
        {
            PaperCard(R);
            Seal({R.X+36,R.Y+26,50,50});
            Left({R.X+103,R.Y+21,205,60},Label,30,Pine,true);
            Left({R.X+315,R.Y+31,R.W-525,41},Sub,15,Muted);
            Button({R.Right()-177,R.Y+30,140,43},TEXT("返回　Esc"),{EOp::Back});
            P.Rule(R.X+34,R.Y+97,R.W-68);
        }

        void Mast(double CenterX,double Y,double Height,const FString& Name,FCommand C,bool bFirst=false)
        {
            const FBoxArea R{CenterX-172,Y,344,Height};
            const bool bSelected=Hot==C || (bFirst && Hot.Op==EOp::None);
            if (bSelected)
            {
                P.Fill(R.Inset(12,1),Colour(0x112e2b,.26f));
                for (double X : {R.X+15.,R.Right()-15.}) { P.Jewel(X,R.CY(),6.,Honey); }
                P.Rule(R.X+20,R.CY(),34,Gold); P.Rule(R.Right()-54,R.CY(),34,Gold);
            }
            P.Text(R.Inset(54,3),Name,bFirst?25:21,bSelected?Honey:Light,true);
            Link(R,C);
        }
        void RightBadge(FBoxArea R,const FString& Label,FCommand C)
        {
            const bool bOver=Hot==C;
            P.Fill(R,bOver ? Pine : Colour(0x0a201e,.79f));
            P.Corner(R.Inset(4,4),bOver ? Honey : Gold,8);
            P.Text(R.Inset(9,4),Label,16,bOver?Honey:Light);
            Link(R,C);
        }
        void Wash(bool bPause)
        {
            const double Width=bPause?850.:760.;
            if (!P.Image(EArt::Wash,{0,0,Width,P.H}))
            {
                P.Fill({0,0,509,P.H},Colour(0x123632,.94f));
                P.Image(EArt::Jade,{0,0,509,P.H},.56f);
                P.Fill({506,0,2,P.H},Gold);
            }
            ++P.Layer;
            P.Image(EArt::Sprig,{0,0,712,P.H},.39f);
            ++P.Layer;
        }

        #include "RubyPlaybook.inl"

        void Front()
        {
            Wash(false);
            const bool bContinue=S.Cabinet->Newest()>=0;
            const double X=249.,Y=(P.H-920.)*.5;
            const double Height=bContinue ? 382. : 438.;
            const FBoxArea Title{X-Height*.25,Y+32.,Height*.5,Height};
            if (!P.Image(EArt::Title,Title))
            {
                static const TCHAR* const Letters[]={TEXT("紅"),TEXT("樓"),TEXT("入"),TEXT("夢")};
                for (int32 I=0; I<4; ++I)
                {
                    P.Text({X-65,Y+40+I*96.,130,97},Letters[I],66,Light,true);
                }
                Seal({X+77,Y+353,44,44});
            }
            const double Start=Y+(bContinue?428.:494.);
            int32 Index=0;
            const auto Item=[&](const FString& Label,EOp Op)
            {
                Mast(X,Start+Index*56.,55.,Label,{Op},Index==0);
                ++Index;
            };
            Item(TEXT("閒逛模式"),EOp::Continue);
            Mast(X,Start+Index*56.,55.,TEXT("劇情模式"),Cmd(FRubyTale::ECmd::Index));++Index;
            if (bContinue)
            {
                Item(TEXT("重從園門起步"),EOp::Begin);
                Mast(X,Start+Index*56.,55.,TEXT("閒逛存卷"),FCommand::Open(EPage::Load));++Index;
            }
            Item(TEXT("原文與考據"),EOp::Reader);
            Mast(X,Start+Index*56.,55.,TEXT("遊園設定"),FCommand::Open(EPage::Options));++Index;
            Item(TEXT("離開遊戲"),EOp::Quit);
            P.Rule(X-132,Y+843,264,Gold);
            P.Text({X-170,Y+851,340,35},TEXT("紅樓夢　·　程甲本一百二十回"),14,Paper);
            RightBadge({P.W-510,31,163,46},RubyLex::English()?TEXT("繁體中文   L"):TEXT("English   L"),{EOp::Language});
            RightBadge({P.W-334,31,140,46},TEXT("凡例與署名"),FCommand::Open(EPage::About));
            RightBadge({P.W-181,31,143,46},TEXT("操作　F1"),FCommand::Open(EPage::Help));
            const FBoxArea Scene{P.W-358,P.H-114,320,77};
            const FCommand Next{EOp::Scene,1};
            P.Fill(Scene,Hot==Next?Pine:Colour(0x0a201e,.82f));
            P.Edge(Scene.Inset(4,4),Gold);
            P.Corner(Scene.Inset(7,7),Gold,10.);
            P.Text({Scene.X+12,Scene.Y+9,146,55},S.Snapshot.Scene.IsEmpty()?FString(TEXT("換一景")):S.Snapshot.Scene,25,Honey,true);
            P.Text({Scene.X+162,Scene.Y+11,145,54},RubyWeather::Stamp(S.Snapshot.Hour,S.Snapshot.Climate,0,0.,RubyLex::English()),15,Light);
            Link(Scene,Next);
            P.Text({Scene.X,Scene.Base()+3,Scene.W,27},TEXT("左右鍵換景"),12,Light);
        }
        void Pause()
        {
            Veil(.31f);Wash(true);
            const double X=255.,Y=(P.H-920.)*.5;
            Seal({X-35,Y+33,70,70});
            P.Text({X-203,Y+119,406,58},S.Snapshot.Place.IsEmpty()?FString(TEXT("遊園小憩")):S.Snapshot.Place,31,Light,true);
            P.Text({X-200,Y+184,400,37},S.Snapshot.District+TEXT("　")+RubyWeather::Stamp(S.Snapshot.Hour,S.Snapshot.Climate,
                S.Cabinet->Settings.WeatherMode,S.Cabinet->Settings.WeatherTime,RubyLex::English()),17,Honey);
            P.Rule(X-165,Y+236,330,Gold);
            int32 I=0;
            const auto Item=[&](const FString& Label,FCommand C)
            {
                Mast(X,Y+251+I*47.,46.,Label,C,I==0);
                ++I;
            };
            const bool bDrama=S.Host->Tale && S.Host->Tale->Active();
            Item(bDrama?TEXT("回到現場"):TEXT("繼續漫遊"),{EOp::Resume});
            const bool Eye=S.Cabinet->Settings.bFirstPerson;
            Item(RubyLex::English() ? (Eye?TEXT("Third person   V"):TEXT("First person   V")) :
                (Eye?TEXT("切回第三人稱　V"):TEXT("第一人稱遊園　V")),FCommand::Set(ESetting::FirstPerson,Eye?0:1));
            if(bDrama)Item(TEXT("當前劇情"),Cmd(FRubyTale::ECmd::Read));
            Item(TEXT("遊園輿圖"),{EOp::Atlas});
            if(!bDrama)Item(TEXT("遊園路線"),FCommand::Open(EPage::Tours));
            Item(TEXT("原文與考據"),{EOp::Reader});
            Item(TEXT("寫入存卷"),FCommand::Open(EPage::Save));
            Item(TEXT("取回存卷"),FCommand::Open(EPage::Load));
            Item(TEXT("遊園設定"),FCommand::Open(EPage::Options));
            Item(TEXT("操作說明"),FCommand::Open(EPage::Help));
            Item(TEXT("留景"),{EOp::Photo});
            Item(TEXT("回到卷首"),{EOp::Front});
            Item(TEXT("離開遊戲"),{EOp::Quit});
            P.Rule(X-165,Y+835,330,Gold);
            P.Text({X-194,Y+847,388,39},(RubyLex::English()?FString::Printf(TEXT("Waypoints %d / %d     Walked %.2f km"),
                S.Known,S.Fast.Num(),S.Snapshot.Km):FString::Printf(TEXT("已訪驛點　%d / %d　　行走 %.2f 公里"),
                S.Known,S.Fast.Num(),S.Snapshot.Km)),15,Leaf);
        }


        template<SIZE_T N>
        void Choices(FBoxArea R,const FString& Caption,ESetting Key,const TCHAR* const (&Names)[N],int32 Selected)
        {
            Left({R.X,R.Y,118,R.H},Caption,16);
            const double Pitch=(R.W-122.)/static_cast<double>(N);
            for (int32 I=0; I<static_cast<int32>(N); ++I)
            {
                Button({R.X+130.+Pitch*I,R.Y,Pitch-8.,R.H},Names[I],FCommand::Set(Key,I),I==Selected?1:0,true,15);
            }
        }
        void Slider(FBoxArea R,const FString& Caption,ESetting Key)
        {
            const FScale Range=FScale::For(Key);
            const double Value=Dial(S.Cabinet->Settings,Key);
            const FCommand C=FCommand::Slider(Key);
            const FLinearColor Tint=Hot==C ? Red : Sea;
            const double Start=R.X+(R.W>=500.?143.:104.),End=R.Right()-86.;
            const double X=Start+Range.Fraction(Value)*(End-Start),Y=R.CY();
            Left({R.X,R.Y,Start-R.X-12.,R.H},Caption,16);
            P.Rule(Start,Y-1.5,End-Start,Brass,3.);
            P.Rule(Start,Y-2.,X-Start,Tint,4.);
            if (Hot==C) { P.Corner({Start-11.,R.Y,End-Start+22.,R.H},Brass,6.); }
            P.Jewel(X,Y,11.,Tint);P.Jewel(X,Y,4.,Light);
            const bool bAngle=Key==ESetting::Fov;
            const int32 Units=static_cast<int32>(std::round(Value*(bAngle?1.:100.)));
            const FString Amount=FString::FromInt(Units)+(bAngle?TEXT("°"):TEXT("％"));
            P.Text({End+12.,R.Y,73.,R.H},Amount,15,Tint,false,EJustify::Right);
            Link({Start-10.,R.Y,End-Start+20.,R.H},C);
        }
        void Options()
        {
            Veil(.14f);
            const FBoxArea R{P.W-907.,(P.H-928.)*.5,872,928};
            const FRubyPreferences& A=S.Cabinet->Settings;
            Frame(R,TEXT("遊園設定"),S.Cabinet->bReadOnly?TEXT("本次遊園有效，偏好檔案唯讀"):TEXT("調整時即時預覽，放開滑桿便會儲存"));
            const double X=R.X+43,Y=R.Y+115,W=R.W-86,H=41.;
            SeasonRows(X,Y,W,H,A);
            Choices({X,Y+96,W-239,H},TEXT("時光"),ESetting::Clock,Seasons,A.bAmbientClock?1:0);
            Button({X+W-228.,Y+96,228.,H},FString(A.bEnglish?TEXT("Y   Weather · "):TEXT("Y　天氣 · "))+
                RubyWeather::Name(A.WeatherMode,A.bEnglish),FCommand::Open(EPage::Weather),2);
            P.Rule(X,Y+149,W,Brass);
            Choices({X,Y+161,W,H},TEXT("畫質"),ESetting::Quality,Qualities,A.Quality);
            Choices({X,Y+209,W,H},TEXT("幀率上限"),ESetting::Cap,Limits,A.Cap);
            Slider({X,Y+257,W,H},TEXT("視野"),ESetting::Fov);
            Slider({X,Y+305,W,H},TEXT("轉頭速度"),ESetting::Sensitivity);
            Slider({X,Y+353,W,H},TEXT("步伐晃動"),ESetting::Sway);
            P.Rule(X,Y+406,W,Brass);
            const double Half=(W-33.)*.5;
            Slider({X,Y+418,Half,H},TEXT("總音量"),ESetting::Master);
            Slider({X+Half+33,Y+418,Half,H},TEXT("琴簫"),ESetting::Music);
            Slider({X,Y+466,Half,H},TEXT("環境"),ESetting::Ambient);
            Slider({X+Half+33,Y+466,Half,H},TEXT("音效"),ESetting::FX);
            Slider({X,Y+514,Half,H},TEXT("旁白"),ESetting::Narration);
            Slider({X+Half+33,Y+514,Half,H},TEXT("角色對白"),ESetting::Dialogue);
            P.Rule(X,Y+567,W,Brass);
            struct FToggle { ESetting Key;const TCHAR* Caption;bool bOn; };
            const FToggle Items[]={{ESetting::Fullscreen,TEXT("全螢幕"),A.bFullscreen},
                {ESetting::Reverse,TEXT("反轉上下"),A.bReverse},{ESetting::Minimap,TEXT("小地圖"),A.bMinimap},
                {ESetting::Guide,TEXT("步行指引"),A.bGuide},{ESetting::Hud,TEXT("遊園介面"),A.bHud},
                {ESetting::Subtitles,TEXT("地點提示"),A.bSubtitles},
                {ESetting::AutoCamera,TEXT("自動視角"),A.bAssistCamera},
                {ESetting::FirstPerson,TEXT("第一人稱 V"),A.bFirstPerson}};
            const double Pitch=(W+8.)/3.;
            const double TogglePitch=(W+8.)/4.;
            for (int32 I=0; I<static_cast<int32>(UE_ARRAY_COUNT(Items)); ++I)
            {
                const FToggle& V=Items[I];
                const FString Label=FString(V.Caption)+(V.bOn?TEXT("　開"):TEXT("　關"));
                Button({X+TogglePitch*(I%4),Y+576+(I/4)*45.,TogglePitch-8.,H},Label,FCommand::Set(V.Key,V.bOn?0:1),V.bOn?1:0);
            }
            P.Text({X,Y+666,Pitch-8.,H},TEXT("C 回正　X 自動視角"),14,Muted);
            Button({X+Pitch,Y+666,Pitch-8.,H},A.bEnglish?TEXT("繁體中文   L"):TEXT("English   L"),{EOp::Language});
            Button({X+2.*Pitch,Y+666,Pitch-8.,H},A.bEnglish?TEXT("Languages"):TEXT("語言設定"),FCommand::Open(EPage::Language),2);
            P.Rule(X,Y+716,W,Brass);
            Button({X,R.Base()-90,169.,52.},TEXT("還原預設"),{EOp::Reset});
            Button({X+W-169.,R.Base()-90,169.,52.},TEXT("完成"),{EOp::Back,1},2,true,20,true);
            const FString Notice=S.Status.IsEmpty()?FString(TEXT("選中滑桿後可用左右鍵微調")):S.Status;
            P.Text({X+178,R.Base()-90,W-356.,52.},Notice,14,S.Status.IsEmpty()?Muted:Red);
        }

        void SeasonRows(double X,double Y,double W,double H,const FRubyPreferences& A)
        {
            if(A.bEnglish)
            {
                Choices({X,Y,W,H},TEXT("Hour"),ESetting::Hour,EnHours,A.Hour);
                Choices({X,Y+48,W,H},TEXT("Season"),ESetting::Climate,EnSeasons,RubyWeather::Season(A.Climate));
            }
            else
            {
                Choices({X,Y,W,H},TEXT("時辰"),ESetting::Hour,HourNames,A.Hour);
                Choices({X,Y+48,W,H},TEXT("季節"),ESetting::Climate,Climates,RubyWeather::Season(A.Climate));
            }
        }
        void Weather()
        {
            const auto& A=S.Cabinet->Settings;
            const bool EN=A.bEnglish;
            // Keep the western half of the scene unobscured for the live preview.
            const FBoxArea R{P.W-824.,(P.H-696.)*.5,784.,696.};
            Frame(R,EN?TEXT("Weather"):TEXT("四時風物"),EN?TEXT("Y   ·   Live preview"):TEXT("Y　·　即時預覽"));
            const double X=R.X+42.,Y=R.Y+122.,W=R.W-84.;
            SeasonRows(X,Y,W,40.,A);
            P.Rule(X,Y+109.,W,Brass);
            Left({X,Y+119.,W,38.},EN?TEXT("Weather     1 – 8"):TEXT("天氣　　1 至 8 快選"),17,Pine);
            const double Pitch=(W+10.)/4.;
            for(int32 I=0;I<=RubyWeather::Variable;++I)
            {
                const FString Label=FString::FromInt(I+1)+TEXT("  ")+RubyWeather::Name(I,EN);
                Button({X+(I%4)*Pitch,Y+165.+(I/4)*62.,Pitch-10.,52.},Label,FCommand::Set(ESetting::SkyMode,I),
                    I==A.WeatherMode?1:0,true,17);
            }
            const bool Auto=A.WeatherMode==RubyWeather::Variable;
            const auto Now=RubyWeather::Stamp(A.Hour,A.Climate,A.WeatherMode,A.WeatherTime,EN);
            P.Fill({X,Y+305,W,77},Colour(0x233c37,.063f));
            Left({X+16,Y+305,W*.59-18.,77},Now,19,Pine,!EN);
            if(Auto)
            {
                const int32 Next=RubyWeather::Sky(A.Climate,A.WeatherMode,A.WeatherTime+RubyWeather::Interval);
                const int32 Until=FMath::CeilToInt(RubyWeather::Interval-std::fmod(A.WeatherTime,RubyWeather::Interval));
                const FString More=EN ? FString::Printf(TEXT("Next · %s in %d s"),RubyWeather::Name(Next,EN),Until) :
                    FString::Printf(TEXT("約 %d 秒後　%s"),Until,RubyWeather::Name(Next,EN));
                P.Text({X+W*.55,Y+305,W*.45-16.,77},More,16,Sea,false,EJustify::Right);
            }
            else P.Text({X+W*.59,Y+305,W*.41-16.,77},RubyWeather::Name(A.WeatherMode,EN),16,Sea,false,EJustify::Right);
            Left({X,Y+394,W,35.},EN?TEXT("Seasonal follows the scene. Dynamic advances while you explore."):
                TEXT("隨景沿用季節與故事安排。自然變化會隨你在園中行走的時間推進。"),16,Muted);
            Left({X,Y+429,W,35.},EN?TEXT("Rain fades under cover. The forecast pauses in menus and films."):
                TEXT("入室後雨聲轉輕。選單、留景與影片播放時，天氣進度暫停。"),16,Muted);
            P.Rule(X,Y+482,W,Brass);
            Left({X,Y+499,W-195.,47.},S.Status.IsEmpty()?(EN?TEXT("Y   Return"):TEXT("Y　返回")):S.Status,15,S.Status.IsEmpty()?Muted:Red);
            Button({R.Right()-215.,Y+499,173.,47.},TEXT("完成"),{EOp::Back,1},2,true,18,true);
        }
        void Language()
        {
            Veil(.42f);
            const auto& A=S.Cabinet->Settings;
            const bool EN=A.bEnglish,Drama=S.Host->Tale!=nullptr;
            const FBoxArea R=Center(910.,Drama?620.:488.);
            Frame(R,EN?TEXT("Languages"):TEXT("語言設定"),EN?TEXT("Saved on this device"):TEXT("偏好儲存在本機"));
            const double X=R.X+58,Y=R.Y+138,W=R.W-116,H=54.;
            const TCHAR* const Two[]={TEXT("繁體中文"),TEXT("English")};
            const TCHAR* const Three[]={TEXT("繁體中文"),TEXT("English"),EN?TEXT("Parallel"):TEXT("中英對讀")};
            Choices({X,Y,W,H},EN?TEXT("Interface"):TEXT("介面"),ESetting::Interface,Two,A.bEnglish?1:0);
            Choices({X,Y+74,W,H},EN?TEXT("Novel"):TEXT("原著"),ESetting::VolumeLanguage,Three,A.BookLanguage);
            if(Drama)
            {
                Choices({X,Y+148,W,H},EN?TEXT("Subtitles"):TEXT("影片字幕"),ESetting::Caption,Two,A.bEnglishSubs?1:0);
                Left({X,Y+222,W,H},EN?TEXT("Original Mandarin · Dialogue and narration have separate volume controls."):
                    TEXT("中文原聲　·　旁白與人物對白可在設定中分別調整音量。"),17,Muted);
            }
            P.Rule(X,R.Base()-174,W,Brass);
            Left({X,R.Base()-159,W,39},EN?TEXT("L switches the interface and subtitles. B changes the reading layout."):
                TEXT("L 切換介面與字幕。閱讀全文時，按 B 切換原文、英譯與對讀。"),16,Muted);
            if(Drama)Left({X,R.Base()-120,W,38},EN?TEXT("During films or character previews, press U to switch subtitles only."):
                TEXT("看影片或情榜試鏡時，按 U 單獨切換字幕。"),16,Muted);
            Button({R.Right()-216.,R.Base()-74,164.,46.},TEXT("完成"),{EOp::Back,1},2,true,18,true);
            if(!S.Status.IsEmpty())Left({X,R.Base()-74,W-188.,46.},S.Status,15,Red);
        }
        void Help()
        {
            Veil();
            const FBoxArea R=Center(1228,874);
            Frame(R,TEXT("遊園指南"),TEXT("初次進園，順著水聲走到沁芳亭"));
            struct FHint { const TCHAR* Key;const TCHAR* Caption; };
            const FHint Hints[]={
                {TEXT("W A S D"),TEXT("移動，Shift 快走。第三人稱開啟自動視角時，長按 A 或 D 轉向。")},
                {TEXT("V"),TEXT("切換第一、第三人稱。第一人稱用滑鼠轉頭，A、D 左右平移。")},
                {TEXT("滑鼠 ／ Q"),TEXT("滑鼠或方向鍵環視。Q 或右鍵細看，滾輪調遠近。")},
                {TEXT("E"),TEXT("對準門窗即可開合。靠近長凳坐下，再按一次起身。")},
                {TEXT("M ／ T"),RubyLex::English()?TEXT("M opens the map. Tab changes floors. Pick a place and press T to travel."):TEXT("M 開輿圖，Tab 換層。選好景點或房間後按 T 直接傳送，初訪也可。")},
                {TEXT("F"),TEXT("選好路線後循路漫遊。再按一次或移動便會停步。")},
                {TEXT("G ／ H"),TEXT("分別收起步行指引或所有介面，再按一次恢復。")},
                {TEXT("J"),TEXT("查閱附近的原文、詩詞與器用紀錄。書冊內按 F 檢索。")},
                {TEXT("C ／ X ／ Y"),RubyLex::English()?TEXT("C centres the view. X toggles auto camera. Y opens weather. T opens settings."):TEXT("C 回正，X 開關自動視角。按 Y 選天氣，按 T 調整設定。")},
                {TEXT("P ／ F12"),TEXT("留景模式可用滾輪調視角。F12 可保存無字畫面。")},
                {TEXT("F5 ／ F6 ／ F9"),TEXT("寫入自動記錄、開啟手動存檔、讀取存檔。")},
                {TEXT("Esc ／ F1 ／ F11"),TEXT("開啟遊園選單或返回上一頁。F1 查看本頁，F11 切換全螢幕。")}
            };
            for (int32 I=0; I<static_cast<int32>(UE_ARRAY_COUNT(Hints)); ++I)
            {
                const FBoxArea B{R.X+47,R.Y+115+I*54.,R.W-94,53};
                if (I%2==0) { P.Fill(B,Colour(0x233c37,.068f)); }
                Left({B.X+17,B.Y+4,214,45},Hints[I].Key,16,Red);
                Left({B.X+245,B.Y+4,B.W-257,45},Hints[I].Caption,17,Ink);
            }
            P.Rule(R.X+47,R.Base()-93,R.W-94);
            P.Text({R.X+47,R.Base()-85,R.W-94,51},RubyLex::English()
                ? TEXT("Shift-click a spot on the map. Enter guides, F follows and T travels, even on a first visit.")
                : TEXT("輿圖可拖曳、滾輪縮放，按住 Shift 點選落腳處。Enter 步行引導，F 循路，T 直接傳送，Esc 收圖。"),16,Muted);
        }

        void About()
        {
            Veil();
            const FBoxArea R=Center(1236,825);
            Frame(R,TEXT("凡例與署名"),TEXT("底本、遊園與重建取捨"));
            const double W=R.W-103;
            struct FSection { const TCHAR* Title;const TCHAR* Body; };
            static const FSection Sections[]={
                {TEXT("底本"),TEXT("採維基文庫《紅樓夢》程甲本一百二十回，保留原書異體字與底本的二十五個缺格。園中匾額多用通行繁體，原文對讀仍顯示底本文字。")},
                {TEXT("輿圖"),TEXT("大觀園與兩府的門路參照回中行走次序。遠地經縮尺相接，同一地點不同時期的布置可能並置。東界兩橋通往夢境，南北渡口皆可往返。")},
                {TEXT("建築"),TEXT("格局、尺度與未言明的陳設參照清代營造資料、書畫與器物補足。部分屋宇共用構件與家具。書冊區分室內所見、直接引文與同宅參照。")},
                {TEXT("字與樂"),TEXT("題字採正風毛筆字型，正文採霞鶩文楷，另附補字字型。琴簫曲〈渡影〉以及風雨、腳步、開門聲皆為本作合成。")},
                {TEXT("文庫"),TEXT("由「原文與考據」可翻閱全文、檢索詞句、查閱器物與館藏連結。維基文庫文本依 CC BY-SA 4.0 使用，完整署名、來源與字型授權見隨附文件。")}
            };
            for (int32 I=0; I<static_cast<int32>(UE_ARRAY_COUNT(Sections)); ++I)
            {
                const double X=R.X+52,Y=R.Y+117+I*116.;
                Left({X,Y+21,123,55},Sections[I].Title,24,Red,true);
                Paragraph({X+149,Y+10,W-153,78},Sections[I].Body,16,Ink,2);
                P.Rule(X,Y+103,W);
            }
            Left({R.X+55,R.Base()-115,R.W-331,35},RubyLex::English()?
                TEXT("CHEN YAO CHUAN   ·   StarSea   ·   天河菁英超級聯盟"):TEXT("陳耀川（CHEN YAO CHUAN）　｜　星海奧拓 StarSea　｜　天河菁英超級聯盟"),16,Pine);
            Left({R.X+55,R.Base()-77,R.W-331,35},RubyLex::English()?
                TEXT("A Dream of Red Mansions   ·   Unreal Engine 5   ·   With support from 6.3 astra"):
                TEXT("紅樓入夢　·　Unreal Engine 5　·　中英離線版　·　6.3 astra 助力"),15,Muted);
            Button({R.Right()-251,R.Base()-101,196,51},TEXT("翻開書冊"),{EOp::Reader},1,true,20,true);
        }

        void Slots()
        {
            Veil();
            const FBoxArea R=Center(1110,814);
            const bool bSave=S.Page==EPage::Save;
            const FRubyCabinet& Cab=*S.Cabinet;
            const auto* Tale=S.Host->Tale;
            const FString Shelf=Tale && Tale->Active()?FString(TEXT("劇情　"))+Tale->TrackName(Tale->Route):FString(TEXT("閒逛模式"));
            Frame(R,bSave?TEXT("寫入存卷"):TEXT("取回存卷"),Shelf+TEXT("　・　手動三卷與自動一卷，分開保存。"));
            for (int32 I=0; I<4; ++I)
            {
                const FBoxArea Row{R.X+50,R.Y+118+I*140.,R.W-100.,127};
                const FRubyHeading& H=Cab.Heading[I];
                const bool bPresent=Cab.Present(I);
                const bool bAllow=bSave ? I>0 && !Cab.bReadOnly : bPresent;
                const FCommand C{EOp::Slot,I};
                const bool bOver=bAllow && Hot==C;
                const FLinearColor FG=bOver?Light:Ink,Sub=bOver?Honey:Muted;
                P.Fill(Row,bOver?Pine:Colour(0x113930,bAllow?.08f:.041f));
                P.Edge(Row,Brass);
                if (bOver) { P.Corner(Row.Inset(4,4),Gold,13.); }
                P.Text({Row.X+16,Row.Y+35,153,54},SlotNames[I],22,bOver?Honey:Red,true);
                P.Fill({Row.X+183,Row.Y+21,1,85},Brass);
                const double X=Row.X+209,W=Row.W-389;
                if (bPresent)
                {
                    Left({X,Row.Y+9,W,44},H.Name.IsEmpty()?H.District:H.Name,23,FG,true);
                    const FString Caption=H.District+(H.Level>0?TEXT("　樓上　"):TEXT("　地面　"))+
                        RubyWeather::Stamp(H.Hour,H.Climate,H.WeatherMode,H.WeatherTime,RubyLex::English())+(RubyLex::English()?FString::Printf(TEXT("  %.2f km"),H.Km):FString::Printf(TEXT("　%.2f 公里"),H.Km));
                    Left({X,Row.Y+50,W,31},Caption,15,Sub);
                    const FString Source=H.bBackup ? TEXT("從備援讀取　") : (H.bTemporary ? TEXT("暫存復原　") : (H.bLegacy ? TEXT("舊版存卷　"):TEXT("")));
                    Left({X,Row.Y+83,W,32},Source+H.Date,14,Sub);
                }
                else
                {
                    Left({X,Row.Y+35,W,56},H.bDamaged ? TEXT("檔案損壞，沒有可讀備援") : TEXT("尚未留記"),18,Sub);
                }
                const FString Label=bSave ? (I==0?TEXT("只供續玩"):(Cab.bReadOnly?TEXT("唯讀"):(bPresent||H.bDamaged?TEXT("覆寫"):TEXT("寫入"))))
                    : (bPresent?TEXT("展卷"):TEXT(""));
                P.Text({Row.Right()-164,Row.Y+42,146,43},Label,18,bAllow?FG:Sub);
                if (bAllow) { Link(Row,C); }
            }
            const FString Status=!S.Status.IsEmpty() ? S.Status : (Cab.bReadOnly ? FString(TEXT("存檔目錄唯讀，請檢查可用空間與權限。")) : FString());
            P.Text({R.X+50,R.Base()-134,R.W-100,39},Status,16,Red);
            P.Text({R.X+50,R.Base()-92,R.W-100,52},
                TEXT("遊戲只在本機讀寫。每卷保留上一份備援，換機時請複製整個存檔資料夾。"),16,Muted);
        }


        void Tours()
        {
            Veil();
            const FBoxArea R=Center(1280,818);
            Frame(R,TEXT("遊園路線"),TEXT("只作引路，隨時可改道。"));
            const double X=R.X+45,Y=R.Y+120;
            for (int32 I=0; I<S.Trips.Num(); ++I)
            {
                const FBoxArea Row{X,Y+I*71.,309,61};
                const FCommand C{EOp::TourIndex,I};
                const bool bOn=S.Tour==I || Hot==C;
                P.Fill(Row,bOn?Pine:Colour(0x17362e,.072f));
                if (bOn) { P.Corner(Row.Inset(4,4),Gold); }
                P.Text({X+9,Row.Y+7,72,45},FString::Printf(TEXT("%02d"),I+1),16,bOn?Honey:Red);
                Left({X+92,Row.Y+5,188,49},S.Trips[I].Title,22,bOn?Light:Ink,true);
                Link(Row,C);
            }
            P.Fill({X+336,Y,1.,634},Brass);
            if (!S.Trips.IsValidIndex(S.Tour)) { return; }
            const FTrip& T=S.Trips[S.Tour];
            const double Start=X+373,Width=R.Right()-Start-59;
            Left({Start,Y,Width-153,56},T.Title,31,Pine,true);
            const FString Count=(RubyLex::English()?FString::Printf(TEXT("%d stops"),T.Stops.Num()):FString::Printf(TEXT("共 %d 站"),T.Stops.Num()));
            P.Text({Start+Width-140,Y+9,140,39},Count,16,Red,false,EJustify::Right);
            Left({Start,Y+67,Width,49},T.Description,16);
            P.Rule(Start,Y+137,Width);
            for (int32 I=0; I<T.Stops.Num(); ++I)
            {
                const int32 Id=T.Stops[I];
                const bool bSeen=S.Host && S.Host->Visited && S.Host->Visited(Id);
                const FCommand C{EOp::Atlas,Id};
                const double A=Start+(I/5)*Width*.5;
                const double B=Y+163+(I%5)*60.;
                const FBoxArea Row{A,B,Width*.5-17.,49};
                if (Hot==C) { P.Fill(Row,Colour(0x9e6c30,.14f)); }
                if (I%5!=4 && I+1<T.Stops.Num()) { P.Fill({A+14.,Row.CY(),1.,60.},Brass); }
                P.Jewel(A+14.,Row.CY(),8.5,bSeen?Sea:Red);
                if (bSeen) { P.Jewel(A+14.,Row.CY(),3.3,Paper); }
                P.Text({A+34.,B+3.,40.,41.},FString::Printf(TEXT("%02d"),I+1),14,Muted);
                Left({A+87.,B,Row.W-91.,49.},T.Names[I],20,Hot==C?Red:Ink,true);
                Link(Row,C);
            }
            P.Rule(Start,Y+482,Width);
            Left({Start,Y+492,Width,42},TEXT("點地名可先看地圖。循路時按 Shift 快走，按 F 停下。"),15,Muted);
            const double Half=(Width-15.)*.5;
            Button({Start,Y+559,Half,61},TEXT("只看引導"),{EOp::TourStart,0,0},1,true,22,true);
            Button({Start+Half+15.,Y+559,Half,61},TEXT("開始循路"),{EOp::TourStart,0,1},2,true,22,true);
        }

        void Dialog()
        {
            Links.Reset();
            ++P.Layer;
            Veil(.64f);
            const FBoxArea R=Center(696,320);
            PaperCard(R);
            FString Title,Message;
            switch (S.Prompt)
            {
                case EPrompt::Quit:
                    Title=TEXT("離開遊戲");
                    Message=S.Snapshot.bStarted && !S.Cabinet->bReadOnly ?
                        TEXT("離開前會自動記下目前的遊園位置。") : TEXT("合上畫卷，返回桌面。");
                    break;
                case EPrompt::Front:
                    Title=TEXT("回到卷首");
                    Message=S.Cabinet->bReadOnly?TEXT("存卷唯讀，未儲存的進度將結束。"):TEXT("目前的遊園位置會寫入自動記錄。");
                    break;
                case EPrompt::Begin:
                    Title=TEXT("重遊園林");
                    Message=TEXT("從園門重新起步，自動記錄會更新，三份手動存卷仍會保留。");
                    break;
                case EPrompt::Overwrite:
                    Title=TEXT("覆寫存卷");
                    Message=FString(TEXT("將本次漫遊寫入"))+SlotNames[FMath::Clamp(S.Remembered,0,3)]+
                        TEXT("。原有可讀記錄會留作備援。");
                    break;
                case EPrompt::Load:
                    Title=TEXT("取回存卷");
                    Message=TEXT("回到存卷記錄的時間與位置，尚未儲存的進度會中止。");
                    break;
                case EPrompt::Reset:
                    Title=TEXT("還原設定");
                    Message=TEXT("還原音量、畫面、時辰、景候與操作選項。");
                    break;
                default:break;
            }
            P.Text({R.X+45,R.Y+29,R.W-90,65},Title,28,Pine,true);
            P.Rule(R.X+76,R.Y+101,R.W-152);
            const int32 LineCount=Message.Len()>24 ? 2 : 1;
            Paragraph({R.X+60.,R.Y+(LineCount==2?119.:136.),R.W-120.,LineCount*36.},Message,17,Ink,LineCount,true);
            Button({R.X+61.,R.Base()-101.,276.,56.},TEXT("返回"),{EOp::Cancel},0,true,20,true);
            Button({R.Right()-337.,R.Base()-101.,276.,56.},TEXT("確定"),{EOp::Confirm},2,true,20,true);
        }

        void Draw()
        {
            Links.Reset();
            switch (S.Page)
            {
                case EPage::Drama:Drama();break;
                case EPage::Front:Front();break;
                case EPage::Pause:Pause();break;
                case EPage::Language:Language();break;
                case EPage::Options:Options();break;
                case EPage::Weather:Weather();break;
                case EPage::Help:Help();break;
                case EPage::About:About();break;
                case EPage::Save:
                case EPage::Load:Slots();break;
                case EPage::Tours:Tours();break;
            }
            if (S.Prompt!=EPrompt::None) { Dialog(); }
        }
    };

    class SMenu final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SMenu) {}
            SLATE_ARGUMENT(TSharedPtr<FRubyFolioState>, Model)
        SLATE_END_ARGS()

        void Construct(const FArguments& In)
        {
            State=In._Model;
            SetClipping(EWidgetClipping::ClipToBoundsAlways);
        }
        virtual bool SupportsKeyboardFocus() const override { return true; }
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1480.,920.); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
            FSlateWindowElementList& Elements,int32 LayerId,const FWidgetStyle&,bool) const override
        {
            if (!State || !State->Host || !State->Cabinet) { return LayerId; }
            FPainter Painter(G,Elements,LayerId,*State);
            FPage View{*State,Painter,Links,Hot};
            View.Draw();
            return Painter.Layer;
        }
        void Refresh()
        {
            Links.Reset();
            Hot={}; Pressed={}; Drag={};
            Invalidate(EInvalidateWidgetReason::Paint);
        }

        virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
        {
            const FKey Key=E.GetKey();
            if (E.IsRepeat() && Key!=EKeys::Up && Key!=EKeys::Down && Key!=EKeys::Left &&
                Key!=EKeys::Right && Key!=EKeys::PageUp && Key!=EKeys::PageDown && Key!=EKeys::Tab)
            {
                return FReply::Handled();
            }
            return Press(Key,E.IsShiftDown()) ? FReply::Handled() : FReply::Unhandled();
        }
        bool Press(const FKey& Key,bool bShift=false)
        {
            if (!State || !State->Host || !State->Cabinet) { return false; }
            auto& S=*State;
            if (Key==EKeys::Escape) { Execute({EOp::Back}); return true; }
            if(Key==EKeys::L && S.Prompt==EPrompt::None) { Execute({EOp::Language});return true; }
            if(S.Prompt==EPrompt::None && (S.Page==EPage::Options || S.Page==EPage::Weather) && Key==EKeys::Y)
            {
                Execute(S.Page==EPage::Weather?FCommand{EOp::Back}:FCommand::Open(EPage::Weather));
                return true;
            }
            if(S.Prompt==EPrompt::None && S.Page==EPage::Weather)
            {
                const FKey Row[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
                const FKey Pad[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
                                  EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight};
                for (int32 I=0;I<=RubyWeather::Variable;++I) if (Key==Row[I] || Key==Pad[I])
                {
                    Execute(FCommand::Set(ESetting::SkyMode,I));
                    return true;
                }
            }
            if (Key==EKeys::V && S.Prompt==EPrompt::None && S.Page==EPage::Pause)
            {
                Execute(FCommand::Set(ESetting::FirstPerson,S.Cabinet->Settings.bFirstPerson?0:1));
                return true;
            }
            if(Key==EKeys::U && S.Prompt==EPrompt::None && S.Page==EPage::Drama &&
               S.Host->Tale && S.Host->Tale->Sheet==FRubyTale::ESheet::Cast)
            {
                auto& V=S.Cabinet->Settings;
                V.bEnglishSubs=!V.bEnglishSubs;
                S.Cabinet->SaveSettings();
                S.Refresh();
                return true;
            }
            if (S.Prompt==EPrompt::None && S.Page==EPage::Drama && S.Host->OnScriptKey &&
                (Hot.Op==EOp::None || (Key!=EKeys::Enter && Key!=EKeys::SpaceBar)) && S.Host->OnScriptKey(Key)) return true;
            if (S.Prompt==EPrompt::None && S.Page==EPage::Front && (Key==EKeys::Two || Key==EKeys::NumPadTwo))
                {Execute({EOp::Drama,int32(FRubyTale::ECmd::Index),0});return true;}
            if (S.Prompt==EPrompt::None && S.Page==EPage::Front && (Key==EKeys::One || Key==EKeys::NumPadOne))
                {Execute({EOp::Continue});return true;}
            if (Key==EKeys::Tab || Key==EKeys::Up || Key==EKeys::Down)
            {
                Navigate(Key==EKeys::Up || bShift ? -1 : 1);
                return true;
            }
            if (Key==EKeys::Left || Key==EKeys::PageUp || Key==EKeys::Right || Key==EKeys::PageDown)
            {
                const int32 Step=Key==EKeys::Left || Key==EKeys::PageUp ? -1 : 1;
                if (S.Prompt!=EPrompt::None) { Navigate(Step); }
                else if (S.Page==EPage::Front) { Execute({EOp::Scene,Step}); }
                else if (S.Page==EPage::Options && Hot.Op==EOp::Slider)
                {
                    const ESetting Field=static_cast<ESetting>(Hot.Arg);
                    const FScale Range=FScale::For(Field);
                    double& Value=Dial(S.Cabinet->Settings,Field);
                    Value=Range.ToUnits(Range.Fraction(Value+Step*Range.Tick));
                    S.Apply(true);
                    Invalidate(EInvalidateWidgetReason::Paint);
                }
                else { Navigate(Step); }
                return true;
            }
            if (Key==EKeys::Enter || Key==EKeys::SpaceBar)
            {
                if (Hot.Op!=EOp::None) { Execute(Hot); }
                else if (S.Prompt!=EPrompt::None) { Execute({EOp::Cancel}); }
                else if (S.Page==EPage::Front) { Execute({S.Cabinet->Newest()>=0 ? EOp::Continue : EOp::Begin}); }
                else if (S.Page==EPage::Pause) { Execute({EOp::Resume}); }
                return true;
            }
            if (S.Prompt!=EPrompt::None) { return true; }
            if (Key==EKeys::F1) { Execute(S.Page==EPage::Help?FCommand{EOp::Back}:FCommand::Open(EPage::Help)); return true; }
            if (Key==EKeys::M && S.Snapshot.bStarted) { Execute({EOp::Atlas});return true; }
            if (Key==EKeys::T && S.Page==EPage::Options) { Execute({EOp::Back});return true; }
            if (Key==EKeys::F11)
            {
                Execute(FCommand::Set(ESetting::Fullscreen,S.Cabinet->Settings.bFullscreen?0:1));
                return true;
            }
            return false;
        }

        virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
        {
            if (E.GetEffectingButton()==EKeys::RightMouseButton)
            {
                Execute({EOp::Back});return FReply::Handled().ReleaseMouseCapture();
            }
            if (E.GetEffectingButton()!=EKeys::LeftMouseButton) { return FReply::Handled(); }
            const auto P=Pointer(G,E);
            const FLink Hit=Find(P);
            Pressed=Hit.Command;
            Hot=Pressed;
            if (Hot.Op==EOp::Slider) { Drag=Hit; SetByPointer(P.X); }
            Invalidate(EInvalidateWidgetReason::Paint);
            if (Pressed.Op!=EOp::None)
            {
                return FReply::Handled().SetUserFocus(SharedThis(this),EFocusCause::Mouse).CaptureMouse(SharedThis(this));
            }
            return FReply::Handled().SetUserFocus(SharedThis(this),EFocusCause::Mouse);
        }
        virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
        {
            const auto P=Pointer(G,E);
            if (Drag.Command.Op==EOp::Slider && HasMouseCapture())
            {
                SetByPointer(P.X);
            }
            else if (E.GetCursorDelta().X!=0. || E.GetCursorDelta().Y!=0.)
            {
                const FCommand C=Find(P).Command;
                if (!(Hot==C)) { Hot=C; Invalidate(EInvalidateWidgetReason::Paint); }
            }
            return FReply::Handled();
        }
        virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override
        {
            if (E.GetEffectingButton()!=EKeys::LeftMouseButton || !HasMouseCapture()) { return FReply::Handled(); }
            const auto P=Pointer(G,E);
            const FCommand C=Pressed;
            Pressed={};
            if (Drag.Command.Op==EOp::Slider)
            {
                SetByPointer(P.X);
                CommitSlider();
            }
            else if (C.Op!=EOp::None && C==Find(P).Command) { Execute(C); }
            return FReply::Handled().ReleaseMouseCapture();
        }
        virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override
        {
            SLeafWidget::OnMouseCaptureLost(Event);
            Pressed={};
            CommitSlider();
        }
        virtual void OnMouseLeave(const FPointerEvent& E) override
        {
            SLeafWidget::OnMouseLeave(E);
            if (!HasMouseCapture()) { Hot={}; Invalidate(EInvalidateWidgetReason::Paint); }
        }
        virtual FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override
        {
            return FCursorReply::Cursor(Hot.Op==EOp::None ? EMouseCursor::Default : EMouseCursor::Hand);
        }
    private:
        TSharedPtr<FRubyFolioState> State;
        mutable TArray<FLink> Links;
        FCommand Hot,Pressed;
        FLink Drag;

        static FVector2D Pointer(const FGeometry& G,const FPointerEvent& E)
        {
            const auto P=G.AbsoluteToLocal(E.GetScreenSpacePosition());
            const auto Size=G.GetLocalSize();
            const double Scale=std::max(.001,std::min(static_cast<double>(Size.X)/1480.,static_cast<double>(Size.Y)/920.));
            return FVector2D(static_cast<double>(P.X)/Scale,static_cast<double>(P.Y)/Scale);
        }
        FLink Find(const FVector2D& P) const
        {
            for (int32 I=Links.Num()-1; I>=0; --I)
            {
                if (Links[I].Bounds.Contains(P.X,P.Y)) { return Links[I]; }
            }
            return {};
        }
        void Execute(FCommand C)
        {
            CommitSlider();
            FDispatch{*State}.Run(C);
            if (!State->Host || State->Widget.Pin().Get()!=this) { return; }
            const bool bSame=C.Op==EOp::Option || C.Op==EOp::TourIndex || C.Op==EOp::Slider;
            Refresh();
            if (bSame)
            {
                Hot=C;
                if (C.Op==EOp::Option && C.Arg>=static_cast<int32>(ESetting::Fullscreen))
                {
                    Hot.Choice=1-C.Choice;
                }
            }
        }
        void Navigate(int32 Step)
        {
            if (Links.IsEmpty()) { return; }
            int32 At=INDEX_NONE;
            for (int32 I=0; I<Links.Num(); ++I) { if (Links[I].Command==Hot) { At=I; break; } }
            if (At==INDEX_NONE) { At=Step>0 ? 0 : Links.Num()-1; }
            else { At=(At+Step+Links.Num())%Links.Num(); }
            Hot=Links[At].Command;
            Invalidate(EInvalidateWidgetReason::Paint);
        }
        void SetByPointer(double X)
        {
            if (!State->Cabinet || Drag.Command.Op!=EOp::Slider) { return; }
            const ESetting Key=static_cast<ESetting>(Drag.Command.Arg);
            const FScale Range=FScale::For(Key);
            double& Current=Dial(State->Cabinet->Settings,Key);
            const double Desired=Range.ToUnits((X-Drag.Bounds.X-10.)/std::max(1.,Drag.Bounds.W-20.));
            if (std::abs(Current-Desired)>1.e-6)
            {
                Current=Desired;
                State->Apply(false);
                Invalidate(EInvalidateWidgetReason::Paint);
            }
        }
        void CommitSlider()
        {
            if (Drag.Command.Op!=EOp::Slider) { return; }
            const ESetting Key=static_cast<ESetting>(Drag.Command.Arg);
            Drag={};
            State->Persist();
            if (Key==ESetting::Master || Key==ESetting::FX) { State->Sound(TEXT("mark")); }
            Invalidate(EInvalidateWidgetReason::Paint);
        }
    };
}


FRubyFolio::FRubyFolio()=default;
FRubyFolio::~FRubyFolio()
{
    Shutdown();
}

bool FRubyFolio::Initialize(FRubyCabinet& Cabinet,const TSharedPtr<FJsonObject>& Garden)
{
    if (!Garden) { return false; }
    TSharedPtr<FRubyFolioState> NewState=MakeShared<FRubyFolioState>();
    NewState->Host=this;
    NewState->Cabinet=&Cabinet;
    if (!NewState->Load(Garden))
    {
        UE_LOG(LogTemp,Error,TEXT("Honglou folio: missing or incompatible Honglou/Data/tours.json"));
        return false;
    }
    Shutdown();
    State=MoveTemp(NewState);
    return true;
}

void FRubyFolio::Open(EPage Page)
{
    if (!State || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) { return; }
    State->Persist();
    State->Page=Page;
    State->Prompt=RubyMenu::EPrompt::None;
    State->Remembered=INDEX_NONE;
    State->History.Reset();
    State->Status.Reset();
    State->bCancelToHost=false;
    if (Page==EPage::Tours) { State->Tour=0; }
    State->Refresh();
    TSharedPtr<RubyMenu::SMenu> Panel=State->Widget.Pin();
    if (!Panel)
    {
        Panel=SNew(RubyMenu::SMenu).Model(State);
        State->Widget=Panel;
        State->Viewport=GEngine->GameViewport;
        GEngine->GameViewport->AddViewportWidgetContent(Panel.ToSharedRef(),18000);
    }
    else { Panel->Refresh(); }
    FSlateApplication::Get().SetKeyboardFocus(Panel,EFocusCause::SetDirectly);
}

void FRubyFolio::Refresh()
{
    if (!State) { return; }
    if (const TSharedPtr<RubyMenu::SMenu> Panel=State->Widget.Pin())
    {
        State->Refresh();
        Panel->Refresh();
    }
}

bool FRubyFolio::IsOpen() const
{
    return State.IsValid() && State->Widget.IsValid();
}
FRubyFolio::EPage FRubyFolio::CurrentPage() const
{
    return State ? State->Page : EPage::Front;
}
bool FRubyFolio::HandleKey(const FKey& Key)
{
    const TSharedPtr<RubyMenu::SMenu> Panel=State ? State->Widget.Pin() : nullptr;
    return Panel.IsValid() && Panel->Press(Key);
}
void FRubyFolio::ConfirmQuit()
{
    if (!State) { return; }
    const bool bExternal=!IsOpen();
    if (bExternal)
    {
        const bool bStarted=GetContext && GetContext().bStarted;
        Open(bStarted?EPage::Pause:EPage::Front);
    }
    if (const TSharedPtr<RubyMenu::SMenu> Panel=State->Widget.Pin())
    {
        State->Prompt=RubyMenu::EPrompt::Quit;
        State->bCancelToHost=bExternal || State->bCancelToHost;
        State->Persist();
        Panel->Refresh();
    }
}
void FRubyFolio::Close()
{
    if (!State) { return; }
    State->Persist();
    const TSharedPtr<RubyMenu::SMenu> Panel=State->Widget.Pin();
    State->Widget.Reset();
    if (UGameViewportClient* Viewport=State->Viewport.Get())
    {
        if (Panel && FSlateApplication::IsInitialized()) { Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef()); }
    }
    State->Viewport.Reset();
}
void FRubyFolio::Shutdown()
{
    if (!State) { return; }
    Close();
    State->Host=nullptr;
    State->Cabinet=nullptr;
    State.Reset();
}
int32 FRubyFolio::TourCount() const
{
    return State ? State->Trips.Num() : 0;
}
FString FRubyFolio::TourName(int32 Index) const
{
    return State && State->Trips.IsValidIndex(Index) ? State->Trips[Index].Title : FString();
}
const TArray<int32>& FRubyFolio::TourStops(int32 Index) const
{
    static const TArray<int32> Empty;
    return State && State->Trips.IsValidIndex(Index) ? State->Trips[Index].Stops : Empty;
}
