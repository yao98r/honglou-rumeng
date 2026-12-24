#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "RubyWalk.h"

class FJsonObject;
struct FRubyAtlasState;

/** Native Slate map. All landmark/room callbacks take the *combined* index.
 * Rooms follow landmarks, INDEX_NONE denotes a user-selected ground point.
 * DoorOpen uses garden.doors array order. Navigation uses metres and radians.
 */
class HONGLOU_API FRubyAtlas final
{
public:
    using FPoint = HonglouWalk::Point;
    using FTrace = std::vector<FPoint>;
    FRubyAtlas();
    ~FRubyAtlas();
    FRubyAtlas(const FRubyAtlas&)=delete;
    FRubyAtlas& operator=(const FRubyAtlas&)=delete;
    bool Initialize(const TSharedPtr<FJsonObject>& Garden, const TSharedPtr<FJsonObject>& Plan,
                    const TSharedPtr<FJsonObject>& Literature);
    void BindPassages(TFunctionRef<FString(int32)> Translate);
    void Open(int32 Selection=INDEX_NONE);
    void Close();
    bool IsOpen() const;
    bool HandleKey(const FKey& Key);
    /** Apply the same search as editing the query box. Returns the leading site ID. */
    int32 FindText(const FString& Query);
    void Shutdown();

    TFunction<HonglouWalk::Pose()> GetPose;
    TFunction<std::optional<FPoint>(FPoint,double)> Nearest;
    TFunction<FTrace(FPoint,FPoint)> Route;
    TFunction<bool(int32,FPoint,bool)> StartWalk;
    TFunction<void()> ClearRoute;
    TFunction<bool(int32)> Visited;
    TFunction<bool(int32)> Teleport;
    TFunction<int32()> GetPin;
    TFunction<void(int32)> SetPin;
    TFunction<FTrace()> GetRoute;
    TFunction<int32()> GetGoal;
    TFunction<bool(int32)> DoorOpen;
    TFunction<void(int32)> OnRead;
    TFunction<void()> OnTours;
    TFunction<void()> OnClosed;
private:
    TSharedPtr<FRubyAtlasState> State;
};
