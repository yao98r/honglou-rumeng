// Included inside SRubyFolio. The edition remains an immutable UTF-16 stream.
// Both columns start a paragraph together. A position in one is always
// recorded in source coordinates so switching type sizes never loses a page.
struct FSecondRow
{
    int32 Pair=INDEX_NONE;
    FSpan Words;
    FSpan Original;
    bool bFirst=false;
};
TArray<FSecondRow> ParallelRows;
int32 ReadingMode=0;
int32 FindPair=INDEX_NONE;
FSpan FindText;
static TArray<FSpan> EnglishRows(const FString& Text,double Available,int32 Size)
{
    TArray<FSpan> Out;
    const auto Font=FRubyTypography::Text(Size);
    const double Space=FMath::Max(1.,RubyGlyphRun::Measure(TEXT("a a"),Font).X-RubyGlyphRun::Measure(TEXT("aa"),Font).X);
    double Filled=0.;
    int32 Start=0;
    for(int32 I=0;I<Text.Len();)
    {
        const int32 Word=I;
        while(I<Text.Len() && !FChar::IsWhitespace(Text[I]))++I;
        const double Extent=RubyGlyphRun::Measure(Text.Mid(Word,I-Word),Font).X;
        if(Filled>0. && Filled+Extent>Available)
        {
            Out.Add(FSpan{Start,Word});
            Start=Word;Filled=0.;
        }
        Filled+=Extent;
        while(I<Text.Len() && FChar::IsWhitespace(Text[I])){++I;Filled+=Space;}
    }
    if(Start<Text.Len())Out.Add(FSpan{Start,Text.Len()});
    return Out;
}
void TwoColumns(const FVolume& Book,int32 Columns)
{
    Lines.Reset();
    const bool Both=ReadingMode==2;
    for(int32 K=0;K<Book.Pairs.Num();++K)
    {
        const auto& P=Book.Pairs[K];
        const int32 At=P.Source.Start,Units=P.Source.End-At;
        const FString Original=Book.Body.Mid(At,Units);
        TArray<FSpan> Right=EnglishRows(P.Translation,Both?636.:1020.,FontSize);
        const int32 Limit=FMath::Max(5,Columns-1);
        const int32 Fit=FMath::Clamp((Units+Right.Num()-1)/FMath::Max(1,Right.Num()),FMath::Max(5,Limit*2/3),Limit);
        const TArray<FSpan> Left=Both?BreakLines(Original,Fit):TArray<FSpan>{};
        if(Both && Right.Num()+2<Left.Num())
        {
            const double Available=FMath::Max(505.,636.*Right.Num()/Left.Num());
            Right=EnglishRows(P.Translation,Available,FontSize);
        }
        const int32 Total=FMath::Max(Left.Num(),Right.Num());
        for(int32 I=0;I<Total;++I)
        {
            const int32 N=I,M=I;
            const bool bPrintLeft=Both && Left.IsValidIndex(N);
            const bool bPrintRight=Right.IsValidIndex(M);
            const FSpan Source=bPrintLeft?FSpan{At+Left[N].Start,At+Left[N].End}:Both?FSpan{At+Units-1,At+Units}:
                FSpan{At+Units*I/Total,At+FMath::Max(Units*(I+1)/Total,1+Units*I/Total)};
            Lines.Add(Source);
            ParallelRows.Add(FSecondRow{K,bPrintRight?Right[M]:FSpan{},bPrintLeft?Source:FSpan{},I==0});
        }
    }
}
FNode RenderText(const FString& Text,const FString& Accent,FLinearColor Color) const
{
    FNode Glyphs=SNew(STextBlock).Text(FText::FromString(FRubyTypography::Print(Text)))
        .Font(FRubyTypography::Text(FontSize)).AutoWrapText(false)
        .TextShapingMethod(ETextShapingMethod::FullShaping)
        .ColorAndOpacity(FSlateColor(Accent.IsEmpty()?Color:Red))
        .HighlightColor(FLinearColor(.81f,.63f,.26f,.25f))
        .HighlightText(FText::FromString(FRubyTypography::Print(Accent)));
    return Fit(Glyphs);
}
FNode SpreadRow(const FVolume& Book,int32 Row) const
{
    const auto& R=ParallelRows[Row];
    const auto& P=Book.Pairs[R.Pair];
    const auto& O=R.Original;
    const auto& E=R.Words;
    const bool bMatch=Mark.End>O.Start && Mark.Start<O.End && O.End>O.Start;
    const bool bListed=FindPair==R.Pair && FindText.End>E.Start && FindText.Start<E.End && E.End>E.Start;
    const int32 A=FMath::Max(O.Start,Mark.Start),B=FMath::Min(O.End,Mark.End);
    const int32 C=FMath::Max(E.Start,FindText.Start),D=FMath::Min(E.End,FindText.End);
    FRow Band=SNew(SHorizontalBox);
    if(ReadingMode==2)
    {
        Band->AddSlot().FillWidth(.363f).VAlign(VAlign_Center).Padding(5,0,12,0)
           [RenderText(Book.Body.Mid(O.Start,O.End-O.Start),
               bMatch?Book.Body.Mid(A,B-A):FString(),BodyInk)];
        Band->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(1.4f)[PaintBox(Faint,SNew(SSpacer))]];
    }
    Band->AddSlot().FillWidth(.637f).VAlign(VAlign_Center).Padding(ReadingMode==2?15.f:5.f,0,5,0)
        [RenderText(P.Translation.Mid(E.Start,E.End-E.Start).TrimEnd(),
            bListed?P.Translation.Mid(C,D-C):FString(),ReadingMode==2?Ink:BodyInk)];
    const FSpan& Ref=Lines[Row];
    const bool Tinted=bMatch||bListed||(FindPair<0 && Mark.End>Ref.Start && Mark.Start<Ref.End);
    if(Tinted)return PaintBox(Pigment(0xf2dfb5),Band);
    if(R.Pair%2==0)return PaintBox(Pigment(0xece5d1),Band);
    return Band;
}
void ReadAs(int32 Next)
{
    const int32 Was=Mark.End>Mark.Start?Mark.Start:PageStart();
    Data->ReadingMode=FMath::Clamp(Next,0,2);
    if(Data->SetBook)Data->SetBook(Data->ReadingMode);
    LayoutBook(Was);
    Draw();
}

