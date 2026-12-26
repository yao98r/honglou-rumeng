#pragma once
#include "CoreMinimal.h"
#include "RubyWeather.h"

namespace RubyWeather
{
    inline const TCHAR* Name(int Mode,bool EN)
    {
        static const TCHAR* const Zh[]={TEXT("隨景"),TEXT("晴朗"),TEXT("陰天"),TEXT("薄霧"),TEXT("細雨"),TEXT("大雨"),TEXT("飛雪"),TEXT("自然變化")};
        static const TCHAR* const En[]={TEXT("Seasonal"),TEXT("Clear"),TEXT("Overcast"),TEXT("Mist"),TEXT("Drizzle"),TEXT("Rain"),TEXT("Snow"),TEXT("Dynamic")};
        const int I=FMath::Clamp(Mode,0,int(Variable));
        return EN ? En[I] : Zh[I];
    }
    inline FString Stamp(int H,int C,int M,double T,bool EN)
    {
        static const TCHAR* const ZhH[]={TEXT("清晨"),TEXT("白晝"),TEXT("斜陽"),TEXT("月夜")};
        static const TCHAR* const EnH[]={TEXT("Dawn"),TEXT("Day"),TEXT("Dusk"),TEXT("Night")};
        static const TCHAR* const ZhC[]={TEXT("春"),TEXT("夏"),TEXT("秋"),TEXT("冬")};
        static const TCHAR* const EnC[]={TEXT("Spring"),TEXT("Summer"),TEXT("Autumn"),TEXT("Winter")};
        const int I=FMath::Clamp(H,0,3), J=Season(C);
        return FString(EN ? EnC[J] : ZhC[J])+(EN?TEXT(" · "):TEXT(" "))+ (EN ? EnH[I] : ZhH[I])
            +TEXT(" · ")+Name(Sky(C,M,T),EN);
    }
}
