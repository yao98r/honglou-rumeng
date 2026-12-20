#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

// Wire format shared by the editor, the packaged game and the independent verifier.
// All fields use little-endian 32-bit words. Vertex positions are centimetres in a
// sector-local basis. No pointer into an owning container is cached across a move.
namespace RubyWire
{
using U32=std::uint32_t;
using I32=std::int32_t;
using Byte=std::uint8_t;
using Size=std::size_t;
constexpr U32 Nanite=1u, Creature=2u, Moving=4u, Structural=8u;
constexpr U32 Invalid=0xffffffffu;
constexpr U32 Geometry=0x35424752u;
constexpr U32 Placements=0x35494252u;
constexpr U32 Surface=0x35544252u;
constexpr U32 WorldVersion=2u;
constexpr U32 SurfaceVersion=1u;

struct Reader
{
    const Byte* Bytes=nullptr;
    Size Remaining=0;
    bool Valid=true;
    bool End() const {return Valid && Remaining==0;}
    const Byte* Block(Size Count)
    {
        if(!Valid || Count>Remaining || !Bytes){Valid=false;return nullptr;}
        const Byte* From=Bytes;
        Bytes+=Count;Remaining-=Count;
        return From;
    }
    template<typename T> T Read()
    {
        T Value{};
        if(const Byte* P=Block(sizeof(T)))std::memcpy(&Value,P,sizeof(T));
        return Value;
    }
};

struct Flags
{
    U32 Bits=0, Mask=0;
    bool IsValid() const
    {
        return Mask && Mask<256u && Bits<16u &&
            (!(Bits&Nanite) || (!(Bits&(Moving|Creature)) && (Mask&~0x51u)==0));
    }
};
struct Sector
{
    I32 East=0,South=0,Lod=0;
    U32 First=0,Count=0,Offset=0,Bytes=0,Batches=0,Instances=0;
};
struct Transform
{
    float Position[3];
    float Rotation[4]; // quaternion X,Y,Z,W
    float Scale[3];
    bool Valid() const
    {
        for(float V:Position)if(!std::isfinite(V)||std::abs(V)>1.e6f)return false;
        for(float V:Scale)if(!std::isfinite(V)||std::abs(V)>5000.f||std::abs(V)<1.e-8f)return false;
        float S=0.f;
        for(float V:Rotation)S+=V*V;
        return std::isfinite(S) && std::abs(S-1.f)<.0001f;
    }
};
struct Vertex
{
    float P[3],N[3],UV[2],Key[2],RGBA[4];
    bool Valid(U32 Mode) const
    {
        for(float V:P)if(!std::isfinite(V)||std::abs(V)>1.e6f)return false;
        float S=0.f;for(float V:N)S+=V*V;
        if(!std::isfinite(S)||std::abs(S-1.f)>.001f)return false;
        for(float V:UV)if(!std::isfinite(V))return false;
        for(float V:Key)if(!std::isfinite(V))return false;
        for(float V:RGBA)if(!std::isfinite(V))return false;
        const U32 Limit=Mode==4?171u:(Mode>=6?6u:70u);
        return Mode==2 || (Key[0]>=0.f && Key[0]<float(Limit));
    }
};
struct MeshHeader
{
    U32 Id;
    Flags Meta;
    U32 Raw,Compressed,Crc;
    bool Valid(U32 Expected) const
    {
        return Id==Expected && Meta.IsValid() && Raw>=32u && Raw<(1u<<28)
            && Compressed>0u && Compressed<(1u<<28);
    }
};
struct Page
{
    U32 Raw,Compressed,Crc;
};
struct Texture
{
    U32 Magic,Version,W,H,Slices,Options;
    bool Gray() const {return (Options&2)!=0;}
    bool Srgb() const {return (Options&1)!=0;}
    bool Clamp() const {return (Options&4)!=0;}
    bool Precise() const {return (Options&8)!=0;}
    Size PageSize() const {return Size(W)*H*(Gray()?1:4);}
    bool Valid() const
    {
        return Magic==Surface && Version==SurfaceVersion && W>0 && W<=8192 && H>0 && H<=8192 &&
            Slices>=1 && Slices<256 && Options<16 && PageSize()*Slices<(1u<<30);
    }
};
static_assert(sizeof(Vertex)==56&&sizeof(Transform)==40&&sizeof(Sector)==36&&sizeof(MeshHeader)==24);
static_assert(sizeof(Texture)==24&&sizeof(Page)==12&&sizeof(Flags)==8);

struct Section
{
    U32 Mode=0,VertexCount=0,IndexCount=0;
    const Byte* Points=nullptr;
    const Byte* Corners=nullptr;
    Vertex At(U32 Id) const
    {
        Vertex V{};if(Id<VertexCount)std::memcpy(&V,Points+sizeof(V)*Id,sizeof(V));return V;
    }
    U32 Index(U32 I) const
    {
        U32 V=Invalid;if(I<IndexCount)std::memcpy(&V,Corners+sizeof(V)*I,sizeof(V));return V;
    }
};
struct Shape
{
    U32 Num=0;
    std::array<Section,8> Parts{};
    bool Decode(Reader In,U32 Mask)
    {
        Num=In.Read<U32>();
        if(!Num||Num>8)return false;
        U32 Found=0;
        for(U32 I=0;I<Num;++I)
        {
            auto& P=Parts[I];
            P.Mode=In.Read<U32>();
            P.VertexCount=In.Read<U32>();
            P.IndexCount=In.Read<U32>();
            if(!In.Valid || P.Mode>7 || (Found&(1u<<P.Mode)) || P.VertexCount<3 ||
               !P.IndexCount || P.IndexCount%3!=0 || P.VertexCount>2000000 || P.IndexCount>6000000)return false;
            P.Points=In.Block(sizeof(Vertex)*P.VertexCount);
            P.Corners=In.Block(sizeof(U32)*P.IndexCount);
            if(!In.Valid)return false;
            Found|=1u<<P.Mode;
            for(U32 J=0;J<P.VertexCount;++J)if(!P.At(J).Valid(P.Mode))return false;
            for(U32 J=0;J<P.IndexCount;++J)if(P.Index(J)>=P.VertexCount)return false;
        }
        return In.End() && Found==Mask;
    }
};
struct Index
{
    U32 Cell=0,Models=0,PayloadSize=0;
    std::vector<Flags> Assets;
    std::vector<Sector> Tiles;
    const Byte* Payload=nullptr; // storage owned by the game actor
    Reader Stream(const Sector& S) const
    {
        if(!Payload || Size(S.Offset)+S.Bytes>PayloadSize)return {nullptr,0,false};
        return {Payload+S.Offset,S.Bytes};
    }
    bool Decode(Reader In, U32 ComputedCrc)
    {
        if(In.Read<U32>()!=Placements || In.Read<U32>()!=WorldVersion)return false;
        Cell=In.Read<U32>();Models=In.Read<U32>();
        const U32 Count=In.Read<U32>(),Cells=In.Read<U32>();
        PayloadSize=In.Read<U32>();
        if(!In.Valid || Cell<2||Cell>2048 || !Models || Count<Models || Count>1000000 ||
           !Cells || Cells>1000000 || In.Remaining!=sizeof(Flags)*Count+sizeof(Sector)*Cells+PayloadSize+sizeof(U32))return false;
        Assets.resize(Count);
        for(auto& Meta:Assets)
        {
            Meta=In.Read<Flags>();
            if(!In.Valid||!Meta.IsValid())return false;
        }
        Tiles.resize(Cells);
        U32 Next=Models;Size Offset=0;
        for(auto& S:Tiles)
        {
            S=In.Read<Sector>();
            if(!In.Valid || S.First!=Next || S.Count>Count-Next || S.Offset!=Offset ||
               S.Lod<0 || S.Lod>4 || S.East< -10000 || S.East>10000 || S.South< -10000 || S.South>10000 ||
               (!S.Count && !S.Batches) || S.Batches>S.Instances ||
               S.Bytes!=Size(S.Batches)*8+Size(S.Instances)*sizeof(Transform))return false;
            Next+=S.Count;Offset+=S.Bytes;
        }
        if(Next!=Count || Offset!=PayloadSize)return false;
        Payload=In.Block(PayloadSize);
        if(ComputedCrc!=In.Read<U32>() || !In.End())return false;
        for(const auto& S:Tiles)
        {
            auto R=Stream(S);
            U32 Seen=0;
            for(U32 I=0;I<S.Batches;++I)
            {
                const U32 Model=R.Read<U32>(),Amount=R.Read<U32>();
                if(!R.Valid || Model>=Models || !Amount || Amount>S.Instances-Seen)return false;
                for(U32 K=0;K<Amount;++K)if(!R.Read<Transform>().Valid())return false;
                Seen+=Amount;
            }
            if(!R.End() || Seen!=S.Instances)return false;
        }
        return true;
    }
};
}
