#pragma once

#include "RubyWalk.h"
#include <algorithm>
#include <cmath>

namespace RubyMap
{
    using Point=HonglouWalk::Point;
    struct V
    {
        double X=0, Z=0;
        V operator+(V P) const { return {X+P.X,Z+P.Z}; }
        V operator-(V P) const { return {X-P.X,Z-P.Z}; }
        V operator*(double K) const { return {X*K,Z*K}; }
        V operator/(double K) const { return {X/K,Z/K}; }
        double Dot(V Q) const { return X*Q.X+Z*Q.Z; }
        double Length() const { return std::hypot(X,Z); }
        V Left() const { return {-Z,X}; }
        V Unit() const { return *this/std::max(1.e-12,Length()); }
        static V Pair(Point P) { return {P.X,P.Z}; }
    };

    struct R
    {
        double X=0, Z=0, W=0, H=0;
        V Center() const { return {X+.5*W,Z+.5*H}; }
        bool Contains(V P) const { return P.X>=X && P.X<=X+W && P.Z>=Z && P.Z<=Z+H; }
        bool Overlaps(const R& B) const { return X<B.X+B.W && B.X<X+W && Z<B.Z+B.H && B.Z<Z+H; }
        bool Encloses(const R& B) const { return B.X>=X && B.Z>=Z && B.X+B.W<=X+W && B.Z+B.H<=Z+H; }
        R Grow(double D) const { return {X-D,Z-D,W+2*D,H+2*D}; }
        static R Around(V C,double W,double H) { return {C.X-.5*W,C.Z-.5*H,W,H}; }
    };

    struct Footprint
    {
        V Center;
        double Width=0, Depth=0, Angle=0;
        int Layer=0;
        V Axis() const { return {std::cos(Angle),-std::sin(Angle)}; }
        bool Contains(V World,double Margin=0) const
        {
            const V Local=World-Center;
            const V A=Axis();
            return std::abs(Local.Dot(A)) <= .5*Width+Margin && std::abs(Local.Dot(A.Left())) <= .5*Depth+Margin;
        }
        bool Near(const R& Frame) const
        {
            const V A=Axis();
            const double W=std::abs(A.X)*Width+std::abs(A.Z)*Depth;
            const double H=std::abs(A.Z)*Width+std::abs(A.X)*Depth;
            return Frame.Overlaps(R::Around(Center,W,H));
        }
    };

    inline constexpr R Land{-736,-672,1472,1440};
    inline constexpr double MaxScale=54.;
    struct View
    {
        V Center{0.,48.};
        V Size{1020.,872.};
        double Zoom=2.28;
        int Layer=0;

        double Minimum() const
        {
            return std::clamp(std::min((Size.X-8.)/Land.W,(Size.Z-12.)/Land.H),.14,MaxScale);
        }
        V Pixel(V WorldPos) const { return (WorldPos-Center)*Zoom+Size*.5; }
        V World(V Local) const { return (Local-Size*.5)/Zoom+Center; }
        R Screen() const { return {0,0,Size.X,Size.Z}; }
        R Visible() const { return R::Around(Center,Size.X/Zoom,Size.Z/Zoom); }
        void Clamp()
        {
            Zoom=std::clamp(Zoom,Minimum(),MaxScale);
            if (Zoom<=Minimum()*1.02) { Center=Land.Center(); return; }
            const double MX=std::min(Land.W*.5,Size.X*.25/Zoom);
            const double MZ=std::min(Land.H*.5,Size.Z*.238/Zoom);
            Center.X=std::clamp(Center.X,Land.X+MX,Land.X+Land.W-MX);
            Center.Z=std::clamp(Center.Z,Land.Z+MZ,Land.Z+Land.H-MZ);
        }
        void Place(V Target,double Scale,int Storey)
        {
            Center=Target; Zoom=Scale; Layer=std::clamp(Storey,0,1); Clamp();
        }
        void Whole() { Place(Land.Center(),Minimum(),0); }
        void ZoomAt(V Local,double Ratio)
        {
            const V Anchor=World(Local);
            Zoom=std::clamp(Zoom*Ratio,Minimum(),MaxScale);
            Center=Center+(Anchor-World(Local));
            Clamp();
        }
        void Pan(V Delta) { Center=Center-Delta/Zoom; Clamp(); }
        void Follow(const std::vector<Point>& Route)
        {
            if (Route.empty()) { return; }
            double X0=Route.front().X, X1=X0, Z0=Route.front().Z, Z1=Z0;
            for (const Point P : Route)
            {
                X0=std::min(X0,P.X); X1=std::max(X1,P.X);
                Z0=std::min(Z0,P.Z); Z1=std::max(Z1,P.Z);
            }
            Place({(X0+X1)*.5,(Z0+Z1)*.5},std::min((Size.X-158.)/std::max(14.,X1-X0),
                (Size.Z-166.)/std::max(12.,Z1-Z0)),Route.front().Level);
        }
    };

    // Intersect a screen-space segment with the visible frame before submitting
    // long routes to Slate. Retain the original segment's heading and order.
    inline bool Clip(const R& Rect,V& A,V& B)
    {
        const V Delta=B-A;
        double Lo=0.,Hi=1.;
        const auto Edge=[&](double P,double Q)
        {
            if (std::abs(P)<1e-11) { return Q>=0; }
            const double K=Q/P;
            if (P<0.) { Lo=std::max(Lo,K); }
            else { Hi=std::min(Hi,K); }
            return Lo<=Hi;
        };
        if (!Edge(-Delta.X,A.X-Rect.X) || !Edge(Delta.X,Rect.X+Rect.W-A.X) ||
            !Edge(-Delta.Z,A.Z-Rect.Z) || !Edge(Delta.Z,Rect.Z+Rect.H-A.Z)) { return false; }
        B=A+Delta*Hi;
        A=A+Delta*Lo;
        return true;
    }
}
