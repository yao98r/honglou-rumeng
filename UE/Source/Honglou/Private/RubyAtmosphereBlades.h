#pragma once
#include "RubyAtmosphereField.h"
#include <vector>

namespace RubyField
{
    // Local coordinates here are already UE axes in metres, Z up.
    struct FPoint
    {
        double X=0,Y=0,Z=0;
        FPoint operator+(FPoint R) const { return {X+R.X,Y+R.Y,Z+R.Z}; }
        FPoint operator-(FPoint R) const { return {X-R.X,Y-R.Y,Z-R.Z}; }
        FPoint operator*(double S) const { return {X*S,Y*S,Z*S}; }
        double Dot(FPoint R) const { return X*R.X+Y*R.Y+Z*R.Z; }
        FPoint Cross(FPoint R) const { return {Y*R.Z-Z*R.Y,Z*R.X-X*R.Z,X*R.Y-Y*R.X}; }
        FPoint Normal() const { return *this*(1./std::sqrt(std::fmax(1.e-22,Dot(*this)))); }
    };
    constexpr FPoint Up={0,0,1};
    constexpr double Turn=6.28318530718;
    inline FPoint Along(double Angle) { return {std::cos(Angle),std::sin(Angle),0}; }
    struct FVertex { FPoint P,N; double U,V,Tone,Kind; };
    struct FTriangle { int A,B,C; };
    struct FTuft
    {
        std::vector<FVertex> Verts;
        std::vector<FTriangle> Tris;
        std::uint32_t Sequence=0;
        double Rand(double A,double B) { return A+(B-A)*Unit(++Sequence); }
        int Vertex(FPoint P,FPoint N,double U,double V,double Tone,double Kind)
        {
            Verts.push_back({P,N.Normal(),U,V,Tone,Kind});
            return int(Verts.size())-1;
        }
        void Tri(int A,int B,int C)
        {
            const auto& P=Verts[A]; const auto& Q=Verts[B]; const auto& R=Verts[C];
            // UE front faces wind clockwise. Smoothing normals need not be
            // strictly perpendicular to a tiny folded blade.
            if ((Q.P-P.P).Cross(R.P-P.P).Dot(P.N+Q.N+R.N)>0) Tris.push_back({A,C,B});
            else Tris.push_back({A,B,C});
        }
        // Cross sections carry an actual raised rib and asymmetric flanks.
        void Blade(int Type,int I,int Num)
        {
            const bool Mid=Type==Far || Type==FarSedge;
            const bool Wet=Type==Sedge || Type==FarSedge;
            const bool Broad=Type==Wild;
            const int Sections=Mid ? 2 : (Wet ? 4 : 3);
            const int Span=Mid ? 2 : 3;
            const double A=Turn*I/Num+Rand(-.28,.28);
            const FPoint Root=Along(A)*Rand(.009,.058);
            const double Axis=A+Rand(-1.04,1.04), Twist=Rand(-.96,.96);
            const FPoint Ahead=Along(Axis);
            const double Width=Rand(.0031,.0069)*(Broad ? 1.49 : 1.)*(Mid ? 2.16 : 1.);
            const double H=Rand(.085,.208)*(Wet ? 1.39 : Broad ? .88 : 1.);
            const double Bend=Rand(.021,.124)*(Broad ? 1.14 : Wet ? .73 : 1.);
            const double Curl=Rand(.09,.38),Tone=Rand(.71,1.23);
            int Prev=-1;
            for (int J=0;J<=Sections;++J)
            {
                const double F=double(J)/Sections;
                const FPoint Side=Along(Axis+Turn*.25+Twist*F);
                const FPoint Center=Root+Ahead*(Bend*F*F)+Up*(H*(F-Curl*F*F*F));
                const FPoint Normal=(Up*(1.13+.57*F)-Ahead*(.87-.48*F));
                if (J==Sections)
                {
                    const int Tip=Vertex(Center,Normal,.5,1.,Tone,Wet ? 1 : 0);
                    for (int M=0;M<Span-1;++M) Tri(Prev+M,Prev+M+1,Tip);
                    break;
                }
                const int Row=int(Verts.size());
                for (int M=0;M<Span;++M)
                {
                    const double U=double(M)/(Span-1),Q=2.*U-1.;
                    const double W=Width*(1.-.56*F)*(Broad ? .57+.82*std::sin(3.02*F) : 1.);
                    const FPoint P=Center+Side*(W*Q)+Up*((1.-std::abs(Q))*.32*W);
                    Vertex(P,Normal+Side*(Q*.47),U,F,Tone,Wet ? 1 : 0);
                }
                if (Prev>=0) for (int M=0;M<Span-1;++M)
                {
                    Tri(Prev+M,Prev+M+1,Row+M);
                    Tri(Prev+M+1,Row+M+1,Row+M);
                }
                Prev=Row;
            }
        }
        FPoint Stem(double H,double Lean)
        {
            int Prev=-1;
            FPoint P;
            for (int Row=0;Row<4;++Row)
            {
                const double F=Row/3.;
                P={Lean*F*F,.013*F,H*F};
                const int Start=int(Verts.size());
                for (int K=0;K<3;++K)
                {
                    const FPoint N=Along(K*Turn/3.);
                    Vertex(P+N*(.00134-.00057*F),N+Up*.45,double(K)*.5,F,.81,2);
                }
                if (Prev>=0) for (int K=0;K<3;++K)
                {
                    const int J=(K+1)%3;
                    Tri(Prev+K,Prev+J,Start+K); Tri(Prev+J,Start+J,Start+K);
                }
                Prev=Start;
            }
            return P;
        }
        void Inflorescence(bool Bloom)
        {
            const FPoint Tip=Stem(Bloom ? .195 : .302,Bloom ? .018 : .042);
            const int N=Bloom ? 11 : 19;
            const int Core=Bloom ? Vertex(Tip+Up*.004,Up,.5,1.,1.,4) : -1;
            int First=-1,Last=-1;
            for (int I=0;I<N;++I)
            {
                const double A=Bloom ? Turn*I/N : I*2.39996;
                const FPoint D=Along(A), S=Along(A+Turn*.25);
                const double F=double(I)/N, Shade=Rand(.82,1.06);
                const FPoint Base=Bloom ? Tip+D*.0031 : Tip-FPoint{.042*(5./3.),.013,.302}*(.066*F/.302);
                const FPoint Reach=Bloom ? D*Rand(.010,.016)+Up*Rand(-.003,.004) :
                                          D*Rand(.004,.012)+Up*Rand(.012,.022);
                const double W=Bloom ? .0029 : .00154;
                const double Kind=Bloom ? 3 : 5;
                const int Root=Vertex(Base,Up,.5,1.,Shade,Kind);
                const int L=Vertex(Base+Reach*.59-S*W,Up-S*.33,0,1.,Shade,Kind);
                const int R=Vertex(Base+Reach*.59+S*W,Up+S*.33,1,1.,Shade,Kind);
                const int End=Vertex(Base+Reach+Up*.0008,Up,.5,1.,Shade,Kind);
                Tri(Root,L,R); Tri(L,R,End);
                if (Bloom)
                {
                    const int Edge=Vertex(Base+Up*.0007,Up+D*.72,.5,1.,Shade,4);
                    if (Last>=0) Tri(Core,Last,Edge);
                    else First=Edge;
                    Last=Edge;
                }
            }
            if (Bloom) Tri(Core,Last,First);
        }
        void FallenLeaf()
        {
            int Prev=-1;
            for (int J=0;J<=7;++J)
            {
                const double F=double(J)/7.;
                const double Width=.021*std::pow(std::sin(F*3.14159265),.7)+.00036;
                const double Spine=.001+.009*F*F*F;
                const int Row=int(Verts.size());
                for (int K=0;K<3;++K)
                {
                    const double Side=K-1.;
                    const FPoint P={.091*(F-.5),Side*Width+.003*std::sin(4.*F),Spine+Side*Side*Width*(.24+.12*Side)};
                    Vertex(P,{-F*.26,-.27*Side,1},K*.5,F,1.,6);
                }
                if (Prev>=0) for (int K=0;K<2;++K)
                {
                    Tri(Prev+K,Prev+K+1,Row+K); Tri(Prev+K+1,Row+K+1,Row+K);
                }
                Prev=Row;
            }
            const int A=Vertex({-.045,-.0007,.001},Up,0.,0.,.66,6);
            const int B=Vertex({-.045,.0007,.001},Up,1.,0.,.66,6);
            const int C=Vertex({-.061,.002,.002},Up,.5,0.,.66,6);
            Tri(A,B,C);
        }
        explicit FTuft(int Type)
        {
            Sequence=7212u+173u*std::uint32_t(Type);
            if (Type==Litter) FallenLeaf();
            else if (Type==Flower || Type==Seed) Inflorescence(Type==Flower);
            else
            {
                const int N=Type==Sedge ? 9 : Type==Far || Type==FarSedge ? 6 : 8;
                for (int I=0;I<N;++I) Blade(Type,I,N);
            }
        }
    };
}
