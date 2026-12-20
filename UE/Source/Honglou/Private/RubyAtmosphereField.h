#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

// The map is a sparse lossless repack of the LA8 meadow and its half-float land.
// World X is east, world Z is south. All lengths in this file are in metres.
namespace RubyField
{
    enum EPlant : int { Fine, Wild, Sedge, Seed, Flower, Far, FarSedge, Litter, Count };
    inline double Saturate(double X) { return X<0 ? 0 : X>1 ? 1 : X; }
    inline double Ease(double Lo,double Hi,double X)
    {
        const double U=Saturate((X-Lo)/(Hi-Lo));
        return U*U*(3.-2.*U);
    }
    inline std::uint32_t Hash(std::uint32_t V)
    {
        V=(V^(V>>16))*2246822519u; V=(V^(V>>13))*3266489917u;
        return V^(V>>16);
    }
    inline double Unit(std::uint32_t V) { return double(Hash(V))/4294967296.; }

    struct FGround { double Cover=0, Wet=0, Y=0; };
    struct FMap
    {
        const std::uint8_t* Bytes=nullptr;
        int W=0, H=0, A=0, B=0, Scale=0, Blocks=0, Header=44, Level=0, Data=0;
        double X0=0,Z0=0,U=0,V=0;

        template<class T> T Read(int Offset) const
        {
            T Out; std::memcpy(&Out,Bytes+Offset,sizeof(T)); return Out;
        }
        bool Init(const std::uint8_t* Raw,int Size)
        {
            if (Size<Header || std::memcmp(Raw,"RMG1",4)!=0) return false;
            Bytes=Raw;
            W=Read<int>(4); H=Read<int>(8); A=Read<int>(12); B=Read<int>(16);
            Scale=Read<int>(20); Blocks=Read<int>(24);
            if (W<8 || H<8 || W%8 || H%8 || W>32768 || H>32768 ||
                A<2 || B<2 || A>8192 || B>8192 || Blocks<0 || Blocks>4000000 || Scale<1 || Scale>16) return false;
            X0=Read<float>(28); Z0=Read<float>(32); U=Read<float>(36); V=Read<float>(40);
            Data=Header+(W/8)*(H/8)*4;
            Level=Data+Blocks*128;
            if (Level+A*B*4!=Size) return false;
            for (int K=Header;K<Data;K+=4)
            {
                const int Block=Read<int>(K);
                if (Block < -65536 || Block>=Blocks) return false;
            }
            return true;
        }
        int Pair(int X,int Z) const
        {
            const int Key=Read<int>(Header+((Z>>3)*(W>>3)+(X>>3))*4);
            return Key<0 ? -Key-1 : Read<std::uint16_t>(Data+Key*128+((Z&7)*8+(X&7))*2);
        }
        double Height(int X,int Z) const { return Read<float>(Level+(Z*A+X)*4); }
        FGround Sample(double X,double Z) const
        {
            const double Tx=(X-X0)*Scale-.5, Tz=(Z-Z0)*Scale-.5;
            if (Tx<0 || Tz<0 || Tx>=W-1 || Tz>=H-1) return {};
            const int I=int(Tx),J=int(Tz);
            const double Fx=Tx-I,Fz=Tz-J;
            const int P=Pair(I,J), Q=Pair(I+1,J), R=Pair(I,J+1), S=Pair(I+1,J+1);
            if (((P|Q|R|S)&255)==0) return {};
            const auto Blend=[Fx,Fz](int TL,int TR,int BL,int BR)
            {
                return ((TL+(TR-TL)*Fx)*(1.-Fz)+(BL+(BR-BL)*Fx)*Fz)/255.;
            };
            const double L=(X-U)*.5,M=(Z-V)*.5;
            if (L<0 || M<0 || L>=A-1 || M>=B-1) return {};
            const int Ix=int(L), Iz=int(M);
            const double Dx=L-Ix,Dz=M-Iz;
            const double Top=Height(Ix,Iz),Low=Height(Ix+1,Iz+1),Left=Height(Ix+1,Iz),Right=Height(Ix,Iz+1);
            const double Y=Dx+Dz<1. ? Top+(Left-Top)*Dx+(Right-Top)*Dz : Low+(Left-Low)*(1.-Dz)+(Right-Low)*(1.-Dx);
            return {Blend(P&255,Q&255,R&255,S&255),Blend(P>>8,Q>>8,R>>8,S>>8),Y};
        }
    };

    // Draw large clumps only when the root is well outside the path mask.
    // An extra shell lets a new batch build before old tufts reach the eye.
    template<typename FAdd>
    void Scatter(const FMap& Map, double X, double Z, int Quality, FAdd Add)
    {
        constexpr int NearSide[]={5,8,10,12}, MidSide[]={3,4,5,6};
        for (int Tier=0;Tier<2;++Tier)
        {
            const bool Close=Tier==0;
            const int Side=Close ? NearSide[Quality] : MidSide[Quality];
            const double Range=Close ? 6.54 : 14.38;
            const int X0=int(std::floor((X-Range)*Side)), X1=int(std::ceil((X+Range)*Side));
            const int Z0=int(std::floor((Z-Range)*Side)), Z1=int(std::ceil((Z+Range)*Side));
            for (int J=Z0;J<Z1;++J)
            for (int I=X0;I<X1;++I)
            {
                const auto Key=Hash(std::uint32_t(I)*1597334677u + std::uint32_t(J)*3812015801u + (Close ? 7212u : 7213u));
                const double Px=(I+Unit(Key))/Side, Pz=(J+Unit(Key+19u))/Side;
                const double D2=(X-Px)*(X-Px)+(Z-Pz)*(Z-Pz);
                if (D2>Range*Range || (!Close && D2<.36)) continue;
                const FGround Land=Map.Sample(Px,Pz);
                if (Land.Cover<.27 || Land.Y>16.) continue;
                const double Patch=.52+.24*std::sin(Px*1.1+Pz*1.16)+.22*std::cos(Pz*2.62+Px*1.051)+.12*std::cos(Px*4.41+Pz*2.13);
                const double Thin=Ease(.16,.63,Land.Cover)*(1.-Ease(12.,16.,Land.Y));
                const double Size=(.35+Unit(Key+47u)*.53+.47*Patch+.64*Land.Wet)*Thin;
                if (Size<.115) continue;
                const double Y=Land.Y-.006;
                const double Angle=Unit(Key+106u)*6.28318530718;
                const bool Wet=Land.Wet>.055+Unit(Key+317u)*.285;
                const auto Type=Close ? (Wet ? Sedge : (Unit(Key+31u)<.14+.48*Patch ? Wild : Fine)) :
                                        (Wet ? FarSedge : Far);
                Add(Type,Px,Y,Pz,Angle,Size);
                if (Close && Land.Cover>.82)
                {
                    const double Chance=Unit(Key+555u)*Side*Side;
                    if (Chance<.012+.16*Ease(.36,.82,Patch) && Land.Wet<.24)
                        Add(Flower,Px,Y,Pz,Angle,.76+.55*Size);
                    else if (Chance<.15+.42*Patch+.75*Land.Wet)
                        Add(Seed,Px,Y,Pz,Angle,.61+.48*Size);
                }
            }
        }
    }
    template<typename FAdd>
    void Fallen(const FMap& Map, double X,double Z,int Tree,int Quality,FAdd Add)
    {
        for (int I=0;I<22+16*Quality;++I)
        {
            const auto K=Hash(std::uint32_t(Tree)*304331u+std::uint32_t(I)*68371u+347u);
            const double A=Unit(K+3u)*6.28318530718;
            const double R=.22+2.83*std::sqrt(Unit(K));
            const double Px=X+R*std::cos(A)+.37, Pz=Z+R*std::sin(A);
            const FGround G=Map.Sample(Px,Pz);
            if (G.Cover<.72 || G.Wet>.69 || G.Y>12.) continue;
            Add(Litter,Px,G.Y+.005,Pz,Unit(K+17u)*6.28318530718,.62+.74*Unit(K+19u));
        }
    }
}
