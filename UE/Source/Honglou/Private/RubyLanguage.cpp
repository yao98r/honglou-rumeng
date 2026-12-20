#include "RubyLanguage.h"

#include "Dom/JsonObject.h"
#include "RubyGlyphRun.h"
#include "RubyTypography.h"

namespace RubyLex
{
struct FTerm
{
    FString Source,Target;
};
static bool bUseEnglish=false;
static TMap<FString,FString> Vocabulary;
static TMap<TCHAR,TArray<FTerm>> Prefix;
bool Install(const TSharedPtr<FJsonObject>& Terms)
{
    Vocabulary.Reset();Prefix.Reset();bUseEnglish=false;
    if(!Terms || Terms->Values.Num()<500)return false;
    Vocabulary.Reserve(Terms->Values.Num());
    for(const auto& P:Terms->Values)
    {
        FString S;
        if(P.Key.IsEmpty()|| !P.Value->TryGetString(S) || S.IsEmpty())return false;
        const FString Key(P.Key.Len(),GetData(P.Key));
        Vocabulary.Add(Key,S);
        if(Key.Len()>=2 && Key.Len()<=200 && !Key.Contains(TEXT("%")))
            Prefix.FindOrAdd(Key[0]).Add(FTerm{Key,S});
    }
    for(auto& K:Prefix)
        K.Value.Sort([](const FTerm& A,const FTerm& B){return A.Source.Len()>B.Source.Len();});
    UE_LOG(LogTemp,Display,TEXT("HL_LEX words=%d"),Vocabulary.Num());
    return true;
}
void Register(const FString& Original,const FString& Target)
{
    if(Original.IsEmpty() || Target.IsEmpty() || Vocabulary.Contains(Original))return;
    Vocabulary.Add(Original,Target);
    auto& Entries=Prefix.FindOrAdd(Original[0]);
    int32 N=0;
    while(N<Entries.Num() && Entries[N].Source.Len()>=Original.Len())++N;
    Entries.Insert(FTerm{Original,Target},N);
}
void SetEnglish(bool bActive){bUseEnglish=bActive;}
bool English(){return bUseEnglish;}

FString Name(const FString& Original)
{
    if(const FString* Hit=Vocabulary.Find(Original))return *Hit;
    return Original;
}
FString Text(const FString& Original)
{
    return bUseEnglish?EnglishText(Original):Original;
}
FString EnglishText(const FString& Original)
{
    if(Original.IsEmpty())return Original;
    if(const FString* Hit=Vocabulary.Find(Original))return *Hit;
    // Scan assembled labels, such as a time and a place separated by a dot.
    // Do not call this for quotation, subtitle or editable search text.
    int32 I=0;
    while(I<Original.Len() && Original[I]<0x3000)++I;
    if(I==Original.Len())return Original;
    I=0;
    FString Out=Original.Left(I);
    while(I<Original.Len())
    {
        const TCHAR C=Original[I];
        const auto* Bucket=Prefix.Find(C);
        bool Hit=false;
        if(Bucket)
        {
            for(const FTerm& T:*Bucket)
            {
                const int32 N=T.Source.Len();
                if(I+N>Original.Len() || FCString::Strncmp(*Original+I,*T.Source,N)!=0)continue;
                Out+=T.Target;
                I+=N;
                Hit=true;
                break;
            }
        }
        if(Hit)continue;
        Out.AppendChar(C==0x3000?TCHAR(' '):C==0xff0f?TCHAR('/'):C);
        ++I;
    }
    return Out;
}

// Balanced word wrap in the actual Slate face. Lower the point size only
// after attempting normal-size lines. Never discard the end of a sentence.
void Split(const FString& Value,double W,int32 MaxRows,int32& Size,TArray<FString>& Lines)
{
    Lines.Reset();
    if(MaxRows<1 || Value.IsEmpty() || W<2.)return;
    TArray<FString> Words;
    Value.ParseIntoArrayWS(Words);
    if(!Words.Num())return;
    const auto Face=FRubyTypography::Text(Size);
    const double Gap=FMath::Max(1.,RubyGlyphRun::Measure(TEXT("a a"),Face).X-RubyGlyphRun::Measure(TEXT("aa"),Face).X);
    TArray<double> Width;
    Width.Reserve(Words.Num());
    double Total=0.,Peak=0.;
    for(const FString& S:Words)
    {
        const double Single=RubyGlyphRun::Measure(S,Face).X;
        Total+=Single+Gap;Peak=FMath::Max(Peak,Single);
        Width.Add(Single);
    }
    auto RowsFor=[&](double Limit){
        int32 N=1;double Line=0.;
        for(double A:Width)
        {
            if(Line>0. && Line+A>Limit){++N;Line=0.;}
            Line+=A+Gap;
        }
        return N;
    };
    const double Target=FMath::Max(8.,W-5.);
    const int32 Rows=FMath::Min(MaxRows,RowsFor(Target));
    double Low=FMath::Max(Peak,Total/Rows-Gap),High=FMath::Max(Low,Total);
    if(Rows==1)Low=High=Total;
    for(int32 I=0;I<13 && High-Low>.05;++I)
    {
        const double Mid=(Low+High)*.5;
        if(RowsFor(Mid)>Rows)Low=Mid;else High=Mid;
    }
    if(High>Target)Size=FMath::Max(11,FMath::FloorToInt(Size*Target/High));
    double Line=0.;
    FString Now;
    for(int32 I=0;I<Words.Num();++I)
    {
        if(!Now.IsEmpty() && Line+Width[I]>High+.1 && Lines.Num()+1<Rows)
        {
            Lines.Add(MoveTemp(Now));Now.Reset();Line=0.;
        }
        if(!Now.IsEmpty())Now+=TEXT(" ");
        Now+=Words[I];Line+=Width[I]+Gap;
    }
    if(!Now.IsEmpty())Lines.Add(MoveTemp(Now));
}
}
