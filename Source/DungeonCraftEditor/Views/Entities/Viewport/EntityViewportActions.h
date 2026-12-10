#pragma once

#include "CoreMinimal.h"

enum class EDungeonEntityElementSlot : uint8;
struct FAssetData;
class UWorld;

DECLARE_DELEGATE_OneParam(FOnDungeonPlacementSelectionChanged, const TArray<int32>&);

struct FDungeonEntityViewportActions
{
    FOnDungeonPlacementSelectionChanged OnSelectionChanged;
    TDelegate<void(const FAssetData&, EDungeonEntityElementSlot, UWorld*)> OnSetRoomElement;
    TDelegate<void(const FVector2D&, int32, FText&)> OnAddOpening;
    TDelegate<void(int32, FText&)> OnRemoveOpening;
    TDelegate<void(const FIntRect&, double, bool, FText&)> OnApplyRectangle;
    FSimpleDelegate OnSave;
    FSimpleDelegate OnDelete;
    FSimpleDelegate OnDuplicate;
};
