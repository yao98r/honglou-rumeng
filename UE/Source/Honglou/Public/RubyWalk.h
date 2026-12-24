#pragma once
// UE module-local, standard C++20. Metres: +X east, +Z south. Angles in radians.
// UE position is 100*(-Z,X,Y); UE yaw=-Yaw, pitch=Pitch (convert to degrees).
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace HonglouWalk {
struct Grid {
    double X0=-736., Z0=-672.;
    int Width=5888, Height=5760, Resolution=4, Zero=512, Step=25, Stride=64;
};
struct Point {
    double X=0., Z=0.;
    int Level=0;
    bool operator==(const Point&) const = default;
};
struct Goal {
    Point At{};
    int Id=-1;   // caller's gazetteer index, -1 for a free map target
    double Yaw=0.;
};
struct Pose {
    Point At{0.,100.,0};
    double EyeX=0., EyeY=1.619, EyeZ=100., Foot=0.;
    double Yaw=0., Pitch=.095, Pace=0., Sway=0., DistanceKm=0.;
    bool Moving=false, Running=false;
    int Blocked=-1, Surface=0;
    double Moved=0.;       // metres in this tick, suitable for footstep playback
};
struct Ground {
    double Height=0.;
    int Surface=0, Node=-1;
    std::uint16_t Code=0;
    bool Valid() const { return Node>=0 && Code!=0; }
};
struct Portal {
    Point From{}, To{};
    double Distance=0.;
};
using Inflate=std::function<bool(std::uint8_t* dst,std::size_t raw,
                                 const std::uint8_t* src,std::size_t compressed)>;
class Navigator {
public:
    Navigator();
    ~Navigator();
    Navigator(const Navigator&)=delete;
    Navigator& operator=(const Navigator&)=delete;
    // One zlib stream per section. The input bytes are borrowed only during Load.
    // Failed loads preserve a previously installed field. Use one instance per thread.
    bool Load(const std::uint8_t* data,std::size_t size,Inflate inflate,Grid grid={});
    bool Ready() const;
    const std::string& Error() const;
    std::size_t AreaCount() const;
    Ground Sample(Point p) const;
    bool Walkable(Point p) const;
    int NodeAt(Point p) const;
    int Surface(Point p) const;
    double Height(Point p) const;
    std::optional<Point> Nearest(Point p,double radius=4.) const;
    bool Visible(Point a,Point b,bool preferRoad=false) const;
    // UTF-8 static string, empty outside fixed districts. Use nearest place there.
    static const char* Zone(Point p);
    // Resolution-aware correction of an eye offset. Does not alter the walker.
    Point CameraPoint(Point anchor,Point desired) const;
    std::vector<Point> Route(Point a,Point b,bool smooth=true);
    int Audit(const std::vector<Point>& line) const; // -1 passes, else first invalid index
    static double Length(const std::vector<Point>& line);
    const Pose& State() const;
    bool Reset(Point p={0.,100.,0},double yaw=0.,double pitch=.095);
    void SetDistanceKm(double km);
    // Free walking and guided walking use the same orbit. In photo mode and
    // while looking closely, all automatic adjustments are suspended.
    void CameraMode(bool walking,bool assist,bool indoors,bool firstPerson=false);
    // Point on the visible portion of the next stretch. Never cuts through a corner.
    Point Sight(double metres) const;
    bool Tracking() const;
    void CentreView();
    void Look(double dx,double dy);
    void SetLook(double yaw,double pitch);
    void Tick(double dt,double right,double forward,bool fast=false,double bob=1.);
    // Optional game callbacks. Return -1 for no obstacle / no shut door.
    // OpenDoor must request opening idempotently (never close an opening door).
    std::function<int(Point)> Blocking;
    std::function<int(Point,Point)> DoorAhead;
    std::function<bool(int)> OpenDoor;
    std::function<void(std::vector<Point>&,const Navigator&)> ShapePassages;
    std::function<bool(Point,Point,double)> PanelBetween;
    bool SetGoal(Goal goal,bool follow=false);
    bool SetTour(std::vector<Goal> goals,bool follow=true);
    bool SetRoute(std::vector<Point> line,Goal goal,bool follow=false);
    void Clear();
    bool Recalculate();
    bool HasRoute() const;
    bool Following() const;
    bool Follow(bool enabled);
    const std::vector<Point>& Waypoints() const;
    std::size_t Cursor() const;
    double Remaining() const;
    std::uint64_t Revision() const;
    const Goal& Target() const; // meaningful while HasRoute()
    const std::vector<Goal>& Stops() const; // remaining goals after Target()
    std::optional<Portal> NextPortal() const; // next storey transition along route
    std::vector<Point> Trail() const; // current position then waypoints from Cursor()
    bool PopArrival(Goal& goal);
private:
    struct Impl;
    std::unique_ptr<Impl> Core;
};
} // namespace HonglouWalk

