#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#if WITH_EDITOR
#include "UObject/UnrealType.h"

void UDungeonEntity::PreEditChange(FProperty* Property)
{
    Super::PreEditChange(Property);
    PlacementsBeforeEdit.Reset();
    CellSizeBeforeEdit.Reset();
    FamilyBeforeTagsEdit.Reset();
    WidthBeforeEdit = Corridor.Width;
    if (!Property) { return; }
    const FName Name = Property->GetFName();
    if (Name == GET_MEMBER_NAME_CHECKED(UDungeonEntity, CellSize)) { CellSizeBeforeEdit = CellSize; return; }
    if (Name == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Tags)) { FamilyBeforeTagsEdit = GetFamilyTag(); return; }
    if (Property->GetOwnerStruct() == StaticClass() && Name != GET_MEMBER_NAME_CHECKED(UDungeonEntity, Placements)
        && Name != GET_MEMBER_NAME_CHECKED(UDungeonEntity, Corridor)) { return; }
    // Native property edits and editor imports can replace an entire placement array.
    for (int32 Part = INDEX_NONE; Part < FDungeonCorridorRules::PartCount; ++Part)
    {
        if (!GetCellOverrides(Part).IsEmpty()) { PlacementsBeforeEdit.Add(Part, GetPlacements(Part)); }
    }
}

void UDungeonEntity::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
    const FName Name = Event.GetMemberPropertyName();
    if (Name == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Tags) && FamilyBeforeTagsEdit.IsSet())
    {
        const FGameplayTag PreviousFamily = FamilyBeforeTagsEdit.GetValue();
        const FGameplayTag Family = GetFamilyTag();
        const FDungeonOpeningRules PreviousDefaults = FDungeonOpeningRules::ForEntityFamily(PreviousFamily);
        if (Family != PreviousFamily && OpeningRules.Tag == PreviousDefaults.Tag
            && OpeningRules.AllowedTags == PreviousDefaults.AllowedTags && OpeningRules.BlockedTags.IsEmpty())
        {
            OpeningRules = FDungeonOpeningRules::ForEntityFamily(Family);
        }
    }
    if (CellSizeBeforeEdit.IsSet() && CellSizeBeforeEdit.GetValue() != CellSize)
    {
        for (int32 Part = INDEX_NONE; Part < FDungeonCorridorRules::PartCount; ++Part) { GetCellOverrides(Part).Reset(); }
    }
    else if (Name == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Placements) || Name == GET_MEMBER_NAME_CHECKED(UDungeonEntity, Corridor))
    {
        for (const auto& Pair : PlacementsBeforeEdit)
        {
            auto& Edits = GetCellOverrides(Pair.Key);
            FDungeonEntityGrid::RepaintChangedPlacements(Pair.Value, GetPlacements(Pair.Key), CellSize, Edits);
            if (Pair.Key != INDEX_NONE && WidthBeforeEdit != Corridor.Width && Corridor.Width >= 1 && Corridor.Width <= 2)
            {
                const int32 Length = Pair.Key == FDungeonCorridorRules::Corner ? Corridor.Width : Pair.Key == FDungeonCorridorRules::Short ? 1 : 3;
                const auto Passage = FDungeonEntityBuilder::MakePassageGrid(Corridor.Width, Length);
                for (FIntPoint Cell : Passage.WalkCells.Positions) { Edits.Remove(Cell); }
            }
        }
    }
    PlacementsBeforeEdit.Reset();
    CellSizeBeforeEdit.Reset();
    FamilyBeforeTagsEdit.Reset();
    Super::PostEditChangeProperty(Event);
}

void UDungeonEntity::PostRename(UObject* OldOuter, FName OldName)
{
    if (IsAsset() && !GetFName().IsEqual(OldName, ENameCase::CaseSensitive))
    {
        FString Name = GetName();
        Name.RemoveFromStart(TEXT("DA_"));
        DisplayName = Name.IsEmpty() ? FText::FromName(GetFName()) : FText::FromString(Name);
    }
    Super::PostRename(OldOuter, OldName);
}

static bool DungeonFilterDecoration(const FAssetData& Candidate, FGameplayTag Required)
{
    FGameplayTagContainer Tags;
    const FString Value = Candidate.GetTagValueRef<FString>(GET_MEMBER_NAME_CHECKED(UDungeonElement, Tags));
    Tags.FromExportString(Value);
    return !Tags.HasTag(Required);
}

bool UDungeonEntity::FilterFloorDecoration(const FAssetData& Candidate) const
{
    return DungeonFilterDecoration(Candidate, DungeonCraftTag_FloorDecor);
}

bool UDungeonEntity::FilterWallDecoration(const FAssetData& Candidate) const
{
    return DungeonFilterDecoration(Candidate, DungeonCraftTag_WallDecor);
}

bool UDungeonEntity::BuildPreview(int32 Seed, FDungeonEntityInstanceData& Result, FText& Error) const
{
    return FDungeonEntityBuilder::Build(*this, {Seed, CorridorPreview}, Result, Error);
}
#endif

bool UDungeonEntity::ValidateLayout(FText& Error) const
{
    FDungeonEntityInstanceData Instance;
    return FDungeonEntityBuilder::Build(*this, Instance, Error);
}

TArray<FDungeonElementPlacement>& UDungeonEntity::GetPlacements(int32 Part)
{
    return Part == INDEX_NONE ? Placements : Corridor.Parts[Part].Placements;
}

const TArray<FDungeonElementPlacement>& UDungeonEntity::GetPlacements(int32 Part) const
{
    return Part == INDEX_NONE ? Placements : Corridor.Parts[Part].Placements;
}

TMap<FIntPoint, EDungeonGridLayer>& UDungeonEntity::GetCellOverrides(int32 Part)
{
    return Part == INDEX_NONE ? CellOverrides : Corridor.Parts[Part].CellOverrides;
}

const TMap<FIntPoint, EDungeonGridLayer>& UDungeonEntity::GetCellOverrides(int32 Part) const
{
    return Part == INDEX_NONE ? CellOverrides : Corridor.Parts[Part].CellOverrides;
}

bool UDungeonEntity::BuildAutomaticGrid(int32 Part, FDungeonEntityGrid& Result, FText& Error) const
{
    FDungeonCellSet FixedWalk;
    if (Part != INDEX_NONE)
    {
        if (Corridor.Width < 1 || Corridor.Width > 2)
        {
            Error = FText::FromString(TEXT("Choose a one- or two-cell corridor width."));
            return false;
        }
        const int32 Length = Part == FDungeonCorridorRules::Corner ? Corridor.Width : Part == FDungeonCorridorRules::Short ? 1 : 3;
        FixedWalk = FDungeonEntityBuilder::MakePassageGrid(Corridor.Width, Length).WalkCells;
    }
    return FDungeonEntityGrid::FromPlacements(GetPlacements(Part), CellSize, FixedWalk, Result, Error);
}

bool UDungeonEntity::BuildEditedGrid(int32 Part, FDungeonEntityGrid& Result, FText& Error) const
{
    FDungeonEntityGrid Pending;
    if (!BuildAutomaticGrid(Part, Pending, Error)) { return false; }
    if (!Pending.ApplyOverrides(GetCellOverrides(Part), Error, Part != INDEX_NONE)) { return false; }
    Result = MoveTemp(Pending);
    return true;
}

TArray<FName>& UDungeonEntity::GetPlacementGroups(int32 Part)
{
    return Part == INDEX_NONE ? PlacementGroups : Corridor.Parts[Part].PlacementGroups;
}

const TArray<FName>& UDungeonEntity::GetPlacementGroups(int32 Part) const
{
    return Part == INDEX_NONE ? PlacementGroups : Corridor.Parts[Part].PlacementGroups;
}
