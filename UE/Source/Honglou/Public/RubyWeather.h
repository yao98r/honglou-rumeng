#pragma once
#include <algorithm>
#include <cmath>

// Values in profiles and slots are stable. Climate 4 is the pre-v8 rain scene.
namespace RubyWeather
{
    enum EMode : int { Follow=0, Fair, Overcast, Fog, Drizzle, Downpour, Flurries, Variable };
    constexpr double Interval=90., Period=Interval*8., LeadIn=18.;
    struct FLayer
    {
        float Cover=0, Veil=0, Rainfall=0, Snowfall=0, Wet=0, Frost=0;
        bool operator==(const FLayer&) const=default;
    };
    inline double Wrap(double T)
    {
        return T>=0. && std::isfinite(T) ? std::fmod(T,Period) : 0.;
    }
    inline int Season(int C) { return C==4 ? 1 : std::clamp(C,0,3); }
    inline int Sky(int C,int M,double T)
    {
        if (M==Variable)
        {
            static constexpr int Table[4][8]={
                {Fair,Fog,Drizzle,Overcast,Fair,Overcast,Downpour,Drizzle},
                {Fair,Overcast,Downpour,Drizzle,Fair,Overcast,Downpour,Overcast},
                {Fair,Fog,Fair,Overcast,Drizzle,Downpour,Overcast,Fog},
                {Fair,Overcast,Flurries,Fog,Fair,Fog,Flurries,Overcast}
            };
            return Table[Season(C)][int(Wrap(T)/Interval)%8];
        }
        if (M>=Fair && M<=Flurries) return M;
        return C==4 ? Downpour : (C==3 ? Flurries : Fair);
    }
    inline FLayer Preset(int K)
    {
        switch(K)
        {
            case Overcast:return {.80f,.08f,0,0,0,0};
            case Fog:return {.52f,1.f,0,0,.09f,0};
            case Drizzle:return {.83f,.28f,.38f,0,.51f,0};
            case Downpour:return {1.f,.21f,1.f,0,1.f,0};
            case Flurries:return {.87f,.29f,0,1.f,0,1.f};
            default:return {};
        }
    }
    inline float Ease(float T)
    {
        T=std::clamp(T,0.f,1.f);
        return T*T*(3.f-2.f*T);
    }
    inline FLayer Mix(const FLayer& A,const FLayer& B,float T)
    {
        if (T<=0) return A;
        if (T>=1) return B;
        auto L=[T](float X,float Y){return X+(Y-X)*T;};
        return {L(A.Cover,B.Cover),L(A.Veil,B.Veil),L(A.Rainfall,B.Rainfall),
                L(A.Snowfall,B.Snowfall),L(A.Wet,B.Wet),L(A.Frost,B.Frost)};
    }
    inline FLayer Sample(int C,int M,double T)
    {
        const FLayer A=Preset(Sky(C,M,T));
        if (M!=Variable) return A;
        const double Elapsed=std::fmod(Wrap(T),Interval);
        // Clouds gather first. The paths keep their sheen after the last drops.
        const FLayer B=Preset(Sky(C,M,T+Interval));
        const float P=float((Elapsed-Interval+LeadIn)/LeadIn);
        FLayer V=Mix(A,B,Ease(P));
        const FLayer Air=Mix(A,B,Ease((P-.27f)/.73f));
        V.Rainfall=Air.Rainfall; V.Snowfall=Air.Snowfall;
        const FLayer Prev=Preset(Sky(C,M,T+Period-Interval));
        const float Dry=Ease(float(Elapsed/31.));
        const float Settle=Ease(float(Elapsed/44.));
        V.Wet=std::max(A.Wet,std::max(V.Wet,Prev.Wet*(1.f-Dry)));
        V.Frost=std::max(A.Frost,std::max(V.Frost,Prev.Frost*(1.f-Settle)));
        if (V.Wet+V.Frost>1.f) V.Wet=1.f-V.Frost;
        return V;
    }
    inline int Particle(int C,const FLayer& V)
    {
        if(V.Snowfall>.008f && V.Snowfall>V.Rainfall) return 3;
        if(V.Rainfall>.008f) return 4;
        const int S=Season(C);
        return S==3 ? 1 : S;
    }
}
