#pragma once
#include "CoreMinimal.h"

namespace DiceTable
{
    struct FFloorRoute;

    // One physical setting. The pool is the saved level itself; every other
    // site is built from code and shares the tray's collision with it.
    enum class ESite : uint8
    {
        Pool,
        Bell, SunBeast, Scales,
        Tax, Scribe, Hourglass,
        Wordless, Inverted, Empty,
        Watch, Diver, Calendar, Twins,
        Hatch, Mirror, Bench, Artisan,
        Shop, Lounge,
        // Later opponents, in the order of FFloorRoute's IDs.
        Sweeper, Netter, Pawnshop, Turnstile, Proofroom, Paperer,
        Mooring, Convoy, Cutout,
        Count
    };
    struct FSceneKey
    {
        ESite Site=ESite::Pool;
        int32 Layer=1;
        bool operator==(const FSceneKey& O) const {return Site==O.Site && Layer==O.Layer;}
    };
    // The site a route is standing in. False means the last one stays.
    bool SceneFor(const FFloorRoute& Route,FSceneKey& Out);
}
