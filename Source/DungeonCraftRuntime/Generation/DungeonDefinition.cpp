#include "Generation/DungeonDefinition.h"

#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "Generation/DungeonWorldSettings.h"

static bool DungeonDefinitionError(FText& Error, const TCHAR* Message)
{
    Error = FText::FromString(Message);
    return false;
}

bool FDungeonCavernSettings::ValidateFog(FText& Error) const
{
    if (!FMath::IsFinite(FloorFogDensity) || FloorFogDensity < 0.f || !FMath::IsFinite(FogFill) || FogFill < 0.f)
    {
        return DungeonDefinitionError(Error, TEXT("Floor-Level Fog Density and Fog Fill must be finite and non-negative."));
    }
    if (!FMath::IsFinite(FogDensityDoublingDepth) || FogDensityDoublingDepth < 5.f)
    {
        return DungeonDefinitionError(Error, TEXT("Fog Density Doubling Depth must be at least 5 meters."));
    }
    if (!FMath::IsFinite(FogColor.R) || !FMath::IsFinite(FogColor.G) || !FMath::IsFinite(FogColor.B)
        || FogColor.R < 0.f || FogColor.G < 0.f || FogColor.B < 0.f)
    {
        return DungeonDefinitionError(Error, TEXT("Fog Color must have finite, non-negative color channels."));
    }
    return true;
}

bool UDungeonDefinition::ValidateConfiguration(FText& Error,
    TMap<const UDungeonEntity*, FDungeonEntityInstanceData>* FixedTemplates) const
{
    Error = FText::GetEmpty();
    if (Settings.MinRooms < 2 || Settings.MaxRooms < Settings.MinRooms || Settings.MaxRooms > 64
        || Settings.MinManualRooms < 0 || Settings.MinManualRooms > Settings.MinRooms
        || Settings.MaxManualRooms < Settings.MinManualRooms || Settings.MaxManualRooms > Settings.MaxRooms)
    {
        return DungeonDefinitionError(Error, TEXT("Set 2-64 total rooms. The minimum and maximum manual counts must fit their respective total room counts."));
    }
    if (Settings.MaxConnectionsPerRoom < 2 || Settings.MaxConnectionsPerRoom > 8
        || Settings.MinCorridorLength < 1 || Settings.MaxCorridorLength < Settings.MinCorridorLength
        || Settings.MaxCorridorLength > FDungeonEntityBuilder::MaxCorridorLength
        || Settings.MaxCorridorTurns < 0 || Settings.MaxCorridorTurns > 2
        || Settings.LoopCount < 0 || Settings.LoopCount > 16 || Settings.CandidateBudget < 16 || Settings.CandidateBudget > 512
        || Settings.RetryCount < 1 || Settings.RetryCount > 16)
    {
        return DungeonDefinitionError(Error, TEXT("Check connection, corridor, loop and search limits."));
    }
    for (float Probability : {Settings.Branching, Settings.LocalSymmetry, Settings.DoorChance})
    {
        if (!FMath::IsFinite(Probability) || Probability < 0 || Probability > 1)
        {
            return DungeonDefinitionError(Error, TEXT("Branching, Local Symmetry and Door Chance must be between zero and one."));
        }
    }

    if (!FMath::IsFinite(OuterWallOffset) || OuterWallOffset < 0.f)
    {
        return DungeonDefinitionError(Error, TEXT("Outer Wall Offset must be a finite, non-negative distance."));
    }
    if (!FMath::IsFinite(CavernSettings.WallHeight) || CavernSettings.WallHeight < 0.f
        || !FMath::IsFinite(CavernSettings.WallDepth) || CavernSettings.WallDepth < 0.f
        || (CavernSettings.WallHeight == 0.f && CavernSettings.WallDepth == 0.f))
    {
        return DungeonDefinitionError(Error, TEXT("Set a positive wall height or depth. Both distances must be finite and non-negative."));
    }
    if (!CavernSettings.ValidateFog(Error)) { return false; }
    TSet<const UDungeonEntity*> Unique;
    TMap<const UDungeonEntity*, FDungeonEntityInstanceData> PendingTemplates;
    int32 CellSize = 0;
    int32 ManualRooms = 0;
    int32 ProceduralRooms = 0;
    int32 Corridors = 0;
    int32 Doors = 0;
    bool bHasBranchRoom = false;
    for (const UDungeonEntity* Entity : Catalog)
    {
        if (!IsValid(Entity) || Unique.Contains(Entity))
        {
            return DungeonDefinitionError(Error, TEXT("Remove missing or duplicate generation candidates."));
        }
        Unique.Add(Entity);
        if (CellSize != 0 && Entity->CellSize != CellSize)
        {
            return DungeonDefinitionError(Error, TEXT("All selected candidates must use the same Cell Size."));
        }
        CellSize = Entity->CellSize;
        FDungeonEntityBuildParameters Parameters;
        Parameters.bDeferDecorations = FixedTemplates != nullptr;
        Parameters.Corridor.Segments[0].Length = Settings.MinCorridorLength;
        FDungeonEntityInstanceData Data;
        if (!FDungeonEntityBuilder::Build(*Entity, Parameters, Data, Error))
        {
            Error = FText::Format(FText::FromString(TEXT("{0}: {1}")), Entity->DisplayName, Error);
            return false;
        }
        // A procedural room can produce different opening counts for different seeds.
        const bool bProceduralRoom = Entity->GetFamilyTag() == DungeonCraftTag_EntityRoom && Entity->RoomMode == EDungeonRoomMode::Procedural;
        const int32 MaxOpenings = bProceduralRoom ? Entity->RoomGeneration.MaxOpenings : Data.Openings.Num();
        if (!Data.Grid.WalkCells.IsConnected() || MaxOpenings == 0)
        {
            Error = FText::Format(FText::FromString(TEXT("{0} needs connected walk cells and at least one opening.")),
                Entity->DisplayName);
            return false;
        }
        if (Entity->GetFamilyTag() == DungeonCraftTag_EntityRoom)
        {
            for (const FDungeonEntityOpening& Opening : Data.Openings)
            {
                for (int32 Offset = 0; Offset < Opening.WidthInCells; ++Offset)
                {
                    const FIntPoint Outside = Opening.GetOutsideCell(Offset);
                    if (Data.Grid.IsOccupied(Outside))
                    {
                        Error = FText::Format(FText::FromString(TEXT("{0} has occupied cells outside an opening. Clear its physical passage and grid before generating.")),
                            Entity->DisplayName);
                        return false;
                    }
                }
            }
            bHasBranchRoom |= MaxOpenings >= 2;
            if (Entity->IsManualRoom()) { ++ManualRooms; }
            else { ++ProceduralRooms; }
        }
        else if (Entity->GetFamilyTag() == DungeonCraftTag_EntityCorridor) { ++Corridors; }
        else if (Entity->GetFamilyTag() == DungeonCraftTag_EntityDoor) { ++Doors; }
        if (FixedTemplates && !bProceduralRoom) { PendingTemplates.Add(Entity, MoveTemp(Data)); }
    }
    if (ManualRooms < Settings.MaxManualRooms)
    {
        return DungeonDefinitionError(Error, TEXT("Add enough distinct manual rooms for Maximum Manual Rooms. Each manual room is used at most once."));
    }
    if (Settings.MaxRooms > Settings.MinManualRooms && ProceduralRooms == 0)
    {
        return DungeonDefinitionError(Error, TEXT("Add a procedural room to fill the rooms outside the manual quota."));
    }
    if (Corridors == 0 || (Settings.DoorChance > 0 && Doors == 0))
    {
        return DungeonDefinitionError(Error, TEXT("Add a corridor kit. A positive Door Chance also requires a door asset."));
    }
    if (!bHasBranchRoom && Settings.MaxRooms > 2)
    {
        return DungeonDefinitionError(Error, TEXT("At least one room needs two or more openings to connect this dungeon."));
    }
    if (FixedTemplates) { *FixedTemplates = MoveTemp(PendingTemplates); }
    return true;
}
