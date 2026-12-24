#include "RubyWalk.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <queue>
#include <utility>

namespace HonglouWalk {
namespace Detail {
constexpr double Tau=6.28318530717958647692;
constexpr double Human=1.619;
constexpr double Weights[]={1.,2.45,1.24,1.,1.025,1.15,1.04,1.,1.08};
double Wrap(double a) { return a-Tau*std::floor((a+Tau*.5)/Tau); }
double Sq(double v) { return v*v; }
double D2(Point a,Point b) { return Sq(a.X-b.X)+Sq(a.Z-b.Z); }
double Dist(Point a,Point b) { return std::sqrt(D2(a,b)); }
Point Interpolate(Point a,Point b,double t) {
    return {a.X+(b.X-a.X)*t,a.Z+(b.Z-a.Z)*t,a.Level};
}
double ToSegment(Point p,Point a,Point b) {
    const double d=D2(a,b);
    if (d<=0.) return Dist(p,a);
    const double t=((p.X-a.X)*(b.X-a.X)+(p.Z-a.Z)*(b.Z-a.Z))/d;
    return Dist(p,Interpolate(a,b,std::clamp(t,0.,1.)));
}
std::uint32_t Word(const std::uint8_t* p) {
    return std::uint32_t(p[0])+(std::uint32_t(p[1])<<8)+(std::uint32_t(p[2])<<16)+(std::uint32_t(p[3])<<24);
}
struct Rect {
    int Left,Top,Right,Bottom,Material,Level;
    double X() const {return (Left+Right)*.5;}
    double Z() const {return (Top+Bottom)*.5;}
};
struct Edge {int Dest; double Cost;};
struct Record {double Cost=0.; int Previous=-1; std::uint32_t Seen=0;};
struct Frontier {
    double Estimate,Cost;
    int Id;
    bool operator<(const Frontier& b) const {
        if (Estimate!=b.Estimate) return Estimate>b.Estimate;
        if (Cost!=b.Cost) return Cost<b.Cost;
        return Id>b.Id;
    }
};
}
using namespace Detail;

struct Navigator::Impl {
    Grid G;
    std::string Failure;
    std::vector<std::uint8_t> Layer[2];
    std::vector<Rect> Boxes;
    std::vector<std::vector<int>> Regions;
    std::vector<int> Offset;
    std::vector<Edge> Links;
    std::vector<Record> Records;
    std::size_t Count=0;
    std::uint32_t Generation=0;
    Pose S;
    Goal Current;
    std::vector<Point> Path;
    std::vector<double> Tails;
    std::vector<Goal> Queue;
    std::deque<Goal> Arrivals;
    std::size_t Next=0;
    std::uint64_t Version=0;
    double Left=0.,Grace=0.,Linger=0.,Still=0.,Lost=0.,Lock=0.,Facing=0.,Aim=0.;
    bool Auto=false;
    struct Camera {
        bool Controlled=false, Enabled=false, Inside=false, Side=false, HasHeading=false, First=false;
        double Manual=0., Reset=0., Aim=0., Basis=0., Last=0., Hold=0., Ease=0.;
        double PrevRight=0., PrevForward=0.;
        bool AlignRoute() const { return !Controlled || (Enabled && Manual<=0.); }
    } View;
    void AdjustCamera(Point prior,double right,double forward,double dt);
    void AdvanceCamera(double dt);

    int Bin(int x,int z,int level) const {
        return x/G.Stride+(z/G.Stride+level*(G.Height/G.Stride))*(G.Width/G.Stride);
    }
    double GX(Point p) const {return (p.X-G.X0)*G.Resolution;}
    double GZ(Point p) const {return (p.Z-G.Z0)*G.Resolution;}
    bool Inside(Point p) const {
        return Count && p.Level>=0 && p.Level<=1 && GX(p)>=0. && GX(p)<G.Width && GZ(p)>=0. && GZ(p)<G.Height;
    }
    std::uint16_t Cell(int x,int z,int level) const {
        const auto* raw=&Layer[level][2*(x+z*G.Width)];
        return static_cast<std::uint16_t>(raw[0]|(raw[1]<<8));
    }
    std::uint16_t Code(Point p) const {
        if (!Inside(p)) return 0;
        return Cell(static_cast<int>(GX(p)),static_cast<int>(GZ(p)),p.Level);
    }
    int Node(Point p) const {
        if (!Inside(p)) return -1;
        int x=static_cast<int>(GX(p)),z=static_cast<int>(GZ(p));
        for (int i:Regions[Bin(x,z,p.Level)]) {
            const Rect& r=Boxes[i];
            if (x>=r.Left && x<r.Right && z>=r.Top && z<r.Bottom) return i;
        }
        return -1;
    }
    bool Step(int a,int b) const {
        return a && b && std::abs((a&4095)-(b&4095))<=G.Step;
    }
    double Heuristic(int a,int b) const {
        return std::sqrt(Sq(Boxes[a].X()-Boxes[b].X())+Sq(Boxes[a].Z()-Boxes[b].Z()));
    }
    bool Cross(Point a,Point b) const {
        if (a.Level==b.Level || a.X!=b.X || a.Z!=b.Z || !Step(Code(a),Code(b))) return false;
        int u=Node(a),v=Node(b);
        if (u<0 || v<0) return false;
        for (int j=Offset[u];j<Offset[u+1];++j) if (Links[j].Dest==v) return true;
        return false;
    }
    bool Read(const std::uint8_t* data,std::size_t size,const Inflate& unpack);
    bool ClearLine(Point a,Point b,bool road=false) const;
    std::vector<int> Search(int src,int dst);
    std::vector<Point> Corridor(Point a,Point b,const std::vector<int>& ids) const;
    std::vector<Point> Simplify(const std::vector<Point>& line) const;
    void Install(std::vector<Point> line,Goal goal,bool follow);
    void Arrive(Navigator& nav);
    bool Take(Navigator& nav,Point q,bool allowSwitch);
    void Push(Navigator& nav,double dx,double dz);
    void AutoStep(Navigator& nav,double dt,bool fast);
    void Progress(Navigator& nav,double dt);
    void Turn(double yaw,double dt,double rate,double limit);
    void UpdateRemaining();
};


bool Navigator::Impl::Read(const std::uint8_t* data,std::size_t size,const Inflate& unpack) {
    const auto fail=[this](const char* text){ Failure=text; return false; };
    if (!data || !unpack || size<36) return fail("Missing paths.hb or inflater");
    if (!std::isfinite(G.X0) || !std::isfinite(G.Z0) ||
        G.Width<1 || G.Width>32768 || G.Height<1 || G.Height>32768 ||
        G.Width*G.Height>67108864 || G.Resolution<1 || G.Resolution>2048 ||
        G.Zero<0 || G.Zero>4095 || G.Step<0 || G.Step>4095 ||
        G.Stride<1 || G.Width%G.Stride || G.Height%G.Stride ||
        (G.Width/G.Stride)*(G.Height/G.Stride)>1048576) return fail("Invalid walk grid");
    const auto block=[&](std::vector<std::uint8_t>& out,std::size_t exact,std::size_t unit) {
        if (size<8) return false;
        const auto n=Word(data),raw=Word(data+4);
        data+=8;size-=8;
        if (!n || n>size || (exact && raw!=exact) || raw%unit || raw>134217728u) return false;
        out.resize(raw);
        if (!unpack(out.data(),raw,data,n)) return false;
        data+=n;size-=n;
        return true;
    };
    for (auto& layer:Layer)
        if (!block(layer,2u*G.Width*G.Height,2)) return fail("Invalid 16-bit field");
    std::vector<std::uint8_t> rect,arcs;
    if (!block(rect,0,24) || !block(arcs,0,8) || size<4) return fail("Invalid graph stream");
    const auto n=Word(data);
    if (!n || size!=4u+std::size_t(n) || rect.size()/24!=n) return fail("Invalid component count");
    const auto* linked=data+4;
    Boxes.reserve(n);
    Regions.resize(2*(G.Width/G.Stride)*(G.Height/G.Stride));
    for (std::uint32_t i=0;i<n;++i) {
        const auto* bytes=&rect[i*24];
        Rect r{int(Word(bytes)),int(Word(bytes+4)),int(Word(bytes+8)),int(Word(bytes+12)),
               int(Word(bytes+16)>>12),int(Word(bytes+20))};
        if (r.Left<0 || r.Top<0 || r.Left>=r.Right || r.Top>=r.Bottom ||
            r.Right>G.Width || r.Bottom>G.Height || r.Level<0 || r.Level>1 ||
            r.Material<1 || r.Material>8 || Bin(r.Left,r.Top,r.Level)!=Bin(r.Right-1,r.Bottom-1,r.Level) ||
            Word(bytes+16)!=Cell(r.Left,r.Top,r.Level)) return fail("Invalid walk rectangle");
        Boxes.push_back(r);
        if (linked[i]) {
            Regions[Bin(r.Left,r.Top,r.Level)].push_back(int(i));
            ++Count;
        }
    }
    if (!Count) return fail("Empty main component");
    Offset.resize(n+1);
    for (std::size_t j=0;j<arcs.size();j+=8) {
        const auto a=Word(&arcs[j]),b=Word(&arcs[j+4]);
        if (a>=n || b>=n || a==b || bool(linked[a])!=bool(linked[b])) return fail("Invalid graph indices");
        if (!linked[a]) continue;
        const Rect& r=Boxes[a];const Rect& s=Boxes[b];
        const int w=std::min(r.Right,s.Right)-std::max(r.Left,s.Left);
        const int d=std::min(r.Bottom,s.Bottom)-std::max(r.Top,s.Top);
        if (r.Level==s.Level ? !((w==0 && d>0)||(d==0 && w>0)) : w<=0 || d<=0)
            return fail("Invalid portal geometry");
        ++Offset[a+1];++Offset[b+1];
    }
    for (std::uint32_t i=0;i<n;++i) Offset[i+1]+=Offset[i];
    Links.resize(Offset.back());
    auto positions=Offset;
    for (std::size_t j=0;j<arcs.size();j+=8) {
        const int a=int(Word(&arcs[j])),b=int(Word(&arcs[j+4]));
        if (!linked[a]) continue;
        const double weight=Heuristic(a,b);
        Links[positions[a]++]={b,weight*Weights[Boxes[b].Material]};
        Links[positions[b]++]={a,weight*Weights[Boxes[a].Material]};
    }
    Records.resize(n);
    return true;
}
Navigator::Navigator(): Core(std::make_unique<Impl>()) {}
Navigator::~Navigator()=default;
bool Navigator::Load(const std::uint8_t* data,std::size_t size,Inflate inflate,Grid grid) {
    auto tmp=std::make_unique<Impl>();
    tmp->G=grid;
    if (!tmp->Read(data,size,inflate)) {Core->Failure=tmp->Failure;return false;}
    Core.swap(tmp);
    if (!Reset()) {
        for (const auto& region:Core->Regions) {
            if (region.empty()) continue;
            const auto& r=Core->Boxes[region.front()];
            Reset({grid.X0+r.X()/grid.Resolution,grid.Z0+r.Z()/grid.Resolution,r.Level});
            break;
        }
    }
    return true;
}
bool Navigator::Ready() const {return Core->Count!=0;}
const std::string& Navigator::Error() const {return Core->Failure;}
std::size_t Navigator::AreaCount() const {return Core->Count;}
Ground Navigator::Sample(Point p) const {
    const auto code=Core->Code(p);
    return {double((code&4095)-Core->G.Zero)/64.,code>>12,Core->Node(p),code};
}
bool Navigator::Walkable(Point p) const {return Core->Code(p)!=0 && Core->Node(p)>=0;}
int Navigator::NodeAt(Point p) const {return Core->Node(p);}
int Navigator::Surface(Point p) const {return Core->Code(p)>>12;}
double Navigator::Height(Point p) const {return double((Core->Code(p)&4095)-Core->G.Zero)/64.;}
const char* Navigator::Zone(Point p) {
    if (p.X>484.) return "仙境";
    if (p.X>=-204. && p.X<=204. && p.Z>=-246. && p.Z<=88.) return "大觀園";
    if (p.X>=-266. && p.X<=-12. && p.Z>=96. && p.Z<=331.) return "榮國府";
    if (p.X>=12. && p.X<=207. && p.Z>=96. && p.Z<=331.) return "寧國府";
    if (std::abs(p.X)<459. && p.Z>-268. && p.Z<467.) return "京城";
    if (p.Z<=-268. && std::abs(p.X)<465.) return "京郊";
    return "";
}

std::optional<Point> Navigator::Nearest(Point p,double radius) const {
    if (Walkable(p)) return p;
    if (!Ready() || !std::isfinite(p.X) || !std::isfinite(p.Z) ||
        !std::isfinite(radius) || radius<=0. || p.Level<0 || p.Level>1) return {};
    const auto& g=Core->G;
    auto bound=[](double v,int limit){return int(std::clamp(v,0.,double(limit)));};
    const double r=std::ceil(radius*g.Resolution);
    const double x=std::floor(Core->GX(p)),z=std::floor(Core->GZ(p));
    if (!std::isfinite(r) || !std::isfinite(x) || !std::isfinite(z)) return {};
    int firstX=bound(x-r,g.Width),firstZ=bound(z-r,g.Height);
    int lastX=bound(x+r+1,g.Width),lastZ=bound(z+r+1,g.Height);
    std::optional<Point> nearest;
    double best=Sq(radius);
    for (int j=firstZ;j<lastZ;++j) for (int i=firstX;i<lastX;++i) {
        Point q{g.X0+(i+.5)/g.Resolution,g.Z0+(j+.5)/g.Resolution,p.Level};
        const double d=D2(p,q);
        if (d<best && Walkable(q)) {nearest=q;best=d;}
    }
    return nearest;
}
// Segment traversal, not sampled rays. On an exact corner both orthogonal
// sequences are legal only if both individual edges permit the height change.
bool Navigator::Impl::ClearLine(Point a,Point b,bool road) const {
    if (a.Level!=b.Level || !Inside(a) || !Inside(b)) return false;
    const double x=GX(a),z=GZ(a),u=GX(b),v=GZ(b);
    int i=int(x),j=int(z),endX=int(u),endZ=int(v);
    int prev=Cell(i,j,a.Level);
    if (!prev) return false;
    const int dx=u>x?1:-1,dz=v>z?1:-1;
    const double ax=std::abs(u-x),az=std::abs(v-z);
    int grass=0;
    const auto accept=[&](int next){
        if (!Step(prev,next) || (road && (next>>12)==1 && ++grass>5)) return false;
        prev=next;
        return true;
    };
    while (i!=endX || j!=endZ) {
        // Multiplication avoids a long run of rounding errors on grid diagonals.
        const double tx=(dx>0 ? (i+1)-x : x-i)*az;
        const double tz=(dz>0 ? (j+1)-z : z-j)*ax;
        if (i!=endX && j!=endZ && tx==tz) {
            const int diagonal=Cell(i+dx,j+dz,a.Level);
            int orthogonal=Cell(i,j+dz,a.Level);
            if (!Step(prev,orthogonal) || !Step(orthogonal,diagonal)) orthogonal=Cell(i+dx,j,a.Level);
            if (!accept(orthogonal) || !accept(diagonal)) return false;
            i+=dx;j+=dz;
        } else {
            if (i!=endX && (j==endZ || tx<tz)) i+=dx;
            else j+=dz;
            if (!accept(Cell(i,j,a.Level))) return false;
        }
    }
    return true;
}
bool Navigator::Visible(Point a,Point b,bool preferRoad) const {
    return Core->ClearLine(a,b,preferRoad);
}
Point Navigator::CameraPoint(Point anchor,Point desired) const {
    if (!Walkable(anchor)) {
        auto q=Nearest(anchor);
        if (!q) return anchor;
        anchor=*q;
    }
    if (desired.Level!=anchor.Level || !std::isfinite(desired.X) || !std::isfinite(desired.Z)) return anchor;
    if (Visible(anchor,desired)) return desired;
    Point safe=anchor;
    for (int j=0;j<17;++j) {
        const Point middle=Interpolate(safe,desired,.5);
        if (Visible(anchor,middle)) safe=middle;
        else desired=middle;
    }
    return safe;
}

std::vector<int> Navigator::Impl::Search(int src,int dst) {
    if (++Generation==0) {
        for (auto& r:Records) r.Seen=0;
        Generation=1;
    }
    std::priority_queue<Frontier> open;
    Records[src]={0.,-1,Generation};
    open.push({Heuristic(src,dst),0.,src});
    while (!open.empty()) {
        const auto item=open.top();open.pop();
        if (item.Cost>Records[item.Id].Cost) continue;
        if (item.Id==dst) {
            std::vector<int> ids;
            for (int v=dst;v!=-1;v=Records[v].Previous) ids.push_back(v);
            std::reverse(ids.begin(),ids.end());
            return ids;
        }
        for (int i=Offset[item.Id];i<Offset[item.Id+1];++i) {
            const auto& edge=Links[i];
            auto& r=Records[edge.Dest];
            const double cost=item.Cost+edge.Cost;
            if (r.Seen==Generation && cost>=r.Cost) continue;
            r={cost,item.Id,Generation};
            open.push({cost+Heuristic(edge.Dest,dst),cost,edge.Dest});
        }
    }
    return {};
}
std::vector<Point> Navigator::Impl::Corridor(Point a,Point b,const std::vector<int>& ids) const {
    if (ids.empty()) return {};
    std::vector<Point> result{a};
    result.reserve(ids.size()*2);
    auto midpoint=[](int lo,int hi) {
        return lo==hi ? double(lo) : (lo+.5+(hi-lo-1)/2);
    };
    for (std::size_t i=1;i<ids.size();++i) {
        const Rect& r=Boxes[ids[i-1]];const Rect& s=Boxes[ids[i]];
        int x=std::max(r.Left,s.Left),z=std::max(r.Top,s.Top);
        int lastX=std::min(r.Right,s.Right),lastZ=std::min(r.Bottom,s.Bottom);
        const double e=G.X0+midpoint(x,lastX)/G.Resolution;
        const double n=G.Z0+midpoint(z,lastZ)/G.Resolution;
        const double dx=x==lastX ? (s.Left==x?.5:-.5)/G.Resolution : 0.;
        const double dz=z==lastZ ? (s.Top==z?.5:-.5)/G.Resolution : 0.;
        const Point p{e-dx,n-dz,r.Level};
        if (result.back()!=p) result.push_back(p);
        result.push_back({e+dx,n+dz,s.Level});
    }
    if (result.back()!=b) result.push_back(b);
    return result;
}

std::vector<Point> Navigator::Impl::Simplify(const std::vector<Point>& line) const {
    if (line.size()<3) return line;
    std::vector<Point> result{line.front()};
    for (std::size_t i=0;i+1<line.size();) {
        const Point a=line[i];
        std::size_t far=i+1;
        if (a.Level==line[far].Level) {
            const bool road=(Code(a)>>12)>=2;
            auto canReach=[&](std::size_t j) {
                return ClearLine(a,line[j],road && (Code(line[j])>>12)>=2);
            };
            std::size_t end=far;
            while (end+1<line.size() && line[end+1].Level==a.Level &&
                   end-i<42 && D2(a,line[end+1])<1024.) ++end;
            if (end>far && canReach(end)) far=end;
            else while (end>far+1) {
                const std::size_t mid=(far+end)/2;
                if (canReach(mid)) far=mid;
                else end=mid;
            }
        }
        if (result.back()!=line[far]) result.push_back(line[far]);
        i=far;
    }
    return result;
}
std::vector<Point> Navigator::Route(Point a,Point b,bool smooth) {
    const int src=NodeAt(a),dst=NodeAt(b);
    if (src<0 || dst<0) return {};
    if (a==b) return {a};
    const bool direct=D2(a,b)<16. && Visible(a,b);
    auto route=direct?std::vector<Point>{a,b}:Core->Corridor(a,b,Core->Search(src,dst));
    if (smooth && !direct) route=Core->Simplify(route);
    if (smooth && ShapePassages && route.size()>1) ShapePassages(route,*this);
    if (Audit(route)!=-1) return {};
    return route;
}
int Navigator::Audit(const std::vector<Point>& line) const {
    if (line.empty() || !Walkable(line.front())) return 0;
    for (std::size_t j=1;j<line.size();++j) {
        const auto a=line[j-1],b=line[j];
        if (!(a.Level==b.Level ? Visible(a,b) : Core->Cross(a,b))) return int(j);
    }
    return -1;
}
double Navigator::Length(const std::vector<Point>& line) {
    double result=0.;
    for (std::size_t i=1;i<line.size();++i) result+=Dist(line[i-1],line[i]);
    return result;
}
const Pose& Navigator::State() const {return Core->S;}
bool Navigator::Reset(Point p,double yaw,double pitch) {
    if (!Walkable(p) || !std::isfinite(yaw) || !std::isfinite(pitch)) return false;
    Clear();
    auto& s=Core->S;
    const auto km=s.DistanceKm;
    s={};
    s.At=p;s.DistanceKm=km;
    s.Foot=Height(p);s.EyeX=p.X;s.EyeY=s.Foot+Human;s.EyeZ=p.Z;
    s.Surface=Surface(p);
    Core->Grace=0.;Core->View={};
    SetLook(yaw,pitch);
    return true;
}
void Navigator::SetDistanceKm(double km) {
    if (std::isfinite(km)) Core->S.DistanceKm=std::max(0.,km);
}
void Navigator::CameraMode(bool walking,bool assist,bool indoors,bool firstPerson) {
    auto& c=Core->View;
    if (c.Controlled!=walking || c.Enabled!=(walking && assist) || c.First!=firstPerson) {
        c.Side=false;c.Hold=c.Reset=c.Manual=c.Ease=0.;
        c.PrevRight=c.PrevForward=0.;
        if (!walking || !assist) Core->Facing=0.;
    }
    c.Controlled=walking;c.Enabled=walking && assist;c.Inside=indoors;c.First=firstPerson;
}
bool Navigator::Tracking() const {
    const auto& v=Core->View;
    return v.Enabled && v.Manual<=0.;
}
Point Navigator::Sight(double metres) const {
    const Point start=State().At;
    Point p=start;
    for(std::size_t j=Cursor();j<Waypoints().size() && metres>.0001;++j) {
        const Point next=Waypoints()[j];
        if (next.Level!=start.Level)break;
        const double span=Dist(p,next);
        if (span<.0001)continue;
        const Point to=span>metres?Interpolate(p,next,metres/span):next;
        if (!Visible(start,to)) {
            // Keep the corner in frame until its far side is actually in view.
            double lo=0.,hi=1.;
            for(int k=0;k<6;++k) {
                const double t=(lo+hi)*.5;
                if(Visible(start,Interpolate(p,to,t)))lo=t;else hi=t;
            }
            return Interpolate(p,to,lo);
        }
        // At a hairpin the next branch may end behind the camera. Aim for
        // the turn until the traveller is on the other side of its apex.
        if(D2(start,to)<D2(start,p)*.60)break;
        metres-=span;p=to;
    }
    return p;
}
void Navigator::CentreView() {
    auto& c=Core->View;
    c.Aim=c.HasHeading && !c.First?c.Last:Core->S.Yaw;
    if (Following() && Cursor()<Waypoints().size()) {
        const auto& q=Waypoints()[Cursor()];
        const auto& p=State().At;
        if (Dist(p,q)>.04)c.Aim=std::atan2(p.X-q.X,p.Z-q.Z);
    }
    c.Reset=.85;c.Manual=0.;Core->Facing=0.;
}
void Navigator::Look(double dx,double dy) {
    if (Core->View.Controlled && std::isfinite(dx) && std::isfinite(dy) && std::abs(dx)+std::abs(dy)>.00001) {
        auto& v=Core->View;
        v.Manual=2.25;v.Reset=v.Ease=0.;v.Side=false;
    }
    if (std::abs(dx)+std::abs(dy)>.00001) Core->Facing=0.;
    SetLook(Core->S.Yaw-dx,Core->S.Pitch-dy);
}
void Navigator::SetLook(double yaw,double pitch) {
    if (!std::isfinite(yaw) || !std::isfinite(pitch)) return;
    Core->S.Yaw=Wrap(yaw);
    Core->S.Pitch=std::clamp(pitch,-1.421,1.424);
}
void Navigator::Clear() {
    auto& c=*Core;
    c.Path.clear();c.Queue.clear();c.Tails.clear();c.Arrivals.clear();
    c.Next=0;c.Current={};c.Auto=false;
    c.Left=c.Facing=c.Linger=c.Still=c.Lock=c.Lost=0.;
    ++c.Version;
}
void Navigator::Impl::Install(std::vector<Point> line,Goal goal,bool follow) {
    Current=goal;Auto=follow;Next=1;
    Path=std::move(line);
    Tails.assign(Path.size(),0.);
    for (std::size_t j=Path.size();j>1;--j)
        Tails[j-2]=Tails[j-1]+Dist(Path[j-2],Path[j-1]);
    Lost=Still=0.;Left=Tails[0];++Version;
}
void Navigator::Impl::Arrive(Navigator& nav) {
    do {
        Arrivals.push_back(Current);
        if (Auto && Current.Id>=0 && View.AlignRoute()) {
            Aim=Current.Yaw;Facing=.97;
            View.HasHeading=true;View.Last=Aim;
        }
        ++Version;
        Left=0.;Next=0;Path.clear();Tails.clear();
        if (Queue.empty()) {
            Current={};Auto=false;
            return;
        }
        Goal next=Queue.front();
        auto line=nav.Route(S.At,next.At);
        if (line.empty()) {
            Auto=false;
            Failure="Cannot reach next tour stop";
            return;
        }
        Queue.erase(Queue.begin());
        Install(std::move(line),next,Auto);
        Linger=1.21;
    } while (Path.size()==1);
}
bool Navigator::SetRoute(std::vector<Point> line,Goal goal,bool follow) {
    if (line.empty() || line.front()!=Core->S.At || line.back()!=goal.At ||
        !std::isfinite(goal.Yaw) || Audit(line)>=0) return false;
    Clear();
    Core->Failure.clear();
    Core->Install(std::move(line),goal,follow);
    if (Core->Path.size()==1) Core->Arrive(*this);
    return true;
}
bool Navigator::SetGoal(Goal goal,bool follow) {
    return SetRoute(Route(Core->S.At,goal.At),goal,follow);
}
bool Navigator::SetTour(std::vector<Goal> goals,bool follow) {
    if (goals.empty()) return false;
    for (const Goal& goal:goals)
        if (!Walkable(goal.At) || !std::isfinite(goal.Yaw)) return false;
    const Goal first=goals.front();
    auto line=Route(Core->S.At,first.At);
    if (line.empty()) return false;
    Clear();
    Core->Failure.clear();
    goals.erase(goals.begin());
    Core->Queue=std::move(goals);
    Core->Install(std::move(line),first,follow);
    if (Core->Path.size()==1) Core->Arrive(*this);
    return true;
}

bool Navigator::Recalculate() {
    if (!HasRoute()) return false;
    auto line=Route(Core->S.At,Core->Current.At);
    Core->Lock=.56;
    if (line.empty()) {Core->Auto=false;Core->Failure="No route from current position";return false;}
    Core->Failure.clear();
    Core->Install(std::move(line),Core->Current,Core->Auto);
    if (Core->Path.size()==1) Core->Arrive(*this);
    return true;
}
bool Navigator::HasRoute() const {return Core->Next<Core->Path.size();}
bool Navigator::Following() const {return Core->Auto;}
bool Navigator::Follow(bool enabled) {
    if (enabled && !HasRoute()) return false;
    Core->Auto=enabled;
    return !enabled || Recalculate();
}
const std::vector<Point>& Navigator::Waypoints() const {return Core->Path;}
std::size_t Navigator::Cursor() const {return Core->Next;}
double Navigator::Remaining() const {return Core->Left;}
std::uint64_t Navigator::Revision() const {return Core->Version;}
const Goal& Navigator::Target() const {return Core->Current;}
const std::vector<Goal>& Navigator::Stops() const {return Core->Queue;}
std::optional<Portal> Navigator::NextPortal() const {
    Point p=Core->S.At;
    double distance=0.;
    for (std::size_t i=Core->Next;i<Core->Path.size();++i) {
        Point q=Core->Path[i];
        distance+=Dist(p,q);
        if (q.Level!=p.Level) return Portal{{q.X,q.Z,p.Level},q,distance};
        p=q;
    }
    return {};
}
std::vector<Point> Navigator::Trail() const {
    std::vector<Point> result{Core->S.At};
    if (HasRoute()) result.insert(result.end(),Core->Path.begin()+Core->Next,Core->Path.end());
    return result;
}
bool Navigator::PopArrival(Goal& goal) {
    if (Core->Arrivals.empty()) return false;
    goal=Core->Arrivals.front();Core->Arrivals.pop_front();return true;
}
void Navigator::Impl::UpdateRemaining() {
    Left=Next<Path.size() ? Dist(S.At,Path[Next])+Tails[Next] : 0.;
}
void Navigator::Impl::Progress(Navigator& nav,double dt) {
    Lock=std::max(0.,Lock-dt);
    if (!nav.HasRoute()) return;
    if (Auto) {UpdateRemaining();return;}
    const Point p=S.At;
    const double d=Dist(p,Current.At);
    if (d<.886 && ClearLine(p,Current.At)) {Arrive(nav);return;}
    while (Next<Path.size()) {
        const Point q=Path[Next];
        if (p.Level==q.Level && Dist(p,q)<.892) {++Next;continue;}
        if (Next+1<Path.size() && p.Level==Path[Next+1].Level &&
            D2(q,Path[Next+1])==0. && Dist(p,q)<1.13) {Next+=2;continue;}
        break;
    }
    if (Next==Path.size()) {
        if (d<1.24 && ClearLine(p,Current.At)) Arrive(nav);
        else {--Next;nav.Recalculate();}
        return;
    }
    const auto a=Path[Next-1],b=Path[Next];
    const double dist=ToSegment(p,a,b);
    if (dist>1.85 || (p.Level==b.Level && !ClearLine(p,b) && Dist(p,a)>.84)) Lost+=dt;
    else if (dist<1.) Lost=0.;
    if (Lost>.25 && Lock<=0.) nav.Recalculate();
    UpdateRemaining();
}
bool Navigator::Impl::Take(Navigator& nav,Point q,bool allowSwitch) {
    const Point a=S.At;
    const auto ac=Code(a),bc=Code(q);
    bool valid=false;
    if (a.Level!=q.Level) valid=Cross(a,q);
    else {
        if (int(GX(a))!=int(GX(q)) && int(GZ(a))!=int(GZ(q))) {
            auto c=Code({q.X,a.Z,a.Level}),d=Code({a.X,q.Z,a.Level});
            valid=(Step(ac,c)&&Step(c,bc)) || (Step(ac,d)&&Step(d,bc));
        } else valid=Step(ac,bc);
        if (!valid && allowSwitch && (ac>>12)==8) {
            const Point landing{a.X,a.Z,1-a.Level};
            q.Level=landing.Level;
            valid=Cross(a,landing) && Step(Code(landing),Code(q)) && Step(ac,Code(q));
        }
    }
    if (!valid) return false;
    if (nav.Blocking) {
        const int id=nav.Blocking(q);
        if (id>=0) {S.Blocked=id;return false;}
    }
    // Manual walking also has to respect a swinging leaf away from the door
    // plane. Allow escape when a moving panel already overlaps the walker.
    if(allowSwitch && nav.PanelBetween && nav.PanelBetween(a,q,.105)
        && !nav.PanelBetween(a,a,.105))return false;
    S.At=q;
    return true;
}
void Navigator::Impl::Push(Navigator& nav,double dx,double dz) {
    const double length=std::sqrt(dx*dx+dz*dz);
    if (length<.00001) return;
    const int n=int(std::ceil(length*std::max(1./.089,G.Resolution*2.)));
    dx/=n;dz/=n;
    for (int j=0;j<n;++j) {
        const Point p=S.At;
        if (Take(nav,{p.X+dx,p.Z+dz,p.Level},true)) continue;
        Point x{p.X+dx,p.Z,p.Level},z{p.X,p.Z+dz,p.Level};
        if (std::abs(dz)>std::abs(dx)) std::swap(x,z);
        if (D2(x,p)>1e-8 && Take(nav,x,true)) continue;
        if (D2(z,p)>1e-8) Take(nav,z,true);
    }
}
void Navigator::Impl::Turn(double yaw,double dt,double rate,double limit) {
    const double d=Wrap(yaw-S.Yaw)*(1.-std::exp(-dt*rate));
    S.Yaw=Wrap(S.Yaw+std::clamp(d,-dt*limit,dt*limit));
}

void Navigator::Impl::AutoStep(Navigator& nav,double dt,bool fast) {
    if (Linger>0. || !nav.HasRoute()) return;
    auto request=[&](int id) {
        if (id>=0 && nav.OpenDoor && Grace<=0. && nav.OpenDoor(id)) Grace=.63;
    };
    if (Grace<=0. && nav.DoorAhead && nav.OpenDoor) {
        Point a=S.At;
        double look=fast?3.68:2.55;
        for (std::size_t j=Next;j<std::min(Next+6,Path.size()) && look>.0001;++j) {
            const Point b=Path[j];
            if (b.Level!=a.Level) break;
            const double length=Dist(a,b);
            if (length<.00001) continue;
            const int id=nav.DoorAhead(a,length<=look?b:Interpolate(a,b,look/length));
            if (id>=0) {request(id);break;}
            look-=length;a=b;
        }
    }
    double step=std::min(.277,dt*(fast?6.36:2.79));
    bool aligned=false;
    for (int pass=0;step>.00003 && Next<Path.size() && pass<24;++pass) {
        const Point q=Path[Next],p=S.At;
        const double amount=Dist(p,q);
        if (amount>.00008 && !aligned && View.AlignRoute()) {
            Point bearing=nav.Sight(fast?3.28:2.05);
            if(D2(p,bearing)<1.e-8)bearing=q;
            const double yaw=std::atan2(p.X-bearing.X,p.Z-bearing.Z);
            const bool reset=View.Reset>0.;
            const double speed=reset?5.15:(View.Inside?2.81:3.18);
            Turn(yaw,dt,reset?10.2:8.15,speed);
            const double horizon=View.Controlled?(View.First?-.042:(View.Inside?.016:.007)):-.048;
            const double tiltRate=reset?2.7:.84;
            S.Pitch+=std::clamp((horizon-S.Pitch)*(1.-std::exp(-dt*(reset?9.5:3.4))),-tiltRate*dt,tiltRate*dt);
            if(View.Controlled) {
                // Near a blind bend, finish turning before advancing out of view.
                // Do not slow a traveller who has deliberately turned to look around.
                const double error=std::abs(Wrap(yaw-S.Yaw));
                step*=std::clamp((1.31-error)/.94,0.,1.);
                if(step<.00003)return;
            }
            aligned=true;
        }
        double n=std::min({.081,.5/G.Resolution,step,amount});
        const Point dest=amount<=n ? q : Interpolate(p,q,n/amount);
        if (!Take(nav,dest,false)) {
            if (S.Blocked>=0) {request(S.Blocked);Still=0.;return;}
            Still+=dt;
            if (Still>.36) {nav.Recalculate();Still=0.;}
            return;
        }
        Still=0.;
        step-=n;
        if (amount<=n) ++Next;
    }
    if (Next==Path.size()) {
        if (Current.At.Level==S.At.Level && Dist(S.At,Current.At)<.15) Arrive(nav);
        else {--Next;nav.Recalculate();}
    }
}
void Navigator::Impl::AdvanceCamera(double dt) {
    auto& v=View;
    v.Manual=std::max(0.,v.Manual-dt);
    if (v.Reset>0.) {
        if(!Auto || !v.AlignRoute()) {
            Turn(v.Aim,dt,10.2,5.15);
            S.Pitch+=std::clamp(((v.First?0.:(v.Inside?.016:.007))-S.Pitch)*(1.-std::exp(-dt*9.5)),-2.7*dt,2.7*dt);
        }
        v.Reset=std::max(0.,v.Reset-dt);
    }
}
void Navigator::Impl::AdjustCamera(Point prior,double right,double forward,double dt) {
    auto& v=View;
    if (!v.Controlled || S.Moved<=.0001) return;
    const double heading=std::atan2(prior.X-S.At.X,prior.Z-S.At.Z);
    if (forward>=0.) {
        // After a guided arrival C must face the destination, not the blank
        // wall at the end of the last corridor we walked through.
        v.Last=Facing>0.?Aim:heading;
        v.HasHeading=true;
    }
    // Route steering has its own look-ahead, it must not fight free look.
    if (!v.Enabled || v.First || v.Manual>0. || v.Reset>0. || Auto || forward<0. ||
        (std::abs(right)<.001 && std::abs(forward)<.001)) return;
    const double horizon=v.Inside?.016:.007;
    v.Ease=std::min(1.,v.Ease+dt*2.3);
    const double pitch=(horizon-S.Pitch)*(1.-std::exp(-dt*2.75*v.Ease));
    S.Pitch+=std::clamp(pitch,-.62*dt,.62*dt);
    // A short sidestep leaves framing alone. A sustained turn follows one
    // fixed world heading even when the key stays down for a long time.
    if (v.Side && v.Hold>.14) {
        const double wanted=Wrap(v.Basis-std::atan2(right,forward));
        const bool sliding=std::abs(Wrap(heading-wanted))>.49;
        Turn(sliding?heading:wanted,dt,4.6,v.Inside?1.65:2.1);
    } else if (forward>0. && !v.Side && v.Hold>.15) {
        // Smoothly pick up the accepted bearing when sliding past a wall.
        Turn(heading,dt,4.6,1.96);
    }
}
void Navigator::Tick(double dt,double right,double forward,bool fast,double bob) {
    if (!Ready() || !(dt>0.) || !std::isfinite(dt) || !std::isfinite(right) ||
        !std::isfinite(forward) || !std::isfinite(bob)) return;
    auto& c=*Core;
    auto& s=c.S;
    dt=std::min(.1,dt);
    c.Grace=std::max(0.,c.Grace-dt);
    c.Linger=std::max(0.,c.Linger-dt);
    s.Blocked=-1;
    c.AdvanceCamera(dt);
    const Point prior=s.At;
    const double axis=std::hypot(right,forward);
    if (axis>.00316228) {
        c.Facing=0.;c.Auto=false;
        const double shift=(fast?6.36:2.79)*dt;
        right/=axis;forward/=axis;
        auto& v=c.View;
        const bool side=v.Enabled && !v.First && v.Manual<=0. && forward>=0. && std::abs(right)>.001;
        if (v.Side!=side || v.PrevRight!=right || v.PrevForward!=forward) {
            v.Hold=0.;v.Basis=s.Yaw;
        }
        v.Side=side;v.PrevRight=right;v.PrevForward=forward;v.Hold+=dt;
        const double basis=side?v.Basis:s.Yaw;
        const double x=std::cos(basis),z=-std::sin(basis);
        c.Push(*this,(right*x+forward*z)*shift,(right*z-forward*x)*shift);
    } else {
        c.View.Side=false;c.View.Hold=0.;c.View.PrevForward=c.View.PrevRight=0.;
        if (!c.Auto)c.View.Ease=0.;
        if (c.Facing>0. && c.View.AlignRoute()) {c.Facing-=dt;c.Turn(c.Aim,dt,6.5,c.View.Controlled?2.8:4.);}
        if (c.Auto) c.AutoStep(*this,dt,fast);
    }
    s.Moved=Dist(prior,s.At);
    c.AdjustCamera(prior,right,forward,dt);
    s.DistanceKm+=s.Moved*.001;
    s.Moving=s.Moved>.0001;
    s.Running=fast && s.Moving;
    s.Surface=Surface(s.At);
    s.Sway+=((s.Moving?1.:0.)-s.Sway)*std::min(1.,dt*8.);
    s.Pace+=s.Moved*(s.Running?3.79:4.505);
    s.Foot+=(Height(s.At)-s.Foot)*(1.-std::exp(-21.*dt));
    const double amount=std::clamp(bob,0.,4.)*s.Sway;
    const double offset=std::sin(s.Pace)*.015*amount;
    Point eye{s.At.X+std::cos(s.Yaw)*offset,s.At.Z-std::sin(s.Yaw)*offset,s.At.Level};
    if (!Visible(s.At,eye)) eye=CameraPoint(s.At,eye);
    s.EyeX=eye.X;s.EyeZ=eye.Z;
    s.EyeY=s.Foot+Human+std::sin(s.Pace*2.)*(s.Running?.033:.022)*amount;
    c.Progress(*this,dt);
}
} // namespace HonglouWalk
