#pragma once

#include "DiceDuel.h"
#include "FloorPlay.h"

class FJsonObject;

namespace DiceTable
{
namespace RunFile { struct FFields; }

// Rebuild the map and preview from data only. No world, HUD or preference state.
struct FRunSnapshot
{
    FFloorPlay F;
    FDuel D;
    int32 Held=0;
    FTransform Pose[FFloorHand::Table];
    TArray<int32> Values;

    bool Transfer(RunFile::FFields& IO);
    bool Restore();
    TSharedPtr<FJsonObject> ToJson();
    bool FromJson(const TSharedPtr<FJsonObject>& Root);
    bool WriteTemp(const FString& Path);
    bool Read(const FString& Path);
    bool ReadWithBackup(const FString& Path,bool& UsedBackup);

private:
    bool bSchemaOne=false;
    bool bOldCable=false;
    int32 Schema=0;
};
}
