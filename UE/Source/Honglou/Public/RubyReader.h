#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

struct FRubyReaderState;

/** A single local viewport's annotated edition. All calls on the game thread.
 * Chapter is 1-based. RoomIndex and SiteIndex are local, 0-based arrays.
 * The callback sends a unified destination, places first then rooms.
 * The owner manages pause, mouse cursor and restoration of its own HUD.
 */
class HONGLOU_API FRubyReader final
{
public:
    FRubyReader();
    ~FRubyReader();
    FRubyReader(const FRubyReader&)=delete;
    FRubyReader& operator=(const FRubyReader&)=delete;

    bool Initialize(const FString& ContentPath, const FString& FontPath);
    void Open(int32 Chapter=1, int32 RoomIndex=INDEX_NONE, int32 SiteIndex=INDEX_NONE,int32 Offset=INDEX_NONE,int32 Units=0);
    bool IsOpen() const;
    FString EnglishPassage(int32 Index) const;
    bool FindText(const FString& Term,int32 Occurrence=0);
    bool HandleKey(const FKey& Key);
    void Close();
    void Shutdown();

    TFunction<int32()> BookMode;
    TFunction<void(int32)> SwitchBook;
    TFunction<void()> OnClosed;
    TFunction<void(int32)> OnLocationSelected;

private:
    TSharedPtr<FRubyReaderState> State;
};
