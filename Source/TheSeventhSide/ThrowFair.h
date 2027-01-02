#pragma once
#include "CoreMinimal.h"

// -FloorCheck -ThrowFair=player|rival: throws the same rack over and over with
// no rules behind it and counts which faces come up, how often a die comes to
// rest cocked and how fast each one leaves. A check only; see FairTick.
struct FThrowFair
{
    int32 Left=0, Cocked=0, Faces[6]={};
    TArray<float> Speed, Forward, Lateral, Spin;
};
