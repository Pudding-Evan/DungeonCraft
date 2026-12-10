#pragma once

#include "CoreMinimal.h"
#include "Element/DungeonElement.h"
#include "DungeonElementPlacement.generated.h"

USTRUCT(BlueprintType)
struct DCR_API FDungeonElementPlacement
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Element")
    TObjectPtr<UDungeonElement> Element{nullptr};

    UPROPERTY(EditAnywhere, Category = "Element")
    FTransform LocalTransform{FTransform::Identity};

    UPROPERTY(EditAnywhere, Category = "Element", meta = (Categories = "Craft.Element", DisplayName = "Type Tag Override",
        ToolTip = "Leave empty to use the element asset's type tag."))
    FGameplayTag TypeTagOverride;

    FGameplayTag GetTypeTag() const
    {
        if (TypeTagOverride.IsValid()) { return TypeTagOverride; }
        return IsValid(Element.Get()) ? Element->GetTypeTag() : FGameplayTag();
    }

    // Groups only organize elements. They do not add a transform or change the entity origin.
    UPROPERTY(EditAnywhere, Category = "Authoring")
    FName GroupName;

#if WITH_EDITORONLY_DATA
    // Brush ownership and floor coordinates survive saving and undo.
    UPROPERTY()
    TOptional<double> RoomBrushHeight;

    UPROPERTY()
    TOptional<FIntPoint> RoomBrushFloorCell;

    void DetachFromRoomBrush()
    {
        RoomBrushHeight.Reset();
        RoomBrushFloorCell.Reset();
    }
#endif
};
