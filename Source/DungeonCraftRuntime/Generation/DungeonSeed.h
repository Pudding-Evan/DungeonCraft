#pragma once

#include "CoreTypes.h"
#include "Math/NumericLimits.h"
#include "Misc/Guid.h"

struct FDungeonSeed
{
    static constexpr int32 Default{1};

    static int32 NewRandom()
    {
        return 1 + static_cast<int32>(FGuid::NewGuid().A % MAX_int32);
    }
};
