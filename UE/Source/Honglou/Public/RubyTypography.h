#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

/** Game-thread font factory shared by the reader and the rest of the HUD. */
class HONGLOU_API FRubyTypography final
{
public:
    static bool Initialize(const FString& FontPath);
    static FSlateFontInfo Brush(int32 Size);
    static FSlateFontInfo Text(int32 Size);
    static FString Print(const FString& Source);
};
