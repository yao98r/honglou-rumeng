#pragma once

#include "Fonts/FontCache.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"

/** Direct MakeText/Measure iterates TCHARs. Keep Ext-B characters such as U+265DF as
 *  one glyph by using HarfBuzz for lines containing supplementary Unicode scalars. */
namespace RubyGlyphRun
{
    inline bool Complex(const FString& S)
    {
        for(int32 I=0; I+1<S.Len(); ++I)
            if(StringConv::IsHighSurrogate(S[I]) && StringConv::IsLowSurrogate(S[I+1])) return true;
        return false;
    }
    inline FShapedGlyphSequenceRef Shape(const FString& S,const FSlateFontInfo& Face,float Scale)
    {
        return FSlateApplication::Get().GetRenderer()->GetFontCache()->ShapeUnidirectionalText(
            S,Face,Scale,TextBiDi::ETextDirection::LeftToRight,ETextShapingMethod::FullShaping);
    }
    inline FVector2D Measure(const FString& S,const FSlateFontInfo& Face)
    {
        if(!Complex(S))
        {
            const auto Size=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S,Face,1.f);
            return {double(Size.X),double(Size.Y)};
        }
        const auto Seq=Shape(S,Face,1.f);
        return {double(Seq->GetMeasuredWidth()),double(Seq->GetMaxTextHeight())};
    }
    inline void Draw(FSlateWindowElementList& List,int32 Layer,const FPaintGeometry& G,
        const FString& S,const FSlateFontInfo& Face,ESlateDrawEffect Effects,FLinearColor Color)
    {
        if(!Complex(S))
        {
            FSlateDrawElement::MakeText(List,Layer,G,S,Face,Effects,Color);
            return;
        }
        auto Glyphs=Shape(S,Face,G.DrawScale);
        FSlateDrawElement::MakeShapedText(List,Layer,G,Glyphs,Effects,Color,FLinearColor::Transparent);
    }
}
