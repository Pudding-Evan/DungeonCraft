#include "Entity/DungeonEntityBuilder.h"

#include "Element/DungeonElement.h"
#include "Entity/DungeonEntity.h"
#include "Math/RandomStream.h"

static bool DungeonRoomError(FText& Error, const TCHAR* Message)
{
    Error = FText::FromString(Message);
    return false;
}

static bool DungeonRoomValidatePart(const FDungeonElementPlacement& Part, FGameplayTag RequiredTag, const TCHAR* Slot, FText& Error)
{
    if (!IsValid(Part.Element.Get()) || !Part.Element->Tags.HasTag(RequiredTag) || !Part.GetTypeTag().MatchesTag(RequiredTag)
        || !Part.LocalTransform.IsValid() || Part.LocalTransform.GetScale3D().GetMin() <= UE_SMALL_NUMBER)
    {
        Error = FText::Format(FText::FromString(TEXT("{0} ({1}) needs the required element tag and a valid transform. Choose its element again.")),
            FText::FromString(Slot), FText::FromString(GetPathNameSafe(Part.Element.Get())));
        return false;
    }
    return true;
}

static bool DungeonRoomValidateWall(const FDungeonElementPlacement& Part, EDungeonWallShape Shape, const TCHAR* Slot, FText& Error)
{
    if (!DungeonRoomValidatePart(Part, DungeonCraftTag_ElementWall, Slot, Error)) { return false; }
    if (Part.Element->WallShape != Shape)
    {
        Error = FText::Format(FText::FromString(TEXT("{0} ({1}) needs the matching Wall Shape.")),
            FText::FromString(Slot), FText::FromString(Part.Element->GetPathName()));
        return false;
    }
    if (Part.Element->WallPlacement == EDungeonWallPlacement::FloorEdge && !Part.Element->GetLocalBounds().IsValid)
    {
        Error = FText::Format(FText::FromString(TEXT("{0} ({1}) needs model bounds to fit the floor edge.")),
            FText::FromString(Slot), FText::FromString(Part.Element->GetPathName()));
        return false;
    }
    const FVector Scale = Part.LocalTransform.GetScale3D();
    if (!FMath::IsNearlyEqual(Scale.X, 1.0, UE_DOUBLE_KINDA_SMALL_NUMBER)
        || !FMath::IsNearlyEqual(Scale.Y, 1.0, UE_DOUBLE_KINDA_SMALL_NUMBER))
    {
        Error = FText::Format(FText::FromString(TEXT("{0} ({1}) must keep its model footprint. Choose its element again.")),
            FText::FromString(Slot), FText::FromString(Part.Element->GetPathName()));
        return false;
    }
    return true;
}

static bool DungeonRoomUsesEdgeRails(const FDungeonRoomParts& Parts)
{
    return Parts.Wall1m.Element && Parts.Wall1m.Element->WallPlacement == EDungeonWallPlacement::FloorEdge
        && (!Parts.Wall2m.Element || Parts.Wall2m.Element->WallPlacement == EDungeonWallPlacement::FloorEdge);
}

static void DungeonRoomPlaceWall(const FDungeonElementPlacement& Part, FVector2D Cell, int32 CellSize, double Yaw,
    TArray<FDungeonElementPlacement>& Placements)
{
    FDungeonElementPlacement& Placement = Placements.Add_GetRef(Part);
    const FVector Center = FDungeonEntityGrid::GetCellCenter(Cell, CellSize);
    if (Part.Element->WallPlacement == EDungeonWallPlacement::FloorEdge)
    {
        // The slot's +Y faces the floor. Align the actual outside face, including an off-center mesh pivot.
        const FBox Bounds = Part.Element->GetLocalBounds().TransformBy(Part.LocalTransform);
        const double Half = CellSize * 0.5;
        FVector Offset(0, Half - Bounds.Min.Y, 0);
        if (Part.Element->WallShape == EDungeonWallShape::OuterCorner) { Offset.X = Half - Bounds.Min.X; }
        else if (Part.Element->WallShape == EDungeonWallShape::InnerCorner)
        {
            Offset = FVector(-Half - Bounds.Max.X, -Half - Bounds.Max.Y, 0);
        }
        Placement.LocalTransform.AddToTranslation(Offset);
    }
    Placement.LocalTransform *= FTransform(FRotator(0, Yaw, 0), Center);
}

FDungeonElementPlacement FDungeonRoomParts::MakeFloorPlacement(FIntPoint Cell, int32 CellSize, double Height, int32 Seed) const
{
    // Floor choices are local to the cell and do not consume the room layout's random stream.
    FRandomStream Random(HashCombineFast(GetTypeHash(Cell), GetTypeHash(Seed)));
    FDungeonElementPlacement Placement = Floors[Random.RandRange(0, Floors.Num() - 1)];
    FVector Center = FDungeonEntityGrid::GetCellCenter(FVector2D(Cell), CellSize);
    Center.Z = Height;
    Placement.LocalTransform *= FTransform(FRotator(0, Random.RandRange(0, 3) * 90.0, 0), Center);
    return Placement;
}

void FDungeonEntityBuilder::GetWallNeighbors(const TSet<FIntPoint>& Floor, TMap<FIntPoint, uint8>& Neighbors)
{
    Neighbors.Reset();
    // The low bits mark cardinal neighbors. The high bits mark diagonals.
    const FIntPoint Directions[] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}, {1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
    for (const FIntPoint& Cell : Floor)
    {
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Directions); ++Index)
        {
            const FIntPoint Wall = Cell - Directions[Index];
            if (!Floor.Contains(Wall)) { Neighbors.FindOrAdd(Wall) |= static_cast<uint8>(1u << Index); }
        }
    }
}

static TOptional<double> DungeonRoomInnerCornerYaw(uint8 Neighbors)
{
    const uint32 Edges = Neighbors & 0x0F;
    const uint32 Diagonals = Neighbors >> 4;
    constexpr uint32 CornerEdges[] = {0b1001, 0b0011, 0b0110, 0b1100};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(CornerEdges); ++Index)
    {
        if (Edges == CornerEdges[Index] && (Diagonals & (1u << Index))) { return 90.0 * ((Index + 2) % 4); }
    }
    return {};
}

bool FDungeonEntityBuilder::ValidateRoomCellSize(int32 CellSize, FText& Error)
{
    if (CellSize < 1 || CellSize > 100 || 100 % CellSize != 0)
    {
        return DungeonRoomError(Error, TEXT("Room Cell Size must divide 100 cm exactly to fit 1m walls."));
    }
    return true;
}

bool FDungeonEntityBuilder::ValidateRoomParts(const FDungeonRoomParts& Parts, int32 CellSize, FText& Error)
{
    if (!ValidateRoomCellSize(CellSize, Error)) { return false; }
    if (Parts.Floors.IsEmpty()) { return DungeonRoomError(Error, TEXT("Choose at least one Floor element.")); }
    TSet<const UDungeonElement*> FloorElements;
    for (const FDungeonElementPlacement& Floor : Parts.Floors)
    {
        if (!DungeonRoomValidatePart(Floor, DungeonCraftTag_ElementFloor, TEXT("Floor"), Error)) { return false; }
        if (FloorElements.Contains(Floor.Element.Get())) { return DungeonRoomError(Error, TEXT("Choose each Floor element only once.")); }
        FloorElements.Add(Floor.Element.Get());
    }
    return DungeonRoomValidateWall(Parts.Wall1m, EDungeonWallShape::Straight, TEXT("Wall 1m"), Error)
        && ((!Parts.Corner.Element && DungeonRoomUsesEdgeRails(Parts))
            || DungeonRoomValidateWall(Parts.Corner, EDungeonWallShape::OuterCorner, TEXT("Outer Corner"), Error))
        && (!Parts.Wall2m.Element || DungeonRoomValidateWall(Parts.Wall2m, EDungeonWallShape::Straight, TEXT("Wall 2m"), Error))
        && (!Parts.InnerCorner.Element || DungeonRoomValidateWall(Parts.InnerCorner, EDungeonWallShape::InnerCorner, TEXT("Inner Corner"), Error));
}

bool FDungeonEntityBuilder::BuildRoomWalls(const FDungeonRoomParts& Parts, const TMap<FIntPoint, uint8>& Neighbors,
    int32 CellSize, TArray<FDungeonElementPlacement>& Placements, FText& Error)
{
    return BuildWalls(Parts, Neighbors, CellSize, false, Placements, Error);
}

bool FDungeonEntityBuilder::BuildWalls(const FDungeonRoomParts& Parts, const TMap<FIntPoint, uint8>& Neighbors,
    int32 CellSize, bool bSealingOpenings, TArray<FDungeonElementPlacement>& Placements, FText& Error, FDungeonCellSet* OutsideCells)
{
    TArray<FIntPoint> Cells;
    Neighbors.GetKeys(Cells);
    Cells.Sort([](FIntPoint A, FIntPoint B) { return A.X == B.X ? A.Y < B.Y : A.X < B.X; });
    TMap<FIntPoint, bool> StraightWalls[4];
    TArray<TPair<FIntPoint, uint32>> WallStarts;
    TArray<FDungeonElementPlacement> Pending;
    FDungeonCellSet Border;
    const bool bRails = DungeonRoomUsesEdgeRails(Parts);
    const bool bMixedStraights = Parts.Wall1m.Element && Parts.Wall2m.Element
        && Parts.Wall1m.Element->WallPlacement != Parts.Wall2m.Element->WallPlacement;
    const auto PlaceCorner = [&](const FDungeonElementPlacement& Part, FIntPoint Cell, double Yaw)
    {
        if (!Part.Element) { return; } // Adjacent rail ends already meet on the floor corner.
        DungeonRoomPlaceWall(Part, FVector2D(Cell), CellSize, Yaw, Pending);
        if (Part.Element->WallPlacement == EDungeonWallPlacement::OutsideCell) { Border.Positions.Add(Cell); }
    };
    for (const FIntPoint Cell : Cells)
    {
        const uint8 Mask = Neighbors.FindChecked(Cell);
        const uint32 Edges = Mask & 0x0F;
        const uint32 Diagonals = Mask >> 4;
        if (!Edges && FMath::IsPowerOfTwo(Diagonals))
        {
            PlaceCorner(Parts.Corner, Cell, 90.0 * FMath::CountTrailingZeros(Diagonals));
            continue;
        }
        if (const TOptional<double> Yaw = DungeonRoomInnerCornerYaw(Mask); Yaw.IsSet())
        {
            if (!Parts.InnerCorner.Element && !bRails)
            {
                return DungeonRoomError(Error, TEXT("This room layout needs an Inner Corner wall element."));
            }
            PlaceCorner(Parts.InnerCorner, Cell, Yaw.GetValue());
            if (!bRails) { continue; }
        }
        if (!bRails && !FMath::IsPowerOfTwo(Edges) && Edges != 5 && Edges != 10)
        {
            Error = FText::Format(FText::FromString(TEXT("No wall shape fits cell {0}, {1}.")), FText::AsNumber(Cell.X), FText::AsNumber(Cell.Y));
            return false;
        }
        // Each exposed floor edge has its own rail, including all three sides of a one-cell notch.
        const bool bSharedMasonryCell = !bRails && (Edges == 5 || Edges == 10);
        for (uint32 Face = 0; Face < 4; ++Face)
        {
            if (!(Edges & (1u << Face))) { continue; }
            StraightWalls[Face].Add(Cell, bSharedMasonryCell);
            WallStarts.Emplace(Cell, Face);
            if (!bRails) { break; }
        }
    }

    const int32 ShortSpan = 100 / CellSize;
    const int32 LongSpan = 2 * ShortSpan;
    bool bCheckShortWall = bSealingOpenings;
    bool bCheckLongWall = bSealingOpenings;
    TSet<FIntPoint> Covered[4];
    for (const auto& WallStart : WallStarts)
    {
        const FIntPoint Start = WallStart.Key;
        const uint32 Face = WallStart.Value;
        if (Covered[Face].Contains(Start)) { continue; }
        const bool bShared = StraightWalls[Face].FindChecked(Start);
        const FIntPoint Step = Face % 2 == 0 ? FIntPoint(1, 0) : FIntPoint(0, 1);
        int32 Length = 1;
        while (const bool* NextShared = StraightWalls[Face].Find(Start + Step * Length))
        {
            if (bMixedStraights && *NextShared != bShared) { break; }
            ++Length;
        }
        if (Length % ShortSpan != 0)
        {
            Error = FText::Format(FText::FromString(TEXT("Wall run at {0}, {1} must fit whole 1m pieces. Adjust the room edge or opening.")),
                FText::AsNumber(Start.X), FText::AsNumber(Start.Y));
            return false;
        }
        for (int32 Offset = 0; Offset < Length; ++Offset) { Covered[Face].Add(Start + Step * Offset); }
        const int32 LongCount = Parts.Wall2m.Element ? Length / LongSpan : 0;
        const int32 ShortCount = (Length - LongCount * LongSpan) / ShortSpan;
        if (bCheckShortWall && ShortCount > 0)
        {
            if (!DungeonRoomValidateWall(Parts.Wall1m, EDungeonWallShape::Straight, TEXT("Wall 1m"), Error)) { return false; }
            bCheckShortWall = false;
        }
        if (bCheckLongWall && LongCount > 0)
        {
            if (!DungeonRoomValidateWall(Parts.Wall2m, EDungeonWallShape::Straight, TEXT("Wall 2m"), Error)) { return false; }
            bCheckLongWall = false;
        }
        int32 Offset = 0;
        const auto Place = [&](const FDungeonElementPlacement& Part, int32 Span)
        {
            const FVector2D Center = FVector2D(Start) + FVector2D(Step) * (Offset + (Span - 1) * 0.5);
            DungeonRoomPlaceWall(Part, Center, CellSize, 90.0 * Face, Pending);
            if (Part.Element->WallPlacement == EDungeonWallPlacement::OutsideCell)
            {
                for (int32 Index = 0; Index < Span; ++Index)
                {
                    const FIntPoint Cell = Start + Step * (Offset + Index);
                    Border.Positions.Add(Cell);
                    if (StraightWalls[Face].FindChecked(Cell))
                    {
                        Pending.Add(Parts.MakeFloorPlacement(Cell, CellSize, 0, FDungeonSeed::Default));
                    }
                }
            }
            else if (bShared) { DungeonRoomPlaceWall(Part, Center, CellSize, 90.0 * Face + 180, Pending); }
            Offset += Span;
        };
        // Keep the short remainder as close to the middle as intact long pieces allow.
        for (int32 Index = 0; Index < LongCount / 2; ++Index) { Place(Parts.Wall2m, LongSpan); }
        for (int32 Index = 0; Index < ShortCount; ++Index) { Place(Parts.Wall1m, ShortSpan); }
        for (int32 Index = LongCount / 2; Index < LongCount; ++Index) { Place(Parts.Wall2m, LongSpan); }
    }
    // Closing walls are added after the source room's placements have been validated.
    if (bSealingOpenings && !ValidatePlacements(Pending, Error)) { return false; }
    Placements.Append(MoveTemp(Pending));
    if (OutsideCells) { OutsideCells->Positions.Append(Border.Positions); }
    return true;
}

bool FDungeonEntityBuilder::GenerateRoomFloor(const FDungeonRoomGeneration& Settings, int32 CellSize, FRandomStream& Random,
    FDungeonCellSet& Floor, FText& Error)
{
    const FIntPoint Min = Settings.MinSize;
    const FIntPoint Max = Settings.MaxSize;
    if (Min.X < 1 || Min.Y < 1 || Max.X < Min.X || Max.Y < Min.Y || static_cast<int64>(Max.X) * Max.Y > MaxRoomCells)
    {
        return DungeonRoomError(Error, TEXT("Set valid minimum and maximum walkable sizes, with at most 1024 cells in the largest AABB."));
    }
    const int32 Module = 100 / CellSize;
    const FIntPoint MinUnits(FMath::DivideAndRoundUp(Min.X, Module), FMath::DivideAndRoundUp(Min.Y, Module));
    const FIntPoint MaxUnits(Max.X / Module, Max.Y / Module);
    if (MinUnits.X > MaxUnits.X || MinUnits.Y > MaxUnits.Y)
    {
        return DungeonRoomError(Error, TEXT("The size range must include complete 1m wall modules."));
    }
    if (Settings.Shape != EDungeonRoomShape::Rectangle && Settings.Shape != EDungeonRoomShape::RectangleUnion)
    {
        return DungeonRoomError(Error, TEXT("Choose Rectangle or Rectangle Union."));
    }
    const bool bUnion = Settings.Shape == EDungeonRoomShape::RectangleUnion;
    const int32 MinRectangleSide = Settings.MinRectangleSideInCells;
    if (bUnion)
    {
        if (CellSize != 100)
        {
            return DungeonRoomError(Error, TEXT("Rectangle Union requires a 100 cm cell size so inner corners fit 1m wall pieces."));
        }
        if (MinRectangleSide < 3)
        {
            return DungeonRoomError(Error, TEXT("Minimum Rectangle Side must be at least 3 cells."));
        }
        if (Settings.MinRectangles < 2 || Settings.MaxRectangles < Settings.MinRectangles)
        {
            return DungeonRoomError(Error, TEXT("Set an ordered rectangle count range starting at 2 or more."));
        }
        // Each axis needs one distinct span per rectangle, including the full room span.
        const int64 RequiredSide = static_cast<int64>(MinRectangleSide) + Settings.MaxRectangles - 1;
        if (RequiredSide > FMath::Min(MinUnits.X, MinUnits.Y))
        {
            Error = FText::Format(FText::FromString(TEXT("Minimum Width / Depth must each be at least {0} cells for this union. Increase the room size or reduce Minimum Rectangle Side or Max Rectangles.")),
                FText::AsNumber(RequiredSide));
            return false;
        }
    }

    const int32 Width = Random.RandRange(MinUnits.X, MaxUnits.X);
    const int32 Depth = Random.RandRange(MinUnits.Y, MaxUnits.Y);
    const int32 Count = bUnion ? Random.RandRange(Settings.MinRectangles, Settings.MaxRectangles) : 1;
    const auto MakeSpans = [&Random, Count, MinRectangleSide](int32 Size)
    {
        if (Count == 1) { return TArray<int32>{Size}; }
        TArray<int32> Spans;
        for (int32 Value = MinRectangleSide; Value < Size; ++Value) { Spans.Add(Value); }
        for (int32 Index = 0; Index < Count - 1; ++Index) { Spans.Swap(Index, Random.RandRange(Index, Spans.Num() - 1)); }
        Spans.SetNum(Count - 1);
        Spans.Add(Size);
        Spans.Sort();
        return Spans;
    };
    const TArray<int32> Widths = MakeSpans(Width);
    const TArray<int32> Depths = MakeSpans(Depth);
    const bool bMirrorX = Random.RandRange(0, 1) != 0;
    const bool bMirrorY = Random.RandRange(0, 1) != 0;
    Floor.Positions.Reset();
    // Opposite span order makes every rectangle contribute while sharing a connected core.
    for (int32 Index = 0; Index < Count; ++Index)
    {
        for (int32 X = 0; X < Widths[Index] * Module; ++X)
        {
            for (int32 Y = 0; Y < Depths[Count - 1 - Index] * Module; ++Y)
            {
                Floor.Positions.Add(FIntPoint(bMirrorX ? Width * Module - 1 - X : X,
                    -(bMirrorY ? Depth * Module - 1 - Y : Y)));
            }
        }
    }
    return true;
}

bool FDungeonEntityBuilder::BuildRoom(const UDungeonEntity& Entity, int32 Seed, FDungeonEntityInstanceData& Result, FText& Error)
{
    if (Entity.HasManualLayout())
    {
        return DungeonRoomError(Error, TEXT("Procedural rooms store rules. Clear the manual layout, cells, openings and groups."));
    }
    FRandomStream Random(Seed);
    if (!ValidateRoomParts(Entity.RoomParts, Entity.CellSize, Error)
        || !GenerateRoomFloor(Entity.RoomGeneration, Entity.CellSize, Random, Result.Grid.WalkCells, Error)) { return false; }
    TArray<FIntPoint> Floor = Result.Grid.WalkCells.Positions.Array();
    Floor.Sort([](FIntPoint A, FIntPoint B) { return A.X == B.X ? A.Y < B.Y : A.X < B.X; });
    for (const FIntPoint Cell : Floor)
    {
        Result.Placements.Add(Entity.RoomParts.MakeFloorPlacement(Cell, Entity.CellSize, 0, Seed));
    }
    TMap<FIntPoint, uint8> Walls;
    GetWallNeighbors(Result.Grid.WalkCells.Positions, Walls);
    if (!GenerateRoomOpenings(Entity.RoomGeneration, Entity.OpeningRules, Entity.CellSize, Random, Walls, Result.Openings, Error)
        || !CutRoomOpenings(Result.Grid.WalkCells, Result.Openings, Entity.CellSize, Walls, Error)
        || !BuildWalls(Entity.RoomParts, Walls, Entity.CellSize, false, Result.Placements, Error, &Result.Grid.BorderCells)) { return false; }
    return true;
}
