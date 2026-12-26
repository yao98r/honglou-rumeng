// Included in RubyMenu::FPage. The text and hit boxes share the painter's coordinate system.
using EC=FRubyTale::ECmd;
using ES=FRubyTale::ESheet;
static FCommand Cmd(EC Op,int32 Value=0) {return {EOp::Drama,int32(Op),Value};}
static FString Single(FString T)
{
    T.ReplaceInline(TEXT("\r"),TEXT(""));
    T.ReplaceInline(TEXT("\n"),TEXT("　"));
    return T;
}
void Lines(FBoxArea R,const FString& Text,int32 MaxSize,int32 MaxLines,FLinearColor Color,bool bCaption=false)
{
    const FString Phrase=Single(bCaption?Text:RubyLex::Text(Text));
    if(Phrase.IsEmpty()) return;
    if(bCaption?S.Cabinet->Settings.bEnglishSubs:RubyLex::English())
    {
        int32 Points=MaxSize;
        TArray<FString> Parts;
        RubyLex::Split(Phrase,R.W,MaxLines,Points,Parts);
        const double RowH=FMath::Min(R.H/FMath::Max(Parts.Num(),1),Points*1.86);
        for(int32 N=0;N<Parts.Num();++N)
            Left({R.X,R.Y+N*RowH,R.W,RowH},Parts[N],Points,Color);
        return;
    }
    // Count Unicode scalars so a rare character cannot be split between lines.
    int32 Units=0;
    for(TCHAR T:Phrase) if(T<0xdc00 || T>0xdfff) ++Units;
    const int32 Size=FMath::Clamp(FMath::FloorToInt(MaxLines*R.W/(1.42*(Units+1.))),13,MaxSize);
    int32 Columns=FMath::Max(1,FMath::FloorToInt(R.W/(Size*1.39)));
    Columns=FMath::Max(Columns,(Units+MaxLines-1)/MaxLines);
    int32 LinesNeeded=FMath::Clamp((Units+Columns-1)/Columns,1,MaxLines);
    const double H=FMath::Min(R.H/LinesNeeded,Size*1.95);
    int32 First=0;
    for (int32 Row=0;Row<LinesNeeded && First<Phrase.Len();++Row)
    {
        int32 End=First;
        for(int32 J=0;End<Phrase.Len() && J<Columns;++J)
        {
            const TCHAR C=Phrase[End++];
            if(C>=0xd800 && C<=0xdbff && End<Phrase.Len())++End;
        }
        if (Row+1==LinesNeeded) End=Phrase.Len();
        else if(End<Phrase.Len() && FCString::Strchr(TEXT("」，。！？、』）》」：；"),Phrase[End])) ++End;
        else if(End>First+1 && FCString::Strchr(TEXT("「『（《"),Phrase[End-1])) --End;
        Left({R.X,R.Y+H*Row,R.W,H},Phrase.Mid(First,End-First),Size,Color);
        First=End;
    }
}
void HalfHeader(FBoxArea R,const FString& Name,const FString& Note)
{
    PaperCard(R);
    Seal({R.X+35,R.Y+30,48,48});
    Left({R.X+102,R.Y+16,R.W-281,73},Name,32,Pine,true);
    Button({R.Right()-151,R.Y+30,116,45},TEXT("返回　Esc"),{EOp::Back},0,true,15);
    Left({R.X+40.,R.Y+79.,R.W-80,33},Note,15,Muted);
    P.Rule(R.X+36,R.Y+122,R.W-72);
}
void StoryFront(FRubyTale& D)
{
    Wash(true);
    const double X=268., Y=(P.H-920.)*.5;
    Seal({X-32,Y+61,64,64});
    P.Text({X-184,Y+146,368,96},TEXT("劇情模式"),45,Light,true);
    P.Text({X-183,Y+249,366,45},TEXT("程甲本　·　全一百二十回"),18,Honey);
    P.Rule(X-166,Y+318,332,Gold);
    int32 I=0;
    auto Option=[&](const FString& Name,EC Op,int32 V=0)
    {
        Mast(X,Y+345+I*65.,62.,Name,Cmd(Op,V),I==0);++I;
    };
    if(D.Latest>=0) Option(TEXT("接續前緣"),EC::Continue,D.Latest);
    Option(TEXT("從木石前盟開始"),EC::New,0);
    Option(TEXT("情榜選角"),EC::Cast);
    Option(TEXT("章回目錄"),EC::Chapters);
    Option(TEXT("回到卷首"),EC::Home);
    P.Rule(X-166,Y+698,332,Gold);
    if (D.Latest>=0)
    {
        const auto& B=D.Recent[D.Latest];
        P.Text({X-187,Y+717,374,36},D.TrackName(D.Latest)+TEXT("　·　")+B.Date,15,Honey);
        P.Text({X-205,Y+756,410,43},B.Name,17,Leaf);
    }
    else
    {
        P.Text({X-196,Y+717,392,39},TEXT("隨全書行走，或循一人見聞。"),17,Leaf);
        P.Text({X-196,Y+761,392,40},TEXT("各條路線皆可分開存卷。"),17,Leaf);
    }
    if(!D.Notice.IsEmpty())P.Text({X-221,Y+816,442,44},D.Notice,15,Honey);
    RightBadge({P.W-200,34,160,46},TEXT("返回　Esc"),{EOp::Back});
}
void FigureKeys(const FRubyTale& D)
{
    const double Right=P.W-795.;
    const double X=.5*Right-204.;
    RightBadge({X,P.H-91,197,47},TEXT("暫停／續播　V"),Cmd(EC::Zoom));
    RightBadge({X+206,P.H-91,184,47},TEXT("重看試鏡　R"),Cmd(EC::Rotate));
}
void Selection(FRubyTale& D)
{
    const FBoxArea R{P.W-758.,(P.H-848.)*.5,720.,848.};
    const auto& A=D.Players[D.Select];
    const double X=R.X+41.,Y=R.Y,W=R.W-82.;
    HalfHeader(R,TEXT("情榜"),TEXT("正冊十二釵　·　寶玉與四位重要人物　　　左右鍵換人"));
    for(int32 I=1;I<=17;++I)
    {
        const bool Lead=I<=12;
        const double Pad=Lead?5.:7.,BW=Lead?102.:121.;
        const int32 Col=Lead?(I-1)%6:I-13;
        const double Top=Lead?Y+142.+((I-1)/6)*60.:Y+275.;
        Button({X+Col*(BW+Pad),Top,BW,53.},D.Players[I].Name,Cmd(EC::Select,I),I==D.Select?2:0,true,18,true);
    }
    P.Rule(X,Y+350,W,Brass);
    Left({X,Y+364,253,74},A.Name,38,Pine,true);
    Left({X+255.,Y+386,182,44},A.Byname,20,Red,true);
    P.Text({R.Right()-236.,Y+387,192,40},A.Token,16,Muted,false,EJustify::Right);
    const int32 First=D.Beats[D.Tracks[D.Select][0]].Ch;
    Left({X,Y+441,W-224.,36},(RubyLex::English()?FString::Printf(TEXT("Chapter %d onward · %d scenes"),First,D.Tracks[D.Select].Num()):FString::Printf(TEXT("自第 %d 回起　·　可親歷 %d 場"),First,D.Tracks[D.Select].Num())),17,Muted);
    const bool EnglishCaption=S.Cabinet->Settings.bEnglishSubs;
    Left({X+W-222.,Y+441.,222.,36.},EnglishCaption?TEXT("U  ·  English"):TEXT("U  ·  繁體中文"),16,Muted);
    Lines({X,Y+491,W,144.},D.CastCaption(EnglishCaption),21,4,Ink,true);
    const auto& H=D.Recent[D.Select];
    P.Rule(X,Y+650,W,Brass);
    Left({X,Y+668,W,39.},H.Slot>=0?H.Name:FString(TEXT("只走此人在場的段落，另有存卷。")),17,Muted);
    Button({X,Y+732.,W*.5-7.,64.},TEXT("從初見開始"),Cmd(EC::New,D.Select),H.Slot<0?2:1,true,21,true);
    Button({X+W*.5+7.,Y+732.,W*.5-7.,64.},TEXT("續此人前緣"),Cmd(EC::Continue,D.Select),2,H.Slot>=0,21,true);
    FigureKeys(D);
}
void ChapterList(FRubyTale& D)
{
    Veil(.57f);
    const auto R=Center(1390.,848.);
    Frame(R,TEXT("章回目錄"),TEXT("依程甲本順序　·　左右鍵換頁　·　選定後從該回第一場開始"));
    const int32 Offset=(D.Pick-1)/10*10;
    for(int32 I=0;I<10;++I)
    {
        const auto& B=D.Chapters[Offset+I];
        const int32 Number=B.Number;
        const double X=R.X+39.,Y=R.Y+120+I*61.;
        const FBoxArea Row{X,Y,782.,56.};
        const FCommand SelectChapter=Cmd(EC::Preview,Number);
        const bool Sel=Number==D.Pick;
        if(Sel||Hot==SelectChapter)P.Fill(Row,Sel?Pine:Colour(0xdac59a,.53f));
        if(RubyLex::English())
        {
            P.Text({X+8.,Y+4.,54.,48.},FString::FromInt(Number),19,Sel?Honey:Red);
            FString Top,Bottom;
            if(B.Title.Split(TEXT(" · "),&Top,&Bottom))
            {
                Left({X+71.,Y+2.,692.,26.},Top,15,Sel?Light:Ink);
                Left({X+71.,Y+28.,692.,26.},Bottom,15,Sel?Light:Ink);
            }
            else Lines({X+71.,Y+3.,692.,51.},B.Title,15,2,Sel?Light:Ink);
        }
        else Left(Row.Inset(17,3),B.Title,19,Sel?Light:Ink,false);
        Link(Row,SelectChapter);
    }
    const auto& A=D.Selected();
    const double X=R.X+861.,Y=R.Y+124.,W=R.W-908.;
    Left({X,Y,W,61},(RubyLex::English()?FString::Printf(TEXT("Chapter %d"),A.Number):FString::Printf(TEXT("第 %d 回"),A.Number)),31,Pine,true);
    P.Rule(X,Y+72,W);
    Lines({X,Y+103,W,247.},A.Lead,21,6,Ink);
    Left({X,Y+353,W,39},(RubyLex::English()?FString::Printf(TEXT("%d scenes · %s"),A.Count,*D.Beats[A.First].Title):FString::Printf(TEXT("共 %d 場　·　%s"),A.Count,*D.Beats[A.First].Title)),17,Muted);
    Button({X,Y+420,W,69},TEXT("由此回入夢"),Cmd(EC::New,0),2,true,24,true);
    Button({X,Y+507,W,54},TEXT("接續章回存卷"),Cmd(EC::Continue,0),1,D.Recent[0].Slot>=0,18);
    P.Rule(R.X+41,R.Y+736,R.W-82);
    Button({R.X+41,R.Y+763,180,49},TEXT("上一頁"),Cmd(EC::Page,-1),0,Offset>0);
    Button({R.X+644,R.Y+763,178,49},TEXT("下一頁"),Cmd(EC::Page,1),0,Offset<110);
    P.Text({R.X+238,R.Y+766,392,45},FString::Printf(TEXT("%d　／　12"),1+Offset/10),18,Muted);
}
void ConfirmTale(FRubyTale& D)
{
    Veil(.65f);
    auto R=Center(808,428);
    Frame(R,TEXT("重新開卷"),D.TrackName(D.PendingRoute));
    const double X=R.X+43,Y=R.Y+118;
    const auto& H=D.Recent[D.PendingRoute];
    Left({X,Y,720,46},TEXT("目前存卷　")+H.Name,20,Pine);
    Left({X,Y+55,720,40},TEXT("新進度將取代此路線的自動記錄。"),19,Red);
    Left({X,Y+103,720,40},TEXT("三個手動存卷、其他人物與閒逛進度均會保留。"),17,Muted);
    Button({X,Y+198,344,61},TEXT("保留原卷"),Cmd(EC::Cancel),1,true,19);
    Button({X+362,Y+198,356,61},TEXT("重新開始"),Cmd(EC::Confirm),2,true,19);
}

void ChapterPage(FRubyTale& D)
{
    const auto& B=D.Beat();
    const auto* Voice=D.Voice();
    const auto& Part=D.Part();
    const bool bReply=D.Phase!=0;
    const FBoxArea R{P.W-758.,(P.H-868.)*.5,720.,868.};
    const double X=R.X+38.,Y=R.Y,W=R.W-76.;
    const FString Spot=S.Host->PlaceLabel?S.Host->PlaceLabel(B.Site):B.Location;
    {
        const bool bNext=bReply && !D.Last();
        const auto& Goal=bNext?D.Beats[D.Tracks[D.Route][D.Step+1]]:B;
        const bool bHere=!bNext && D.bNear;
        const FString Target=S.Host->PlaceLabel?S.Host->PlaceLabel(Goal.Site):Goal.Location;
        const FString Stage=bNext?TEXT("下一場"):bReply?TEXT("終　章"):bHere?TEXT("已抵達"):TEXT("此行去處");
        const FString How=bNext?(Goal.Site==B.Site ? FString(TEXT("仍在此地　按 Enter 續往下一場")):FString(TEXT("按 Enter 續讀，再按 F 循路前往"))):
            bReply?FString(TEXT("按 Enter 合卷，或按 R 重看影片")):
            bHere?FString(TEXT("按 E 播放劇情，按 K 回園中環顧")):
            FString(TEXT("F 循路前往　K 自行走去　M 查輿圖"));
        const FBoxArea Q{38.,P.H-333.,FMath::Min(567.,P.W-846.),153.};
        P.Fill(Q,Colour(0x0b2521,.88f));
        P.Corner(Q.Inset(7.,7.),Gold,12.);
        Left({Q.X+26.,Q.Y+12.,137.,41.},Stage,18,Honey,true);
        Left({Q.X+167.,Q.Y+12.,Q.W-194.,41.},Target,20,Light,true);
        P.Rule(Q.X+26.,Q.Y+55.,Q.W-52.,Gold);
        const FString Instruction=bNext?Goal.Title:(!bReply && bHere?D.ActionName():B.Title);
        Left({Q.X+26.,Q.Y+62.,Q.W-52.,42.},Instruction,21,Light,true);
        Left({Q.X+26.,Q.Y+105.,Q.W-52.,34.},How,16,Honey);
    }
    PaperCard(R);
    Seal({X,Y+25,50,50});
    Left({X+74.,Y+18.,403,62.},B.Title,32,Pine,true);
    Button({R.Right()-156.,Y+31,120.,44.},TEXT("回到園中"),Cmd(EC::Walk),0,true,15);
    const FString Where=(RubyLex::English()?FString::Printf(TEXT("%s · Ch. %d   %d / %d     %s"),*D.TrackName(D.Route),B.Ch,B.Ordinal,Part.Count,*Spot):FString::Printf(TEXT("%s　·　第 %d 回　 %d / %d　　%s"),*D.TrackName(D.Route),B.Ch,B.Ordinal,Part.Count,*Spot));
    Left({X,Y+83,W,36},Where,15,Muted);
    P.Rule(X,Y+124,W);
    if (!bReply)
    {
        if (D.FirstInChapter())
        {
            Left({X,Y+134,W,40},Part.Title,18,Pine,true);
            Lines({X,Y+181,W,93},Part.Lead,16,3,Muted);
        }
        else
        {
            Left({X,Y+144,W,44},Part.Title,19,Pine,true);
        }
        const double Top=D.FirstInChapter()?Y+284:Y+214;
        Lines({X,Top,W,159},B.Setup,20,5,Ink);
        const double AY=D.FirstInChapter()?Y+456:Y+399;
        if (Voice)
        {
            Left({X,AY,97.,44.},TEXT("此刻"),19,Red,true);
            int32 Index=0;
            if (D.Route==0)
            {
                const double BW=FMath::Min(127.,(W-100.)/B.Roles.Num()-5.);
                for (const auto& V:B.Roles)
                {
                    Button({X+97+Index*(BW+5.),AY,BW,44},D.Players[V.Id].Name,Cmd(EC::Viewpoint,V.Id),D.Actor==V.Id?1:0,true,16,true);
                    ++Index;
                }
            }
            else Left({X+104,AY,421,44},D.Players[D.Actor].Name,21,Pine,true);
            Lines({X,AY+57.,W,116.},Voice->Want,18,4,Ink);
        }
        else
        {
            Left({X,AY,W,48},TEXT("說書人"),24,Red,true);
            Lines({X,AY+58,W,78},B.Cue,20,2,Ink);
        }
        if(!B.Limit.IsEmpty())Lines({X,Y+626,W,58},TEXT("借景　")+B.Limit,14,2,Muted);
        else if(!B.Note.IsEmpty())Lines({X,Y+626,W,58},B.Note,14,2,Muted);
        P.Rule(X,Y+694,W);
        if(D.bNear)
        {
            Button({X,Y+712,W,60.},TEXT("入戲　")+D.ActionName()+TEXT("　 E"),Cmd(EC::Act),2,true,21,true);
            Button({X,Y+787,200.,49.},TEXT("環顧四周"),Cmd(EC::Walk),1);
            Button({X+215,Y+787,202.,49.},TEXT("展開輿圖"),Cmd(EC::Route));
            if(D.HasPrelude())Button({X+432,Y+787,212.,49.},TEXT("木石前盟　原文"),Cmd(EC::Original),1);
            else Button({X+432,Y+787,212.,49.},TEXT("對照原文"),Cmd(EC::Original));
        }
        else
        {
            Button({X,Y+712,312.,60.},TEXT("循路步行　 F"),Cmd(EC::Guide),1,true,20,true);
            Button({X+328,Y+712,W-328,60.},TEXT("直接到場　 E"),Cmd(EC::Jump),2,true,20,true);
            Button({X,Y+787,201,49.},TEXT("自行走去　K"),Cmd(EC::Walk,1));
            Button({X+216,Y+787,199,49.},TEXT("輿圖　 M"),Cmd(EC::Route));
            Button({X+430,Y+787,214,49.},TEXT("對照原文"),Cmd(EC::Original));
        }
    }
    else
    {
        const FString Who=B.Speaker==TEXT("原文")?FString(TEXT("程甲本　·　原文")):TEXT("程甲本　·　")+B.Speaker;
        Left({X,Y+138,W,38},RubyLex::English()?TEXT("Adapted · ")+RubyLex::Name(B.Speaker):Who,17,Red,true);
        Lines({X,Y+185,W,151.},B.Quote,21,4,Ink);
        double Top=Y+345;
        if(Voice)
        {
            P.Rule(X,Top,W,Brass);
            Left({X,Top+14,W,39},D.Players[D.Actor].Name+TEXT("　·　改編心語"),18,Red,true);
            Lines({X,Top+60,W,111},Voice->Reply,18,4,Ink);
            Top=Y+530;
        }
        P.Rule(X,Top,W,Brass);
        Lines({X,Top+16,W,145},B.After,18,5,Ink);
        P.Rule(X,Y+694,W);
        const bool bEnd=D.Last();
        Button({X,Y+712,W,60},bEnd?FString(TEXT("合卷　 Enter")):FString(TEXT("續往下一場　 Enter")),Cmd(EC::Next),2,true,20,true);
        Button({X,Y+787,206.,49.},TEXT("重播影片　R"),Cmd(EC::Repeat),1);
        Button({X+218.,Y+787,206.,49.},TEXT("對照原文"),Cmd(EC::Original));
        Button({X+437.,Y+787,W-437.,49.},TEXT("存卷與設定"),Cmd(EC::Pause));
    }
    RightBadge({38.,32.,151.,46.},TEXT("暫歇　 Esc"),Cmd(EC::Pause));
    {
        const FString Steps=(RubyLex::English()?FString::Printf(TEXT("%s    |    Scene %d / %d"),*D.TrackName(D.Route),D.Step+1,D.Count()):FString::Printf(TEXT("%s　｜　第 %d / %d 場"),*D.TrackName(D.Route),D.Step+1,D.Count()));
        RightBadge({38.,P.H-87.,327.,47.},Steps,Cmd(EC::Pause));
    }
    if(!D.Notice.IsEmpty())
    {
        const FBoxArea Q{38.,P.H-163.,P.W-849.,55.};
        P.Fill(Q,Colour(0x071917,.9f));P.Text(Q.Inset(14,3),D.Notice,17,Honey);
    }
}
void LastPage(FRubyTale& D)
{
    const FBoxArea R{P.W-758.,(P.H-720.)*.5,720.,720.};
    const double X=R.X+40,Y=R.Y,W=R.W-80;
    HalfHeader(R,D.Route?TEXT("此人卷終"):TEXT("一百二十回終"),(RubyLex::English()?FString::Printf(TEXT("%s · Ends in Chapter %d"),*D.TrackName(D.Route),D.Beat().Ch):FString::Printf(TEXT("%s　·　終於第 %d 回"),*D.TrackName(D.Route),D.Beat().Ch)));
    Left({X,Y+151,W,70},D.Route?D.Players[D.Route].Byname:FString(TEXT("歸彼大荒")),30,Pine,true);
    Lines({X,Y+244,W,134},D.Beat().After,20,4,Ink);
    Lines({X,Y+406,W,69.},D.Route?TEXT("此人的親歷至此。其後他人的見聞，仍可從章回目錄尋讀。"):TEXT("故事已到最後一場。仍可留在此地，翻書、看景、重讀。"),17,2,Muted);
    P.Rule(X,Y+504,W);
    Button({X,Y+530,W,59},TEXT("留在此地"),Cmd(EC::Walk),1,true,20,true);
    Button({X,Y+609,310.,56.},TEXT("回讀末場"),Cmd(EC::Repeat));
    Button({X+329.,Y+609,W-329.,56.},TEXT("回到卷首"),Cmd(EC::Home),2);
}
void Drama()
{
    if(!S.Host || !S.Host->Tale)return;
    auto& D=*S.Host->Tale;
    switch(D.Sheet)
    {
        case ES::Index:StoryFront(D);break;
        case ES::Cast:Selection(D);break;
        case ES::Chapters:ChapterList(D);break;
        case ES::Confirm:ConfirmTale(D);break;
        case ES::Scene:ChapterPage(D);break;
        case ES::End:LastPage(D);break;
    }
}
