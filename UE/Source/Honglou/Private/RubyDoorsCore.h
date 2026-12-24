#pragma once
// Portable, shared by the UE actor and the offline validation harness.
// Metres, original east/south axes; +normal is the outside of the opening.
#include "RubyWalk.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace RubyDoorSim
{
using HonglouWalk::Point;
using HonglouWalk::Pose;
enum class Type { Room, Gate, Temple, Mirror, Window };
enum class Focus { None, Door, Sash, Seat, Stand };
struct Pick { Focus Kind=Focus::None; int Index=-1; };
struct Seat { double X=0.,Y=0.,Z=0.,Yaw=0.; };
struct Leaf {
    double X=0.,Y=0.,Z=0.;       // local offset at the original pivot
    double Yaw=0.,Pitch=0.;      // original Y and X rotations, in radians
    double Across=1.,Vertical=1.;
    bool Visible=true;
};
inline std::string WindowId(double x,double y,double z) {
    std::string key="w";
    for (double v:{x,y,z}) {
        char b[64];
        const auto result=std::to_chars(b,b+64,v,std::chars_format::fixed,3);
        key.push_back('_');key.append(b,result.ptr);
    }
    return key;
}
inline double Dist2(Point a,Point b) {
    return (a.X-b.X)*(a.X-b.X)+(a.Z-b.Z)*(a.Z-b.Z);
}
struct Opening {
    Type Kind=Type::Room;
    Point At;
    double Y=0.,R=0.,W=0.,H=0.,NX=0.,NZ=1.;
    std::string Key;
    bool Initial=false,Open=false;
    int Direction=1;
    double Fraction=0.,From=0.,Elapsed=0.,Duration=0.;
    void Setup() { NX=std::sin(R);NZ=std::cos(R);Set(Initial); }
    void Set(bool open,double duration=0.) {
        Open=open;Duration=duration;Elapsed=0.;From=Fraction;
        if (duration<=0.) Fraction=Open?1.:0.;
    }
    double Front(Point p) const {return (p.X-At.X)*NX+(p.Z-At.Z)*NZ;}
    double Side(Point p) const {return (p.X-At.X)*NZ-(p.Z-At.Z)*NX;}
    bool Covers(Point p,double extra=0.) const {
        return p.Level==At.Level && std::abs(Front(p))<.303+extra &&
               std::abs(Side(p))<W*.5+.194+extra;
    }
    void Advance(Point player,double dt) {
        if (Duration<=0.) return;
        if (Kind!=Type::Window && !Open && Covers(player,.05)) Set(true,.27);
        Elapsed+=dt;
        const double t=std::clamp(Elapsed/Duration,0.,1.);
        Fraction=From+((Open?1.:0.)-From)*(t*t*(3.-2.*t));
        if (t>=1.) {Duration=0.;Fraction=Open?1.:0.;}
    }
    Leaf Panel(int sign) const {
        Leaf p;
        if (Kind==Type::Window) {p.Pitch=-Fraction*1.218;return p;}
        if (Kind==Type::Gate || Kind==Type::Temple) {
            const double a=1.714*Fraction;
            p.X=sign*W*(.5-.25*std::cos(a));
            p.Z=-Direction*W*.25*std::sin(a);
            p.Yaw=-sign*Direction*a;
        } else {
            p.Across=std::clamp(1.-Fraction*.947,.053,1.);
            p.X=sign*(W*(.5-.25*p.Across)+Fraction*.038);
            p.Visible=Fraction<.992;
        }
        return p;
    }
    Leaf Rod(int sign) const {
        Leaf p;
        p.Visible=Fraction>.031;
        const double d=H-.091,a=Fraction*1.218;
        const double dy=d*(1.-std::cos(a)),dz=d*std::sin(a);
        p.X=sign*(W*.5-.146);
        p.Y=-d+dy*.5;p.Z=.044+dz*.5;
        p.Pitch=std::atan2(dz,dy);p.Vertical=std::hypot(dy,dz);
        return p;
    }
    // Use the very same hinge, panel width and animation as the visible leaves.
    // Project a swept segment into each panel's own frame, including its rim.
    bool Touches(Point a,Point b,double radius) const {
        if (Kind==Type::Window || At.Level!=a.Level || At.Level!=b.Level)return false;
        if (Fraction>=.992 && Kind!=Type::Gate && Kind!=Type::Temple)return false;
        const double x=Side(a),z=Front(a),dx=Side(b)-x,dz=Front(b)-z;
        const double bound=.66*W+radius+.15;
        if(std::abs(x)>bound+std::abs(dx) || std::abs(z)>bound+std::abs(dz))return false;
        for(int sign:{-1,1}) {
            const Leaf leaf=Panel(sign);
            if(!leaf.Visible)continue;
            const double cs=std::cos(leaf.Yaw),sn=std::sin(leaf.Yaw);
            const double u=x-leaf.X,v=z-leaf.Z;
            double nearT=0.,farT=1.;
            auto clip=[&](double p,double d,double edge) {
                if(std::abs(d)<1.e-8)return std::abs(p)<=edge;
                double lo=(-edge-p)/d,hi=(edge-p)/d;
                if(lo>hi)std::swap(lo,hi);
                nearT=std::max(nearT,lo);farT=std::min(farT,hi);
                return nearT<=farT;
            };
            if(clip(u*cs-v*sn,dx*cs-dz*sn,.25*W*leaf.Across+radius)
                && clip(u*sn+v*cs,dx*sn+dz*cs,.099+radius))return true;
        }
        return false;
    }
};
struct Core {
    // Door indices are unchanged. The window at JSON index i uses DoorCount+i.
    std::vector<Opening> Items;
    std::vector<Seat> Seats;
    int DoorCount=0;
    std::map<std::pair<int,int>,std::vector<int>> Bins;
    std::vector<int> Motions,Changed;
    Pick Target;
    int Seated=-1;
    Point Rest;
    double BeforeYaw=0.,BeforePitch=0.;
    int Size() const {return static_cast<int>(Items.size());}
    bool IsDoor(int i) const {return i>=0 && i<DoorCount;}
    bool IsWindow(int i) const {return i>=DoorCount && i<Size();}
    void Build() {
        Bins.clear();Motions.clear();Changed.clear();
        Seated=-1;Target={};
        for(int i=0;i<Size();++i) {
            auto& e=Items[i];e.Setup();
            Bins[{Cell(e.At.X),Cell(e.At.Z)}].push_back(i);
        }
    }
    static int Cell(double x) {return static_cast<int>(std::floor(x/16.));}
    template<typename F> void Near(Point p,int count,F visit) const {
        const int x=Cell(p.X),z=Cell(p.Z);
        for(int dz=-count;dz<=count;++dz)
            for(int dx=-count;dx<=count;++dx) {
                auto it=Bins.find({x+dx,z+dz});
                if(it==Bins.end())continue;
                for(int index:it->second) visit(index);
            }
    }
    int Blocking(Point p) const {
        int result=-1;
        Near(p,1,[&](int i) {
            if(result>=0 || !IsDoor(i))return;
            const auto& e=Items[i];
            if(e.Fraction>.99 || Dist2(p,e.At)>17. || !e.Covers(p))return;
            if(e.Fraction*e.W*.46<=std::abs(e.Side(p))+.24)result=i;
        });
        return result;
    }


    bool PanelBetween(Point a,Point b,double margin) const {
        bool blocked=false;
        Near(a,1,[&](int i) {
            if(!blocked && IsDoor(i) && Items[i].Touches(a,b,margin))blocked=true;
        });
        return blocked;
    }
    // A straight diagonal can pass the threshold and still run into the tip
    // of a fully open gate. Approach on its centreline from either direction.
    void Passages(std::vector<Point>& path,const HonglouWalk::Navigator& nav) const {
        for(std::size_t j=1;j<path.size();++j) {
            const Point a=path[j-1],b=path[j];
            if(a.Level!=b.Level)continue;
            const double length=std::sqrt(Dist2(a,b));
            if(length<.5)continue;
            const Point mid{(a.X+b.X)*.5,(a.Z+b.Z)*.5,a.Level};
            double first=2.;
            const Opening* door=nullptr;
            Near(mid,1+int(length/32.),[&](int i) {
                if(!IsDoor(i))return;
                const auto& e=Items[i];
                if((e.Kind!=Type::Gate && e.Kind!=Type::Temple) || e.At.Level!=a.Level)return;
                const double s=e.Front(a),t=e.Front(b);
                if(s*t>=0. || std::abs(s-t)<.32)return;
                const double hit=s/(s-t);
                if(hit>=first || std::abs(e.Side(a)*(1.-hit)+e.Side(b)*hit)>.5*e.W)return;
                if(std::max(std::abs(e.Side(a)),std::abs(e.Side(b)))<.2*e.W)return;
                door=&e;first=hit;
            });
            if(!door)continue;
            const Opening& e=*door;
            const double sign=e.Front(a)>0.?1.:-1.;
            const double reach=e.W*.52+.35;
            const auto axis=[&](double d)->Point{return {e.At.X+e.NX*d,e.At.Z+e.NZ*d,a.Level};};
            Point entry=axis(sign*reach),exit=axis(-sign*reach);
            const auto onApproach=[&](Point p,double dir) {
                return p.Level==e.At.Level && e.Front(p)*dir>reach && Dist2(p,e.At)<400.;
            };
            const bool replaceA=j>1 && Dist2(a,e.At)<36. && onApproach(path[j-2],sign)
                && nav.Visible(path[j-2],entry);
            const bool replaceB=j+1<path.size() && Dist2(b,e.At)<36. && onApproach(path[j+1],-sign)
                && nav.Visible(exit,path[j+1]);
            if(!replaceA && std::abs(e.Front(a))<reach && std::abs(e.Side(a))<.26*e.W)entry=a;
            if(!replaceB && std::abs(e.Front(b))<reach && std::abs(e.Side(b))<.26*e.W)exit=b;
            if(!nav.Visible(entry,exit) || (!replaceA && !nav.Visible(a,entry))
                || (!replaceB && !nav.Visible(exit,b)))continue;
            if(replaceA)path[j-1]=entry;
            else if(entry!=a){path.insert(path.begin()+j,entry);++j;}
            if(replaceB)path[j]=exit;
            else if(exit!=b)path.insert(path.begin()+j,exit);
        }
    }
    int ClosedBetween(Point a,Point b,bool guide=false) const {
        if(a.Level!=b.Level)return -1;
        int id=-1;
        double best=2.;
        auto visit=[&](int i) {
            if(!IsDoor(i))return;
            const auto& e=Items[i];
            if(e.Open || e.At.Level!=a.Level)return;
            const double d=e.Front(a),f=e.Front(b);
            if((guide ? d*f>0. : d*f>=0.) || std::abs(d-f)<.0001)return;
            const double t=d/(d-f);
            const double lateral=std::abs(e.Side(a)*(1.-t)+e.Side(b)*t);
            if(t<best && lateral<e.W*.5+(guide?0.:.194)) {best=t;id=i;}
        };
        if(Dist2(a,b)<=100.) Near(a,1,visit);
        else for(int i=0;i<DoorCount;++i)visit(i);
        return id;
    }
    Pick Aim(const Pose& player) const {
        if(Seated>=0)return {Focus::Stand,Seated};
        Point p=player.At;
        double fx=-std::sin(player.Yaw),fz=-std::cos(player.Yaw);
        int door=-1,sash=-1,seat=-1;
        double bestDoor=1.e7,bestWindow=1.e7,bestSeat=1.935;
        Near(p,1,[&](int i) {
            const auto& e=Items[i];
            if(e.At.Level!=p.Level)return;
            const double d2=Dist2(p,e.At);
            if(d2>17.)return;
            if(IsWindow(i)) {
                const double k=e.NX*fx+e.NZ*fz;
                if(std::abs(k)<.352)return;
                const double d=-e.Front(p)/k;
                if(d<.02 || d>3.21)return;
                const double lateral=std::abs(e.Side(p)+d*(fx*e.NZ-fz*e.NX));
                if(lateral>e.W*.5-.028)return;
                double score=d+lateral*.18;
                if(score<bestWindow){sash=i;bestWindow=score;}
            } else {
                const double d=std::sqrt(d2);
                if(d>3.72)return;
                const double gap=e.Front(p);
                const double side=std::max(0.,std::abs(e.Side(p))-.43*e.W);
                if(gap*gap+side*side>2.72*2.72)return;
                const double ahead=((e.At.X-p.X)*fx+(e.At.Z-p.Z)*fz)/std::max(d,.1);
                if(ahead<.16 && d>1.135)return;
                const double score=d+.91*(1.-ahead)-(e.Open?0.:.17);
                if(score<bestDoor){door=i;bestDoor=score;}
            }
        });
        if(sash!=-1)return {Focus::Sash,sash};
        if(door!=-1)return {Focus::Door,door};
        for(std::size_t i=0;i<Seats.size();++i) {
            const auto& s=Seats[i];
            const auto x=s.X-p.X,z=s.Z-p.Z;
            const double d=std::sqrt(x*x+z*z);
            if(std::abs(s.Y-player.Foot)<1.28 && d<bestSeat && (d<.84 || x*fx+z*fz>.16)) {
                bestSeat=d;seat=static_cast<int>(i);
            }
        }
        return seat>=0 ? Pick{Focus::Seat,seat} : Pick{};
    }
    bool Sit(HonglouWalk::Navigator& nav) {
        Target=Aim(nav.State());
        if(Target.Kind!=Focus::Seat)return false;
        BeforeYaw=nav.State().Yaw;BeforePitch=nav.State().Pitch;
        Rest=nav.State().At;Seated=Target.Index;
        nav.Follow(false);
        nav.SetLook(Seats[Seated].Yaw,-.046);
        Target={Focus::Stand,Seated};
        return true;
    }
    bool RestoreSeat(HonglouWalk::Navigator& nav,double x,double y,double z,double yaw,double pitch) {
        if(!std::isfinite(yaw) || !std::isfinite(pitch))return false;
        const Point at=nav.State().At;
        for(std::size_t j=0;j<Seats.size();++j){
            const auto& s=Seats[j];
            const double a=s.X-x,b=s.Y-y,c=s.Z-z;
            if(a*a+b*b+c*c<.02 && Dist2(at,{s.X,s.Z,at.Level})<2.26*2.26) {
                Seated=static_cast<int>(j);Rest=at;BeforeYaw=yaw;BeforePitch=pitch;
                Target={Focus::Stand,Seated};nav.Follow(false);
                return true;
            }
        }
        return false;
    }
    void Stand(HonglouWalk::Navigator& nav) {
        if(Seated<0)return;
        Seated=-1;
        if(Rest==nav.State().At)nav.SetLook(BeforeYaw,BeforePitch);
        Target=Aim(nav.State());
    }
    bool Toggle(int index,Point p,bool instant=false) {
        if(index<0 || index>=Size())return false;
        auto& e=Items[index];
        const bool window=IsWindow(index);
        const double reach=window?4.81:3.87;
        if(e.At.Level!=p.Level || Dist2(p,e.At)>reach*reach)return false;
        if(!window) {
            if(e.Open && e.Covers(p,.08))return false;
            if(!e.Open && e.Fraction<.02)e.Direction=e.Front(p)<0. ? -1:1;
        }
        e.Set(!e.Open,instant?0.:(window?.676:e.Kind==Type::Gate?.65:.49));
        if(instant)std::erase(Motions,index);
        else if(std::find(Motions.begin(),Motions.end(),index)==Motions.end())Motions.push_back(index);
        return true;
    }
    bool AutoOpen(int i,Point p) {
        return IsDoor(i) && !Items[i].Open && Toggle(i,p);
    }
    void EnsureSafe(Point p) {
        Near(p,1,[&](int i) {
            if(IsDoor(i) && Items[i].Covers(p)) {
                Items[i].Set(true);
                std::erase(Motions,i);
            }
        });
    }
    void Advance(Point p,double dt) {
        Changed.clear();
        for(int i:Motions) {
            Items[i].Advance(p,dt);
            Changed.push_back(i);
        }
        std::erase_if(Motions,[this](int i){return Items[i].Duration<=0.;});
    }
    std::map<std::string,bool> Snapshot() const {
        std::map<std::string,bool> result;
        for(const auto& e:Items) {
            if(e.Initial!=e.Open)result[e.Key]=e.Open;
            if(e.Open && e.Direction<0)result[e.Key+"<"]=true;
        }
        return result;
    }
    void Restore(const std::map<std::string,bool>& changes) {
        Motions.clear();Changed.clear();Seated=-1;Target={};
        for(auto& e:Items) {
            const auto state=changes.find(e.Key),side=changes.find(e.Key+"<");
            e.Set(state==changes.end()?e.Initial:state->second);
            e.Direction=(e.Kind!=Type::Window && e.Open && side!=changes.end() && side->second)?-1:1;
        }
    }
};
} // namespace RubyDoorSim
