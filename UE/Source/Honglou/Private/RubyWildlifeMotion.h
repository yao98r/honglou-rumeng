#pragma once
#include <cmath>

// Pure local animation, in Godot metres and Y-X-Z radians until the final transform.
namespace RubyMotion
{
    enum EKind : int { Crane, FlyingCrane, Duck, Koi, Sparrow, Butterfly, Swallow, Firefly, Blossom, Leaf };
    constexpr double Tau=6.283185307179586;
    constexpr double Ranges[]={49,96,39,19,19,17,49,23};
    constexpr double Radius[]={.76,.90,1.,1.14};
    constexpr int Limits[][4]={
        {2,3,4,5},{1,2,3,4},{2,4,6,9},{3,6,10,15},
        {2,4,6,7},{3,7,12,14},{2,4,6,8},{6,13,22,31}
    };
    inline bool Present(int Kind, int Hour, int Season)
    {
        if (Kind==Firefly) return Hour==3 && Season<=1;
        if (Hour==3) return Kind==Crane && Season!=4;
        if (Season==4) return Kind==Duck || Kind==Koi;
        if (Season==3) return Kind==Sparrow || Kind==Crane || Kind==FlyingCrane || Kind==Duck;
        if (Kind==Butterfly) return Season<2;
        return Kind>=0 && Kind<8;
    }
    inline double Saturate(double T) { return T>1. ? 1. : T<0. ? 0. : T; }
    struct FRotation
    {
        double Pitch=0, Yaw=0, Roll=0;
    };
    struct FPose
    {
        double X=0, Y=0, Z=0, Flash=0;
        FRotation Body, Joint[3];
    };
    template <class TSite> FPose Pose(const TSite& A, double T)
    {
        using std::sin;
        using std::cos;
        const int Kind=A.Kind;
        const double Seed=A.Seed, Phase=Tau*Seed;
        const double Bob=sin(T*(1.67+.238*Seed)+Phase);
        FPose P;
        P.X=A.P.X; P.Y=A.P.Y; P.Z=A.P.Z;
        P.Body.Yaw=A.Yaw;
        const double C=cos(A.Yaw), S=sin(A.Yaw);
        if (Kind==Crane)
        {
            P.Joint[0]={-.103+.197*Bob,.58*sin(Phase+T*.471+.62*Bob),.041*Bob};
            return P;
        }
        if (Kind==Sparrow)
        {
            const double F=std::fmod(T*(.92+Seed*.267)+Phase,5.72);
            const double Step=Saturate((F-1.12)/.214)-Saturate((F-3.62)/.221);
            const double Rise=4.*Step*(1.-Step);
            P.Y+=(A.Landing-P.Y)*Step+.064*Rise;
            P.X+=.31*(Step-.50)*C+.039*Step*S;
            P.Z+=.039*Step*C-.31*(Step-.50)*S;
            P.Body.Yaw+=.24*sin(Phase+T*1.749);
            P.Joint[0]={-.127+.229*sin(2.*T+Phase),.73*std::tanh(3.*sin(2.267*T+Phase)),0};
            P.Joint[1].Pitch=-.064+.137*sin(T*3.613+Phase)-.131*Rise;
            return P;
        }
        double Speed=0.;
        switch (Kind)
        {
            case Koi: Speed=(.152+.094*Seed)*(P.Y>=0 ? .694 : 1.); break;
            case Duck: Speed=.289+.142*Seed; break;
            case FlyingCrane: Speed=8.78+1.511*Seed; break;
            case Swallow: Speed=6.833+2.198*Seed; break;
            case Butterfly: Speed=.437+.199*Seed; break;
            case Firefly: Speed=.187+.127*Seed; break;
            default: return P;
        }
        const double Dir=Seed>.5 ? 1. : -1.;
        const double W=Dir*Speed/std::fmax(.1,(A.U+A.V)*.5);
        const double Theta=W*T+Phase+.123*sin(.478*T+Phase);
        const double Ct=cos(Theta), St=sin(Theta);
        P.X+=A.U*Ct*C+A.V*St*S;
        P.Z+=A.V*St*C-A.U*Ct*S;
        const double Tx=(-A.U*St*C+A.V*Ct*S)*Dir;
        const double Tz=( A.V*Ct*C+A.U*St*S)*Dir;
        P.Body.Yaw=std::atan2(-Tx,-Tz);
        if (Kind==Koi)
        {
            const double Flick=sin(Tau*(1.531+.448*Seed)*T+Phase+.174*Bob);
            P.Joint[0].Yaw=.328*Flick;
            P.Body.Yaw-=.047*Flick;
            P.Y+=(P.Y<0 ? .013 : .00054)*Bob;
        }
        else if (Kind==Duck)
        {
            P.Joint[0]={-.12+.194*Bob,.46*sin(.93*T+Phase),0};
            P.Body.Roll=.027*sin(T*2.269+Phase);
            P.Body.Pitch=.022*Bob;
            P.Y+=.0042*Bob;
        }
        else if (Kind==Firefly)
        {
            P.Y+=.189*Bob+.083*sin(2.922*T+Phase);
            P.Flash=std::pow(std::fmax(0.,sin(T*(2.614+Seed*1.409)+Phase)),2.7);
        }
        else
        {
            const bool Bird=Kind==Swallow, Moth=Kind==Butterfly;
            const double Hz=Moth ? 7.421+Seed*1.916 : (Bird ? 5.673+Seed*1.854 : 1.525+Seed*.39);
            const double Beat=Tau*Hz*T+Phase;
            const double Blend=Saturate((sin(T*(Bird ? 2.9 : 1.26)+Phase)+.89)/.63);
            const double Gate=Blend*Blend*(3.-2.*Blend);
            const double Move=Moth ? .84+.16*Gate : Gate;
            const double Flap=sin(Beat+.156*cos(Beat));
            const double Stroke=Moth ? .428+.685*Flap : (Bird ? .176+.671*Flap : .105+.554*Flap);
            const double Angle=.088+(Stroke-.088)*Move;
            P.Joint[0].Roll=-Angle;
            P.Joint[1].Roll=Angle;
            const double Amplitude=Moth ? .127 : (Bird ? .768 : 1.342);
            const double Lift=T*(Moth ? 2.871 : (Bird ? .942 : .452))+Phase;
            P.Y+=Amplitude*sin(Lift)-.057*Amplitude*Flap*Move;
            P.Body.Pitch=(Moth ? .186 : .075)*cos(Lift);
            P.Body.Roll=Dir*(Moth ? .235 : (Bird ? .424 : .232))*(.87+.21*Bob);
            if (Bird) P.Joint[2]={-P.Body.Pitch-.102*Bob,P.Body.Roll*.284,0};
        }
        return P;
    }
}
