#pragma once

#include "CoreMinimal.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "UObject/UnrealType.h"

struct FDungeonEntityInstanceData;
struct FAssetData;
class IPropertyHandle;
struct FGameplayTag;
class UDungeonElement;
class UDungeonEntity;
struct FDungeonElementPlacement;

class FEntityEdit
{
public:
    static void NotifyPropertyChanged(UDungeonEntity& Entity, FName PropertyName,
        EPropertyChangeType::Type ChangeType = EPropertyChangeType::ValueSet);

    static bool BuildPreview(const UDungeonEntity& Source, FDungeonEntityInstanceData& Result, FText& Error);
    static bool CanEditPlacements(const UDungeonEntity* Entity, int32 Part);
    static bool MakePlacement(UDungeonElement& Element, const FTransform& Transform, FName Group,
        FDungeonElementPlacement& Placement, FText& Error);
    static void NotifyPlacementsChanged(UDungeonEntity& Entity, int32 Part, EPropertyChangeType::Type ChangeType);
    static int32 AddPlacement(UDungeonEntity& Entity, int32 Part, UDungeonElement& Element,
        const FTransform& Transform, FName Group, FText& Error);
    static bool RemovePlacements(UDungeonEntity& Entity, int32 Part, const TArray<int32>& Indices);
    static TArray<int32> DuplicatePlacements(UDungeonEntity& Entity, int32 Part, const TArray<int32>& Indices, FText& Error);
    // All values belong to the same native Details edit.
    static void ApplyPlacementDetails(UDungeonEntity& Entity, int32 Part, const TArray<int32>& Indices,
        const TArray<FDungeonElementPlacement*>& Values, EPropertyChangeType::Type ChangeType);

    static bool ValidateGroupName(const UDungeonEntity& Entity, int32 Part, const FString& Name, bool bRename, FName OldGroup, FText& Error);
    static bool EditGroup(UDungeonEntity& Entity, int32 Part, FName NewGroup, bool bRename, FName OldGroup, FText& Error);
    static bool RemoveGroup(UDungeonEntity& Entity, int32 Part, FName Group);
    static bool AssignGroup(UDungeonEntity& Entity, int32 Part, const TArray<int32>& Indices, FName Group);

    static bool AddRoomOpening(UDungeonEntity& Entity, const FVector2D& GridPoint, int32 Width, FText& Error);
    static bool RemoveRoomOpening(UDungeonEntity& Entity, int32 Index, FText& Error);

    static bool HasCorridorGeometry(const UDungeonEntity& Entity);
    static FText GetCellSizeError(const UDungeonEntity& Entity);
    static bool SetCellSize(UDungeonEntity& Entity, int32 Value, FText& Error);
    static void ToggleDecoration(IPropertyHandle& Property, FGameplayTag RequiredTag, const FAssetData& Asset, bool bClearAll, FText& Error);
    static void SetPreviewSeed(UDungeonEntity& Entity, int32 Seed);
};
