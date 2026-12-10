#pragma once

#include "CoreMinimal.h"
#include "DungeonWallShape.generated.h"

UENUM()
enum class EDungeonWallShape : uint8
{
    Unspecified UMETA(DisplayName = "Unspecified"),
    Straight UMETA(DisplayName = "Straight"),
    OuterCorner UMETA(DisplayName = "Outer Corner"),
    InnerCorner UMETA(DisplayName = "Inner Corner")
};

UENUM()
enum class EDungeonWallPlacement : uint8
{
    OutsideCell UMETA(DisplayName = "Separate Outside Cell"),
    FloorEdge UMETA(DisplayName = "On Floor Edge")
};
