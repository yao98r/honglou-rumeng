#include "RubyTypography.h"

#include "Fonts/CompositeFont.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace RubyFont
{
    #include "RubyTypographyCoverage.inl"
    #include "RubyPlate.inl"

    static TSharedPtr<const FCompositeFont> Reading;
    static TSharedPtr<const FCompositeFont> Heading;
    static FString ActiveDirectory;

    static FTypeface Family(const FString& File)
    {
        return FTypeface(FName(TEXT("Regular")), File, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
    }

    template<SIZE_T N>
    static void Alternate(FCompositeFont& Font, const FTypeface& Face, const int32 (&CodePoints)[N])
    {
        FCompositeSubFont& Sub = Font.SubTypefaces.AddDefaulted_GetRef();
        Sub.Typeface = Face;
        Sub.ScalingFactor = 1.f;
        // A singleton FInt32Range contains the whole scalar, never a UTF-16 half.
        Sub.CharacterRanges.Reserve(static_cast<int32>(N));
        for (const int32 Scalar : CodePoints)
        {
            Sub.CharacterRanges.Emplace(Scalar);
        }
    }

    static TSharedPtr<const FCompositeFont> Build(const FTypeface& Primary, const FTypeface& Secondary,
                                                  const FTypeface& Serif, const FTypeface& Rare, const FTypeface& Plate, bool bHeading)
    {
        TSharedPtr<FCompositeFont> Font = MakeShared<FCompositeFont>();
        Font->DefaultTypeface = Primary;
        Font->FallbackTypeface.Typeface = Secondary;
        if (bHeading) { Alternate(*Font, Secondary, BrushToWenKai); }
        else { Alternate(*Font, Secondary, WenKaiToBrush); }
        Alternate(*Font, Serif, EitherToSerif);
        Alternate(*Font, Rare, EitherToRare);
        FCompositeSubFont& PlateFace=Font->SubTypefaces.AddDefaulted_GetRef();
        PlateFace.Typeface=Plate;
        PlateFace.ScalingFactor=1.f;
        PlateFace.CharacterRanges.Emplace(PlateStart,PlateStart+static_cast<int32>(UE_ARRAY_COUNT(PlateScalars)));
        return Font;
    }

    static FSlateFontInfo Info(const TSharedPtr<const FCompositeFont>& Font, int32 Size)
    {
        const int32 Points = FMath::Clamp(Size, 6, 240);
        if (!Font.IsValid())
        {
            return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Points);
        }
        return FSlateFontInfo(Font, static_cast<float>(Points), FName(TEXT("Regular")), FFontOutlineSettings());
    }
}

bool FRubyTypography::Initialize(const FString& FontPath)
{
    if (RubyFont::Reading && RubyFont::Heading && RubyFont::ActiveDirectory == FontPath)
    {
        return true;
    }
    const FString WenKai = FPaths::Combine(FontPath, TEXT("LXGWWenKaiTC-Medium.ttf"));
    const FString BrushFile = FPaths::Combine(FontPath, TEXT("MasaFont-Medium.ttf"));
    const FString Serif = FPaths::Combine(FontPath, TEXT("NotoSerifTC.ttf"));
    const FString Rare = FPaths::Combine(FontPath, TEXT("RedChamberRare-Regular.ttf"));
    const FString Plate=FPaths::Combine(FontPath,TEXT("ChamberWoodblock-Regular.ttf"));
    for (const FString* File : {&WenKai, &BrushFile, &Serif, &Rare, &Plate})
    {
        if (!IFileManager::Get().FileExists(**File))
        {
            UE_LOG(LogTemp, Error, TEXT("Honglou font is missing: %s"), **File);
            return false;
        }
    }
    const FTypeface DefaultFace = RubyFont::Family(WenKai);
    const FTypeface BrushFace = RubyFont::Family(BrushFile);
    const FTypeface SerifFace = RubyFont::Family(Serif);
    const FTypeface RareFace = RubyFont::Family(Rare);
    const FTypeface PlateFace=RubyFont::Family(Plate);
    RubyFont::Reading = RubyFont::Build(DefaultFace, BrushFace, SerifFace, RareFace, PlateFace, false);
    RubyFont::Heading = RubyFont::Build(BrushFace, DefaultFace, SerifFace, RareFace, PlateFace, true);
    RubyFont::ActiveDirectory = FontPath;
    return true;
}

FSlateFontInfo FRubyTypography::Brush(int32 Size)
{
    return RubyFont::Info(RubyFont::Heading, Size);
}

FSlateFontInfo FRubyTypography::Text(int32 Size)
{
    return RubyFont::Info(RubyFont::Reading, Size);
}

// Only substitute at the point of painting. Documents, copy and search keep the scalars.
FString FRubyTypography::Print(const FString& Source)
{
    using namespace RubyFont;
    FString Ink;
    Ink.Reserve(Source.Len());
    for(int32 I=0; I<Source.Len(); ++I)
    {
        if (I+1<Source.Len() && StringConv::IsHighSurrogate(Source[I]) && StringConv::IsLowSurrogate(Source[I+1]))
        {
            const int32 C=static_cast<int32>(StringConv::EncodeSurrogate(Source[I],Source[I+1]));
            int32 L=0,R=static_cast<int32>(UE_ARRAY_COUNT(PlateScalars));
            while (L<R)
            {
                const int32 M=(L+R)/2;
                if (PlateScalars[M]<C) L=M+1;
                else R=M;
            }
            if (L<static_cast<int32>(UE_ARRAY_COUNT(PlateScalars)) && PlateScalars[L]==C)
            {
                Ink.AppendChar(static_cast<TCHAR>(PlateStart+L));
                ++I;
                continue;
            }
        }
        Ink.AppendChar(Source[I]);
    }
    return Ink;
}
