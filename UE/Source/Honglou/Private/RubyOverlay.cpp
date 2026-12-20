#include "RubyJourney.h"
#include "RubyLanguage.h"
#include "RubyCompany.h"
#include "HonglouGameMode.h"
#include "RubyDoors.h"
#include "RubyWorld.h"
#include "RubyTypography.h"
#include "RubyGlyphRun.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/PackageName.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"
#include <algorithm>
#include <cmath>

namespace RubyPaper
{
static FLinearColor Colour(uint32 C,float A=1.f)
{
    auto R=FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C)));
    R.A=A;
    return R;
}
static const FLinearColor Ivory=Colour(0xfff3d5);
static const FLinearColor Tea=Colour(0xe2c08a);
static const FLinearColor Seal=Colour(0xa9432e);
static const FLinearColor Jade=Colour(0x255652);
static const FLinearColor Ink=Colour(0x102a29);
static const TCHAR* const Weather[]={TEXT("春和"),TEXT("荷夏"),TEXT("秋色"),TEXT("冬雪"),TEXT("聽雨")};
static const TCHAR* const TimeNames[]={TEXT("清晨"),TEXT("晴晝"),TEXT("斜陽"),TEXT("月夜")};
static const TCHAR* const Steps[]={TEXT("展卷"),TEXT("開卷讀書"),TEXT("理清步道"),TEXT("安置屋宇"),
    TEXT("點燈啟戶"),TEXT("裝裱輿圖"),TEXT("入園")};
static FVector2f V(double X,double Y) {return FVector2f(float(X),float(Y));}
static FVector2f Angle(double A){return V(std::cos(A),std::sin(A));}
struct FCanvas
{
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int32 L;
    FRubyJourney& J;
    double Scale,W,H;
    const FSlateBrush* White=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
    TSharedRef<FSlateFontMeasure> Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    FCanvas(const FGeometry& In,FSlateWindowElementList& Buffer,int32 Layer,FRubyJourney& InState)
        :G(In),Out(Buffer),L(Layer),J(InState)
    {
        const auto Size=G.GetLocalSize();
        const double Ref=std::min(double(Size.Y)/960.,double(Size.X)/1500.);
        Scale=std::max(.01,Ref*J.Pref.Scale);
        W=Size.X/Scale; H=Size.Y/Scale;
    }
    FPaintGeometry At(double X,double Y,double A,double B,double R=1.) const
    {
        return G.ToPaintGeometry(V(A,B),FSlateLayoutTransform(float(Scale*R),V(X*Scale,Y*Scale)));
    }
    void Box(double X,double Y,double A,double B,FLinearColor C,const FSlateBrush* Brush=nullptr)
    {
        if (A>0. && B>0. && C.A>0.f)
            FSlateDrawElement::MakeBox(Out,L,At(X,Y,A,B),Brush?Brush:White,ESlateDrawEffect::None,C);
    }
    void Type(const FString& Original,double X,double Y,double A,double B,int32 Points,FLinearColor C,bool bBrush=false,int Justify=0,bool Literal=false)
    {
        const FString S=Literal?Original:RubyLex::Text(Original);
        if (S.IsEmpty() || A<1. || B<1. || C.A<=0.f) return;
        const FSlateFontInfo Face=bBrush && !(Literal?J.Pref.bEnglishSubs:RubyLex::English())?FRubyTypography::Brush(Points):FRubyTypography::Text(Points);
        const auto Ext=RubyGlyphRun::Measure(S,Face);
        const double TW=std::max(1.,double(Ext.X)),TH=std::max(1.,double(Ext.Y));
        const double Fit=std::min({1.,(A-1.)/(TW+2.),(B-1.)/(TH+1.)});
        const double U=X+(Justify<0?0.:(A-TW*Fit)*(Justify==0?.5:1.));
        const double T=Y+.5*(B-TH*Fit);
        RubyGlyphRun::Draw(Out,L,At(U,T,TW,TH,Fit),S,Face,ESlateDrawEffect::None,C);
    }
    void Line(TArray<FVector2f> P,FLinearColor C,double Width=1.)
    {
        if (P.Num()<2) return;
        for (auto& Point:P) Point*=float(Scale);
        FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,C,true,float(Scale*Width));
    }
    void Ring(FVector2f P,double R,FLinearColor C,double Width=1.,int32 N=80)
    {
        TArray<FVector2f> Verts;
        Verts.Reserve(N+1);
        for (int32 I=0;I<=N;++I) Verts.Add(P+Angle(2.*UE_DOUBLE_PI*I/N)*float(R));
        Line(MoveTemp(Verts),C,Width);
    }
    void Gem(FVector2f P,double R,FLinearColor C)
    {
        const auto X=V(R,0.),Y=V(0.,R);
        Line({P-X,P-Y,P+X,P+Y,P-X},C,2.);
    }
    void RoundMap(const FSlateBrush& Chart,FVector2f Origin,double Radius)
    {
        if (!Chart.GetResourceObject()) return;
        const auto& Pose=J.Nav.State();
        const auto PX=Pose.At;
        const float Zoom=J.bInside?2.75f:1.36f;
        const auto Centre=V((PX.X+736.)/1472.,(PX.Z+672.)/1440.);
        const auto Start=G.GetAccumulatedRenderTransform();
        auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(Chart);
        constexpr int32 N=96;
        TArray<FSlateVertex> Verts;
        TArray<SlateIndex> Indices;
        Verts.Reserve(N+1);Indices.Reserve(3*N);
        auto Add=[&](FVector2f D)
        {
            const auto UV=Centre+V(D.X/(1472.*Zoom),D.Y/(1440.*Zoom));
            Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Start,(Origin+D)*float(Scale),UV,FColor::White));
        };
        Add(V(0.,0.));
        for (int32 I=0;I<N;++I)
        {
            Add(Angle(2.*UE_DOUBLE_PI*I/N)*float(Radius));
            Indices.Add(0);Indices.Add(SlateIndex(1+I));Indices.Add(SlateIndex(1+(I+1)%N));
        }
        Ring(Origin,Radius+2.5,Colour(0x172e2b,.91f),11.);
        ++L;
        FSlateDrawElement::MakeCustomVerts(Out,L,Handle,Verts,Indices,nullptr,0,0);
        ++L;
        Ring(Origin,Radius,Tea,1.8);
        Ring(Origin,Radius+5.,Colour(0xd7b379,.7f),.9);
        for (int I=0;I<32;++I)
        {
            const auto Dir=Angle(2.*UE_DOUBLE_PI*I/32.);
            Line({Origin+Dir*float(Radius+1.),Origin+Dir*float(Radius+(I%8?3.:6.))},Tea,.95);
        }
        const auto Local=[&](HonglouWalk::Point P){return V((P.X-PX.X)*Zoom,(P.Z-PX.Z)*Zoom);};
        for (int32 I=0;I<J.PlaceCount;++I)
        {
            const auto& Q=J.Sites[I];
            if ((!Q.bFast && J.Pin!=I) || Q.Point.Level!=PX.Level) continue;
            const auto D=Local(Q.Point);
            if (D.Size()>Radius-8.) continue;
            Gem(Origin+D,6.,Ivory);
            Gem(Origin+D,4.5,J.Pin==I?Seal:(J.Know(I)?Jade:Colour(0x986534)));
        }
        if (J.Pin>=J.PlaceCount && J.Sites.IsValidIndex(J.Pin))
        {
            const auto D=Local(J.Sites[J.Pin].Point);
            if (D.Size()<Radius-8.) {Gem(Origin+D,6.,Ivory);Gem(Origin+D,4.,Seal);}
        }
        if (J.Nav.HasRoute() && J.Pref.bGuide)
        {
            TArray<FVector2f> Curve;
            Curve.Add(Origin);
            const auto& Route=J.Nav.Waypoints();
            for (size_t I=J.Nav.Cursor();I<Route.size();++I)
            {
                const auto D=Local(Route[I]);
                if (D.Size()>Radius-4.)
                {
                    const auto Last=Curve.Last()-Origin;
                    const auto Direction=(D-Last).GetSafeNormal();
                    const double Dot=FVector2f::DotProduct(Last,Direction);
                    const double Delta=FMath::Square(Radius-4.)-Last.SizeSquared()+Dot*Dot;
                    Curve.Add(Origin+Last+Direction*float(std::sqrt(std::max(0.,Delta))-Dot));
                    break;
                }
                Curve.Add(Origin+D);
            }
            Line(Curve,Ivory,5.);
            ++L; Line(Curve,Seal,2.9);Gem(Curve.Last(),4.4,Seal);
        }
        ++L;
        const auto F=V(-std::sin(Pose.Yaw),-std::cos(Pose.Yaw));
        const auto Right=V(-F.Y,F.X);
        const auto Tip=Origin+F*13.f,Base=Origin-F*8.5f;
        const TArray<FVector2f> Needles={Tip,Base+Right*7.5f,Origin-F*4.f,Base-Right*7.5f,Tip};
        Line(Needles,Ivory,6.);
        ++L;Line(Needles,Jade,3.8);
        Box(Origin.X-12.,Origin.Y-Radius-16.,24.,26.,Seal);
        ++L;Type(TEXT("北"),Origin.X-11.,Origin.Y-Radius-15.,22.,24.,16,Ivory,true);
    }


    void Panel(double X,double Y,double A,double B,float Alpha=.75f)
    {
        Box(X,Y,A,B,Colour(0x0e2524,Alpha));
        Box(X+3.,Y+1.,A-6.,1.1,Colour(0xd8b880,Alpha));
        ++L;
    }
    void Splash()
    {
        const bool Error=J.Mode==FRubyJourney::EMode::Failure;
        const auto Progress=J.Stage<6?J.Stage*.067:(.405+.595*J.PC.Land->Progress());
        Box(0.,0.,W,H,Colour(0x102626));
        const double X=W*.5,Y=H*.46;
        for (int32 I=0;I<8;++I)
            Ring(V(X,Y),H*(.305+.015*I),Colour(0xc5be91,.02f+.008f*I),.88);
        ++L;
        Type(TEXT("紅 樓 入 夢"),X-365.,Y-88.,730.,131.,75,Ivory,true);
        Box(X-18.,Y-120.,36.,35.,Seal);
        ++L;
        Type(TEXT("夢"),X-17.,Y-120.,34.,34.,20,Ivory,true);
        Type(TEXT("程甲本　　壹百貳拾回"),X-265.,Y+54.,530.,43.,20,Tea);
        if (Error)
        {
            Type(J.Failure,X-540.,Y+180.,1080.,54.,20,Ivory);
            Type(TEXT("按 Esc 離開"),X-230.,Y+251.,460.,35.,17,Tea);
        }
        else
        {
            const double X0=X-262.,Y0=H-119.;
            Box(X0,Y0,524.,1.5,Colour(0xe8d6b8,.25f));
            Box(X0,Y0,524.*Progress,1.5,Tea);
            Gem(V(X0+524.*Progress,Y0+.75),4.,Tea);
            Type(Steps[FMath::Clamp(J.Stage,0,6)],X0,Y0-51.,372.,41.,21,Ivory,true,-1);
            Type(FString::Printf(TEXT("%d %%"),int32(FMath::FloorToInt(100.*Progress))),X+132.,Y0-46.,130.,35.,15,Tea,false,1);
        }
    }
    void Examine()
    {
        const auto Ratio=std::tan(FMath::DegreesToRadians(J.Pref.Fov*.5))/std::tan(FMath::DegreesToRadians(J.Lens*.5));
        const double X=.5*W-368.,Y=H-121.;
        Panel(X,Y,736.,86.);
        Type(J.Place(),X+17.,Y+5.,268.,39.,23,Ivory,true,-1);
        Type((RubyLex::English()?FString::Printf(TEXT("Zoom %.1fx    Scroll to adjust    F12 Photo"),Ratio):FString::Printf(TEXT("細看　%.1f 倍　　滾輪調整　　F12 留景"),Ratio)),X+295.,Y+8.,423.,34.,16,Tea,false,1);
        FString Detail=TEXT("鬆開按鍵回到原視角，按 J 對照附近的原文。");
        if (J.Room>=J.PlaceCount && J.Literature.IsValid())
        {
            const auto& Rooms=J.Literature->GetArrayField(TEXT("roominfo"));
            const auto& Item=Rooms[J.Room-J.PlaceCount]->AsArray();
            if (Item.Num()>3 && !Item[3]->AsArray().IsEmpty())
            {
                const auto& Elements=Item[3]->AsArray();
                Detail=TEXT("室內陳設　");
                for (int32 I=0;I<FMath::Min(5,Elements.Num());++I)
                {
                    if (I>0) Detail+=TEXT("、");
                    Detail+=Elements[I]->AsString();
                }
                Detail+=Elements.Num()>5?TEXT("等　　J 原文"):TEXT("　　J 原文");
            }
        }
        Type(Detail,X+17.,Y+43.,702.,34.,16,Ivory,false,-1);
    }

    void Trail()
    {
        if (!J.Pref.bGuide || !J.Nav.HasRoute()) return;
        const auto& Path=J.Nav.Waypoints();
        const auto Pose=J.Nav.State();
        auto Prev=Pose.At;
        int32 DW=0,DH=0;
        J.PC.GetViewportSize(DW,DH);
        if (DW<1 || DH<1) return;
        double Distance=0.,Step=1.25;
        for (size_t I=J.Nav.Cursor();I<Path.size() && Distance<10.;++I)
        {
            const auto& Q=Path[I];
            if (Q.Level!=Prev.Level || J.PC.Doors->Occluder(Prev,Q)>=0) break;
            const double A=Q.X-Prev.X,B=Q.Z-Prev.Z;
            const double Len=std::hypot(A,B);
            if (Len>.001)
            {
                for (;Step<=Len;Step+=1.45)
                {
                    const double D=Distance+Step;
                    if (D>10.) return;
                    const double T=Step/Len;
                    HonglouWalk::Point Dot{Prev.X+A*T,Prev.Z+B*T,Prev.Level};
                    if (!J.Nav.Walkable(Dot) || !J.Nav.Visible(Pose.At,Dot) || J.PC.Doors->Occluder(Pose.At,Dot)>=0) return;
                    const FVector Position(-100.*Dot.Z,100.*Dot.X,100.*J.Nav.Height(Dot)+7.);
                    FVector2D Pixel;
                    if (J.PC.ProjectWorldLocationToScreen(Position,Pixel,true))
                    {
                        const auto P=V(Pixel.X*W/DW,Pixel.Y*H/DH);
                        if (P.X<0. || P.X>W || P.Y<0. || P.Y>H-40.) continue;
                        if (J.Company && J.Company->bVisible)
                        {
                            const auto& Player=*J.Company;
                            const double X=(P.X-W*.5)/H-Player.ScreenX;
                            const double Y=P.Y/H-Player.ScreenY;
                            if (FMath::Abs(X)<Player.Body*.242 && FMath::Abs(Y)<Player.Body*.56)continue;
                        }
                        const float R=float(std::clamp(20./D,3.3,9.1));
                        const float Op=float(std::clamp((10.-D)*.27,.13,.74));
                        FVector2D Tip;
                        if(!J.PC.ProjectWorldLocationToScreen(Position+FVector(-B*24./Len,A*24./Len,0.),Tip,true))continue;
                        const auto F=(V(Tip.X*W/DW,Tip.Y*H/DH)-P).GetSafeNormal();
                        const auto Along=F*(.52f*R),Wing=V(-F.Y,F.X)*R;
                        Line({P-Along+Wing,P+Along,P-Along-Wing},Colour(0x263c32,.85f*Op),3.2);
                        Line({P-Along+Wing,P+Along,P-Along-Wing},Colour(0xffedb2,Op),1.7);
                    }
                }
                Distance+=Len;
                Step-=Len;
            }
            Prev=Q;
        }
    }
    void Guide(double X,double Y,double A)
    {
        if (!J.Pref.bGuide) return;
        const bool bDirect=J.Tale.Active() && !J.Tale.Phase && !J.Tale.bNear && !J.Nav.HasRoute();
        if(!J.Nav.HasRoute() && !bDirect)return;
        Panel(X,Y,A,76.,.8f);
        const auto& Pose=J.Nav.State();
        const auto& Path=J.Nav.Waypoints();
        if (bDirect || J.Nav.Cursor()<Path.size())
        {
            const auto& N=bDirect ? J.Sites[J.Tale.Beat().Site].Point : Path[J.Nav.Cursor()];
            const double Rad=std::atan2(N.X-Pose.At.X,Pose.At.Z-N.Z)+Pose.Yaw;
            const auto F=Angle(Rad-UE_DOUBLE_PI/2.);
            const auto R=V(-F.Y,F.X);
            const auto C=V(X+38.,Y+38.);
            Ring(C,22.,Colour(0xd3ba88,.65f),1.,40);
            Line({C-F*10.f,C+F*12.f},Ivory,2.);
            Line({C+R*7.f+F*4.f,C+F*12.f,C-R*7.f+F*4.f},Tea,3.1);
        }
        const double D=bDirect?J.Tale.Away:J.Nav.Remaining();
        const FString Range=D>=1000.?(RubyLex::English()?FString::Printf(TEXT("%.2f km"),D*.001):FString::Printf(TEXT("%.2f 公里"),D*.001)):(RubyLex::English()?FString::Printf(TEXT("%.0f m"),D):FString::Printf(TEXT("%.0f 米"),D));
        Type(J.Label(bDirect?J.Tale.Beat().Site:J.Nav.Target().Id),X+73.,Y+6.,A-187.,36.,22,Ivory,true,-1);
        Type(Range,X+A-110.,Y+8.,95.,33.,16,Tea,false,1);
        const FString Prefix=bDirect?TEXT("方位　F 找路"):J.Nav.Following()?TEXT("循路中　F 停步"):TEXT("F 循路漫遊");
        FString Remark=bDirect?FString(TEXT("M 查路線")):J.TourName;
        if (const auto Transfer=J.Nav.NextPortal();Transfer && Transfer->Distance<10.)
            Remark=Transfer->To.Level>Transfer->From.Level?TEXT("前方上樓"):TEXT("前方下樓");
        Type(Prefix+TEXT("　")+Remark,X+73.,Y+42.,A-88.,26.,15,Tea,false,-1);
    }
    void Walk(const FSlateBrush& Chart)
    {
        if (!J.Pref.bHud) return;
        if (J.bZoom) {Examine();return;}
        Trail();
        const bool bMini=J.Pref.bMinimap && Chart.GetResourceObject();
        if (bMini) RoundMap(Chart,V(120.,123.),78.);
        const double X=bMini?222.:39.;
        const FString Name=J.Place();
        const double Width=std::clamp(double(Name.Len())*32.+28.,190.,316.);
        Panel(X,46.,Width,79.);
        Type(Name,X+14.,50.,Width-28.,39.,24,Ivory,true,-1);
        FString Notes=FString(TimeNames[J.Pref.Hour])+TEXT("　")+Weather[J.Pref.Climate];
        if (J.bInside) Notes+=J.Nav.State().At.Level?TEXT("　樓上"):TEXT("　地面");
        Type(Notes,X+15.,88.,Width-30.,30.,15,Tea,false,-1);
        const double Edge=W-335.;
        Panel(Edge,46.,299.,46.);
        Type(TEXT("M  輿圖　　 J  原文　　 Esc  選單"),Edge+12.,50.,275.,37.,16,Ivory);
        const double Free=Edge-X-Width-44.;
        const double Span=std::clamp(Free,301.,462.);
        Guide(Free>=Span?FMath::Clamp(W*.5-Span*.5,X+Width+18.,Edge-Span-18.):Edge-10.,
            Free>=Span?46.:111.,Free>=Span?Span:309.);
        if(J.Tale.Active())
        {
            const auto& D=J.Tale;
            const auto& B=D.Beat();
            const double Top=Free>=Span?109.:213.;
            Panel(Edge,Top,299.,129.,.86f);
            Type(D.CurrentTitle(),Edge+13.,Top+5.,274.,41.,19,Tea,true,-1);
            const bool bOther=J.Nav.HasRoute() && J.Nav.Target().Id!=B.Site;
            const bool bRoad=J.Nav.HasRoute() && !bOther;
            FString Line=J.Label(B.Site);
            if(!D.bNear && !D.Phase)
            {
                const int32 Delta=J.Sites[B.Site].Point.Level-J.Nav.State().At.Level;
                if (Delta)Line+=Delta>0?TEXT("　樓上"):TEXT("　樓下");
                else if(!bOther)
                {
                    const double Range=bRoad?J.Nav.Remaining():D.Away;
                    if(!bRoad)Line+=TEXT("　直距");
                    Line+=Range>=1000.?(RubyLex::English()?FString::Printf(TEXT("  %.2f km"),Range*.001):FString::Printf(TEXT("　%.2f 公里"),Range*.001)):(RubyLex::English()?FString::Printf(TEXT("  %.0f m"),Range):FString::Printf(TEXT("　%.0f 米"),Range));
                }
            }
            Type(Line,Edge+13.,Top+49.,272.,31.,15,Ivory,false,-1);
            const FString Note=D.Phase==2?FString(TEXT("K　合卷")):D.Phase?FString(TEXT("K　續讀")):
                (D.bNear?FString(TEXT("E　"))+D.ActionName() :FString(bOther?TEXT("K　回到劇情指引"):J.Nav.Following()?TEXT("F 停步　K 劇情指引"):TEXT("F 循路　K 劇情指引")));
            Type(Note,Edge+13.,Top+84.,272.,33.,15,Tea,false,-1);
        }
        const bool bAct=J.Tale.Active() && J.Tale.bNear && !J.Tale.Phase;
        const FString Prompt=bAct ? FString() : J.PC.Doors->Prompt();
        if (!Prompt.IsEmpty())
        {
            const double A=std::clamp(Prompt.Len()*25.+104.,184.,492.);
            const double U=W*.5-A*.5,T=J.Company && J.Company->bVisible?H*.825:H*.63;
            Panel(U,T,A,52.,.82f);
            Box(U+13.,T+9.,34.,34.,Seal);
            ++L;
            Type(TEXT("E"),U+14.,T+9.,32.,32.,17,Ivory);
            Type(Prompt,U+58.,T+5.,A-72.,42.,19,Ivory,true);
        }
        if (J.BannerTime>0.)
        {
            const float A=float(std::clamp(std::min(J.BannerTime,3.65-J.BannerTime)*2.55,0.,1.));
            Type(J.Caption,W*.5-273.+1.,162.,546.,35.,17,Colour(0x172923,.84f*A));
            Type(J.Caption,W*.5-273.,160.,546.,35.,17,Colour(0xffe8bd,A));
            Type(J.Banner,W*.5-270.+2.,191.,540.,68.,37,Colour(0x102e26,.85f*A),true);
            Type(J.Banner,W*.5-270.,189.,540.,68.,37,Colour(0xfff8e3,A),true);
        }
        if (J.bStats)
        {
            const FString Stats=(RubyLex::English()?FString::Printf(TEXT("%.1f FPS    %d / %d areas   %.2f km    Waypoints %d / %d"),
                J.Fps,J.PC.Land->LoadedSectors(),J.PC.Land->TargetSectors(),J.Nav.State().DistanceKm,J.Unlocks,J.NumFast):FString::Printf(TEXT("%.1f FPS　%d / %d 區　%.2f 公里　驛點 %d / %d"),
                J.Fps,J.PC.Land->LoadedSectors(),J.PC.Land->TargetSectors(),J.Nav.State().DistanceKm,J.Unlocks,J.NumFast));
            Panel(28.,H-61.,476.,34.);
            Type(Stats,36.,H-60.,460.,32.,14,Ivory);
        }
    }
    void Audition()
    {
        if(!J.Company)return;
        const double Ref=std::min(W/1480.,H/920.);
        const double A=W-795.*Ref;
        const double U=A*.5;
        const auto* Flm=J.Company->Screen();
        const auto& D=J.Tale;
        Box(0.,0.,W,H,Colour(0x071713,.91f));
        ++L;
        const double Height=std::min(.716*H,A*1.16);
        const double Width=Height*.75;
        const double Left=U-Width*.5,Top=(H-Height)*.414;
        Box(Left-7.,Top-7.,Width+14.,Height+14.,Colour(0xc8aa72,.69f));
        Box(Left-5.,Top-5.,Width+10.,Height+10.,Colour(0x0c211d));
        ++L;
        if(Flm)Box(Left,Top,Width,Height,FLinearColor::White,Flm);
        else Type(J.Company->bError?TEXT("未能載入，按 R 重試"):TEXT("開鏡"),Left,Top,Width,Height,22,Tea,true);
        ++L;
        const FString Lead=D.Players[D.Select].Name+TEXT("　·　")+
            (J.Company->bPaused?FString(TEXT("已暫停")):D.Players[D.Select].Byname);
        Type(Lead,Left,Top+Height+13.,Width,43.,23,Ivory,true);
    }
    void Interlude()
    {
        if(!J.Company || !J.Tale.Active())return;
        const auto& B=J.Tale.Beat();
        const auto* Flm=J.Company->Screen();
        const double Width=FMath::Min(W,H*16./9.);
        const double Height=Width*9./16.;
        const double X=.5*(W-Width),Y=.5*(H-Height);
        Box(0.,0.,W,H,Colour(0x060d0c));
        ++L;
        if(Flm)Box(X,Y,Width,Height,FLinearColor::White,Flm);
        else Type(TEXT("展卷　　")+B.Title,X,Y,Width,Height,24,Tea,true);
        ++L;
        const double H0=FMath::Clamp(H*.109,70.,136.);
        const double Bar=FMath::Clamp(H*.076,56.,99.);
        Box(0.,0.,W,Bar,Colour(0x080f0d,.83f));
        Box(0.,H-H0,W,H0,Colour(0x080f0d,.87f));
        ++L;
        const FString Heading=(RubyLex::English()?FString::Printf(TEXT("Ch. %d · %s    %s"),B.Ch,*B.Title,
            J.bBranch?TEXT("心語"):*J.Label(B.Site)):FString::Printf(TEXT("第 %d 回　·　%s　　%s"),B.Ch,*B.Title,
            J.bBranch?TEXT("心語"):*J.Label(B.Site)));
        Type(Heading,30.,8.,W*.466-32.,Bar-16.,21,Tea,true,-1);
        FString Help=J.Company->bPaused?TEXT("空白鍵續播"):TEXT("空白鍵暫停");
        Help+=TEXT("　R 重看　Enter 略過");
        if(J.bChapterPlay)Help+=TEXT("　C 停止連播");
        else if(J.HasNextFilm())Help+=TEXT("　C 連播本回");
        Help+=J.Pref.bEnglish?
            (J.Pref.bEnglishSubs?TEXT("   U EN"):TEXT("   U ZH")):
            (J.Pref.bEnglishSubs?TEXT("　U 英字"):TEXT("　U 中字"));
        Help+=J.Pref.bEnglish?
            (J.Pref.bEnglishSpeech?TEXT("   I EN"):TEXT("   I ZH")):
            (J.Pref.bEnglishSpeech?TEXT("　I 英配"):TEXT("　I 中配"));
        Type(Help,W*.473,8.,W*.527-30.,Bar-16.,16,J.bChapterPlay?Tea:Ivory,false,1);
        const auto Word=J.Lyric();
        if (!Word.IsEmpty())
        {
            Type(J.FilmWho(),W*.042,H-H0+6.,W*.148,H0-16.,19,Tea,true,0,true);
            if(J.Pref.bEnglishSubs && Word.Len()>53)
            {
                TArray<FString> Phrases;
                int32 Points=22;
                RubyLex::Split(Word,W*.765,2,Points,Phrases);
                const double LineHeight=(H0-14.)/FMath::Max(1,Phrases.Num());
                for(int32 N=0;N<Phrases.Num();++N)
                    Type(Phrases[N],W*.195,H-H0+5.+LineHeight*N,W*.765,LineHeight,Points,Ivory,false,-1,true);
            }
            else Type(Word,W*.195,H-H0+7.,W*.765,H0-18.,24,Ivory,false,-1,true);
        }
        if(J.Company->bPaused)
        {
            Panel(W*.5-94.,H*.5-36.,188.,72.,.89f);
            Type(TEXT("暫　停"),W*.5-92.,H*.5-34.,184.,68.,26,Tea,true);
        }
        const double Progress=J.Company->Fraction();
        Box(0.,H-4.,W*Progress,4.,Tea);
    }
    void Note()
    {
        if (J.ToastTime<=0. || J.Toast.IsEmpty()) return;
        const double A=std::clamp(22.*J.Toast.Len()+54.,184.,804.);
        const double Offset=J.bStats && W<1550.?135.:92.;
        Panel(.5*(W-A),H-Offset,A,47.,.82f);
        Type(J.Toast,.5*(W-A)+13.,H-Offset+4.,A-26.,39.,17,Ivory);
    }
};

class SInkOverlay final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SInkOverlay) {}
        SLATE_ARGUMENT(TWeakPtr<FRubyJourney>,Owner)
    SLATE_END_ARGS()
    void Construct(const FArguments& In)
    {
        Model=In._Owner;
        SetVisibility(EVisibility::HitTestInvisible);
        SetClipping(EWidgetClipping::ClipToBoundsAlways);
        ForceVolatile(true);
        if (FPackageName::DoesPackageExist(TEXT("/Game/Honglou/Atlas/T_RubyMap")))
        {
            Texture.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Honglou/Atlas/T_RubyMap.T_RubyMap")));
            Chart.SetResourceObject(Texture.Get());
            Chart.DrawAs=ESlateBrushDrawType::Image;
            Chart.ImageSize=FVector2f(1472.f,1440.f);
        }
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(1280.,720.);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle&,bool) const override
    {
        using EMode=FRubyJourney::EMode;
        const auto S=Model.Pin();
        if (!S || S->bShutdown) return Layer;
        FCanvas P(G,Out,Layer,*S);
        if (S->Mode==EMode::Film) P.Interlude();
        else if (S->DramaUI() && S->Tale.Sheet==FRubyTale::ESheet::Cast)P.Audition();
        else if (S->Mode==EMode::Loading || S->Mode==EMode::Failure) P.Splash();
        else
        {
            if (S->Mode==EMode::Walk) P.Walk(Chart);
            if (S->Mode==EMode::Photo || (S->Mode==EMode::Walk && S->Pref.bHud && !S->bZoom)) P.Note();
        }
        return P.L;
    }
private:
    TWeakPtr<FRubyJourney> Model;
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Chart;
};
}

TSharedRef<SWidget> FRubyJourney::MakeOverlay()
{
    return SNew(RubyPaper::SInkOverlay).Owner(TWeakPtr<FRubyJourney>(AsShared()));
}

