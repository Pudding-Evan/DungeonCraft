#include "Entity/DungeonEntityBuilder.h"

#include "Algo/BinarySearch.h"
#include "Engine/StaticMesh.h"

using FDecorPalette = TArray<TObjectPtr<UDungeonElement>>;

struct FDecorMesh
{
    UDungeonElement* Element;
    FBox Bounds;
};

struct FFloorPatch
{
    const FDungeonElementPlacement* Placement;
    const UDungeonStaticMeshElement* Element;
    FBox Bounds;
};

struct FWallEdge
{
    int32 Axis; // Outward normal axis, 0 = X, 1 = Y.
    int32 Sign;
    int32 Line;
    int32 Along;
};

struct FDecorSite
{
    TArray<FFloorPatch> Floors;
    TMap<FIntPoint,TArray<int32>> FloorsByCell;
    TArray<double> FloorAreaEnds;
    int32 CellSize;
    TArray<FBox> Walls;
    TArray<FBox> Obstacles;
    TArray<FDecorMesh> ManualBanners;
    TArray<FBox> Entries;
    TArray<FDungeonOpeningFrame> OpeningAxes;
    TArray<FWallEdge> Edges;
};

static bool DecorReadPalette(const FDecorPalette& Source, FGameplayTag Tag, TArray<FDecorMesh>& Meshes, FText& Error)
{
    for (UDungeonElement* Element : Source)
    {
        TArray<FBox> Boxes;
        FBox Bounds(ForceInit);
        if (IsValid(Element) && Element->Tags.HasTag(Tag) && Element->GetGridBoxes(Boxes))
        {
            for (const FBox& Box : Boxes) { Bounds += Box; }
        }
        if (!Bounds.IsValid)
        {
            FString Label = IsValid(Element) ? Element->DisplayName.ToString().TrimStartAndEnd() : TEXT("Missing element");
            if (Label.IsEmpty()) { Label = Element->GetName(); }
            Label.RemoveFromStart(TEXT("DA_"));
            Error = FText::Format(FText::FromString(TEXT("Decoration '{0}' needs mesh bounds and a tag under {1}.")),
                FText::FromString(Label), FText::FromName(Tag.GetTagName()));
            return false;
        }
        Meshes.Add({Element, Bounds});
    }
    return true;
}

bool FDungeonVegetationPalette::Validate(FText& Error) const
{
    if (!FMath::IsWithinInclusive(GrassDensity, 0.f, 20.f) || !FMath::IsWithinInclusive(BrushRadius, 10.f, 200.f)
        || !FMath::IsWithinInclusive(TuftDensity, 0.f, 200.f) || !FMath::IsWithinInclusive(FlowerDensity, 0.f, 30.f))
    {
        Error = FText::FromString(TEXT("Check patch density, patch radius, and grass and flower densities."));
        return false;
    }
    TArray<FDecorMesh> Plants;
    if (!DecorReadPalette(Grass, DungeonCraftTag_FloorDecor, Plants, Error)
        || !DecorReadPalette(Flowers, DungeonCraftTag_FloorDecor, Plants, Error)) { return false; }
    if (Plants.ContainsByPredicate([](const FDecorMesh& Plant) { return !Plant.Element->IsA<UDungeonStaticMeshElement>(); }))
    {
        Error = FText::FromString(TEXT("Grass and flower palettes require static mesh elements."));
        return false;
    }
    return true;
}

static bool DecorTouches(const TArray<FBox>& Boxes, const FBox& Bounds)
{
    return Boxes.ContainsByPredicate([&Bounds](const FBox& Box) { return Box.Intersect(Bounds); });
}

enum class EDecorSiteUse { FloorDecorations, FloorAndWallDecorations, Vegetation };

static FDecorSite DecorGatherSite(const FDungeonRoomDecorations& Settings, const FDungeonEntityInstanceData& Instance,
    TConstArrayView<int32> Sealed, EDecorSiteUse Use)
{
    FDecorSite Site;
    Site.CellSize = Instance.CellSize;
    const bool bDecorateWalls = Use == EDecorSiteUse::FloorAndWallDecorations;
    FDungeonCellSet Footprint;
    if (bDecorateWalls) { Footprint = Instance.Grid.WalkCells; }
    for (const auto& Placement : Instance.Placements)
    {
        const FGameplayTag Type = Placement.GetTypeTag();
        if (Use == EDecorSiteUse::Vegetation && Type.MatchesTag(DungeonCraftTag_ElementProp)) { continue; }
        auto* Element = Cast<UDungeonStaticMeshElement>(Placement.Element);
        if (Type.MatchesTag(DungeonCraftTag_ElementFloor))
        {
            if (Element)
            {
                if (const UStaticMesh* Mesh = Element->Mesh.LoadSynchronous())
                {
                    // Ignore ceilings, undersides and vertical faces in authored layouts.
                    if (Placement.LocalTransform.GetUnitAxis(EAxis::Z).Z > .98)
                    {
                        const FBox Bounds = Mesh->GetBoundingBox();
                        if (Settings.bFloor || (bDecorateWalls && !Settings.WallFootMoss.IsEmpty() && Settings.CornerMossChance>0))
                        { Site.Floors.Add({&Placement, Element, Bounds}); }
                        // Furniture may consume walk cells along an otherwise unbroken wall.
                        if (bDecorateWalls) { Footprint.AddBoxXY(Bounds,Placement.LocalTransform,Site.CellSize); }
                    }
                }
            }
            continue;
        }
        TArray<FBox> Boxes;
        Placement.Element->GetGridBoxes(Boxes);
        const bool bManualBanner = bDecorateWalls && Settings.Banners.Contains(Placement.Element);
        FBox BannerBounds(ForceInit);
        for (const FBox& Local : Boxes)
        {
            const FBox Box = Local.TransformBy(Placement.LocalTransform);
            if (Type.MatchesTag(DungeonCraftTag_ElementWall) && Element
                && Element->WallShape == EDungeonWallShape::Straight && Box.GetSize().Z >= 170)
            {
                Site.Walls.Add(Box);
                continue;
            }
            Site.Obstacles.Add(Box);
            if (bManualBanner) { BannerBounds += Box; }
        }
        if (BannerBounds.IsValid) { Site.ManualBanners.Add({Placement.Element.Get(), BannerBounds}); }
    }
    // Manual placement order and the generated floor set can visit the same tiles in different orders.
    Site.Floors.StableSort([](const FFloorPatch& A, const FFloorPatch& B)
    {
        const FVector L = A.Placement->LocalTransform.GetLocation(), R = B.Placement->LocalTransform.GetLocation();
        if (L.X != R.X) { return L.X < R.X; }
        if (L.Y != R.Y) { return L.Y < R.Y; }
        return L.Z < R.Z;
    });
    double Area = 0;
    for (int32 Index=0; Index<Site.Floors.Num(); ++Index)
    {
        const FFloorPatch& Floor = Site.Floors[Index];
        FDungeonCellSet Cells;
        Cells.AddBoxXY(Floor.Bounds,Floor.Placement->LocalTransform,Site.CellSize);
        for (FIntPoint Cell : Cells.Positions) { Site.FloorsByCell.FindOrAdd(Cell).Add(Index); }
        const FVector Size = Floor.Bounds.GetSize()*Floor.Placement->LocalTransform.GetScale3D();
        Area += FMath::Abs(Size.X*Size.Y);
        Site.FloorAreaEnds.Add(Area);
    }
    if (!bDecorateWalls) { return Site; }
    const double Half = Site.CellSize * .5;
    const double EntryDepth = Site.CellSize;
    for (int32 Index = 0; Index < Instance.Openings.Num(); ++Index)
    {
        if (Sealed.Contains(Index)) { continue; }
        const FDungeonEntityOpening& Opening = Instance.Openings[Index];
        const FDungeonOpeningFrame Frame = Opening.GetFrame();
        const FVector Center(Frame.CenterTwice.X * Half, Frame.CenterTwice.Y * Half, 0);
        const double HalfWidth = Opening.WidthInCells * Half;
        const bool bFacesX = Frame.Outward.X != 0;
        const FVector Extent(bFacesX ? EntryDepth : HalfWidth, bFacesX ? HalfWidth : EntryDepth, 100000);
        Site.Entries.Emplace(Center - Extent, Center + Extent);
        Site.OpeningAxes.Add(Frame);
    }
    const auto& Cells = Footprint.Positions;
    for (FIntPoint Cell : Cells)
    {
        // Low-Y tile edge is (Y-1)*CellSize, high-Y edge is Y*CellSize.
        for (FIntPoint D : {FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)})
        {
            if (Cells.Contains(Cell+D)) { continue; }
            if (D.X) { Site.Edges.Add({0,D.X,Cell.X+(D.X>0),Cell.Y-1}); }
            else { Site.Edges.Add({1,D.Y,Cell.Y-(D.Y<0),Cell.X}); }
        }
    }
    Site.Edges.Sort([](const FWallEdge& A, const FWallEdge& B)
    {
        if (A.Axis != B.Axis) { return A.Axis < B.Axis; }
        if (A.Sign != B.Sign) { return A.Sign < B.Sign; }
        if (A.Line != B.Line) { return A.Line < B.Line; }
        return A.Along < B.Along;
    });
    return Site;
}

static FIntPoint DecorFloorCell(FVector P, int32 Size)
{
    return {FMath::FloorToInt32(P.X / Size), FMath::CeilToInt32(P.Y / Size)};
}

static const FFloorPatch* DecorFloorAt(const FDecorSite& Site, const FVector& Point, double Below, double Above, double& Height,
    const FDungeonCellSet* AllowedCells = nullptr)
{
    const FIntPoint Cell = DecorFloorCell(Point,Site.CellSize);
    if (AllowedCells && !AllowedCells->Positions.Contains(Cell)) { return nullptr; }
    const TArray<int32>* Tiles = Site.FloorsByCell.Find(Cell);
    if (!Tiles) { return nullptr; }
    const FFloorPatch* Best = nullptr;
    double Nearest = TNumericLimits<double>::Max();
    for (int32 Index : *Tiles)
    {
        const FFloorPatch& Floor = Site.Floors[Index];
        const FTransform& Pose = Floor.Placement->LocalTransform;
        const FVector Normal = Pose.GetUnitAxis(EAxis::Z);
        const FVector Top = Pose.TransformPosition(FVector(Floor.Bounds.GetCenter().X, Floor.Bounds.GetCenter().Y, Floor.Bounds.Max.Z));
        const double Z = Top.Z - ((Point.X-Top.X)*Normal.X + (Point.Y-Top.Y)*Normal.Y) / Normal.Z;
        const double Distance = FMath::Abs(Z-Point.Z);
        if (Distance >= Nearest || Z < Point.Z-Below || Z > Point.Z+Above) { continue; }
        const FVector Local = Pose.InverseTransformPosition(FVector(Point.X,Point.Y,Z));
        if (Local.X < Floor.Bounds.Min.X-.02 || Local.X > Floor.Bounds.Max.X+.02
            || Local.Y < Floor.Bounds.Min.Y-.02 || Local.Y > Floor.Bounds.Max.Y+.02) { continue; }
        Best = &Floor;
        Height = Z;
        Nearest = Distance;
    }
    return Best;
}

static const FFloorPatch& DecorPickFloor(const FDecorSite& Site, FRandomStream& Random)
{
    const int32 Index = Algo::LowerBound(Site.FloorAreaEnds,Random.FRand()*Site.FloorAreaEnds.Last());
    return Site.Floors[Index];
}

static bool DecorPickJoint(const FFloorPatch& Floor, FRandomStream& Random, FVector& Anchor, double& Yaw)
{
    const auto& Seams = Floor.Element->FloorSeams;
    const int32 Line = Random.RandHelper(Seams.Num()*4+4);
    FVector Start, End;
    if (Line < Seams.Num()*4)
    {
        const auto& Seam = Seams[Line/4];
        Start = Seam.Start; End = Seam.End;
    }
    else
    {
        // An unmarked floor can still seed colonies at its tile joints.
        const int32 Edge = Line-Seams.Num()*4;
        const int32 Axis = Edge/2, Along = 1-Axis;
        Start = Floor.Bounds.Min; Start.Z = Floor.Bounds.Max.Z;
        Start[Axis] = Edge%2 ? Floor.Bounds.Max[Axis] : Floor.Bounds.Min[Axis];
        End = Start; End[Along] = Floor.Bounds.Max[Along];
    }
    const FTransform& Transform = Floor.Placement->LocalTransform;
    Start = Transform.TransformPosition(Start); End = Transform.TransformPosition(End);
    if (Start.ContainsNaN() || End.ContainsNaN() || FVector::DistSquaredXY(Start,End) < 9) { return false; }
    Anchor = FMath::Lerp(Start,End,Random.FRandRange(.08f,.92f));
    Yaw = (End-Start).Rotation().Yaw;
    return true;
}

static int32 DecorGroundTarget(double Area, float Density, FRandomStream& Random)
{
    return FMath::Clamp(FMath::FloorToInt32(FMath::Min(Area*Density/100000.0+Random.FRand(),4096.0)),1,4096);
}

static bool DecorGroundPose(const FDecorSite& Site, const FDecorMesh& Mesh, FVector Point, double Yaw,
    double Scale, double RootDepth, FTransform& Pose, FBox& Footprint, const FDungeonCellSet* AllowedCells = nullptr)
{
    double Height;
    const FFloorPatch* Floor = DecorFloorAt(Site,Point,3,3,Height);
    if (!Floor) { return false; }
    Point.Z = Height;
    const FVector Normal = Floor->Placement->LocalTransform.GetUnitAxis(EAxis::Z);
    const FQuat Rotation = FRotationMatrix::MakeFromZX(Normal,FRotator(0,Yaw,0).Vector()).ToQuat();
    Pose = FTransform(Rotation, Point-Normal*(Mesh.Bounds.Min.Z+RootDepth)*Scale, FVector(Scale));
    Footprint = Mesh.Bounds.TransformBy(Pose);
    if (DecorTouches(Site.Walls,Footprint)
        || DecorTouches(Site.Obstacles,Footprint.ExpandBy(2))) { return false; }

    // Check the actual turned footprint, including the middle of large mats across tile boundaries.
    const FVector Size = Mesh.Bounds.GetSize()*Scale;
    const int32 StepsX = FMath::Clamp(FMath::CeilToInt32(Size.X/32),1,32);
    const int32 StepsY = FMath::Clamp(FMath::CeilToInt32(Size.Y/32),1,32);
    for (int32 X=0; X<=StepsX; ++X)
    {
        for (int32 Y=0; Y<=StepsY; ++Y)
        {
            const FVector Sample = Pose.TransformPosition(FVector(
                FMath::Lerp(Mesh.Bounds.Min.X,Mesh.Bounds.Max.X,double(X)/StepsX),
                FMath::Lerp(Mesh.Bounds.Min.Y,Mesh.Bounds.Max.Y,double(Y)/StepsY), Mesh.Bounds.Min.Z+RootDepth));
            if (!DecorFloorAt(Site,Sample,.8,.8,Height,AllowedCells)) { return false; }
        }
    }
    return true;
}

static bool DecorSameGround(const FDecorSite& Site, const FVector& Anchor, const FVector& End, const FDungeonCellSet* AllowedCells = nullptr)
{
    const int32 Steps = FMath::CeilToInt32(FVector::DistXY(Anchor,End)/22);
    for (int32 I=1; I<Steps; ++I)
    {
        const FVector P = FMath::Lerp(Anchor,End,double(I)/Steps);
        double Z;
        const FBox Strip(P-FVector(1,1,.5),P+FVector(1,1,5));
        if (!DecorFloorAt(Site,P,3,3,Z,AllowedCells)
            || DecorTouches(Site.Walls,Strip) || DecorTouches(Site.Obstacles,Strip)) { return false; }
    }
    return true;
}

static void DecorScatterPebbles(const FDungeonEntityInstanceData& Room, const FDecorSite& Site, const TArray<FDecorMesh>& Palette,
    float Density, FRandomStream Random, TArray<FBox>& Used, TArray<FDungeonElementPlacement>& Output)
{
    if (Palette.IsEmpty() || Site.Floors.IsEmpty() || Density <= 0 || Room.Grid.WalkCells.Positions.IsEmpty()) { return; }
    const FDungeonCellSet& WalkCells = Room.Grid.WalkCells;
    const double WalkArea = WalkCells.Positions.Num()*FMath::Square(double(Room.CellSize));
    const int32 Target = DecorGroundTarget(WalkArea,Density,Random);
    TArray<FVector> Centers;
    for (int32 Attempt=0; Centers.Num()<Target && Attempt<Target*24; ++Attempt)
    {
        FVector Anchor;
        double JointYaw;
        if (!DecorPickJoint(DecorPickFloor(Site,Random),Random,Anchor,JointYaw)
            || Centers.ContainsByPredicate([&](const FVector& Other) { return FVector::DistSquared(Anchor,Other)<FMath::Square(105.0); })) { continue; }
        const int32 Goal = Random.RandRange(3,5);
        const double Phase = Random.FRandRange(0.f,360.f);
        TArray<FDungeonElementPlacement,TInlineAllocator<5>> Members;
        TArray<FBox,TInlineAllocator<5>> Bounds;
        for (int32 Trial=0; Trial<36 && Members.Num()<Goal; ++Trial)
        {
            const bool bAnchor = Members.IsEmpty();
            const FDecorMesh& Mesh = Palette[Random.RandHelper(Palette.Num())];
            FVector Point = Anchor;
            if (!bAnchor)
            {
                // Rotate through sectors. Companions can land on the slab on either side of the joint.
                const double Angle = FMath::DegreesToRadians(JointYaw+Phase+Trial*137.508+Random.FRandRange(-24.f,24.f));
                const double Radius = Random.FRandRange(22.f,99.f);
                Point += FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Radius;
                if (!DecorSameGround(Site,Anchor,Point,&WalkCells)) { continue; }
            }
            const double Yaw = JointYaw + Random.FRandRange(-180.f,180.f);
            FTransform Pose;
            FBox Box(ForceInit);
            const double Scale = Random.FRandRange(.82f,1.10f);
            if (!DecorGroundPose(Site,Mesh,Point,Yaw,Scale,0,Pose,Box,&WalkCells)
                || DecorTouches(Used,Box.ExpandBy(4)) || Bounds.ContainsByPredicate([&](const FBox& B) { return B.Intersect(Box.ExpandBy(5)); }))
            {
                if (bAnchor && Trial>=2) { break; }
                continue;
            }
            auto& Member = Members.AddDefaulted_GetRef();
            Member.Element = Mesh.Element;
            Member.LocalTransform = Pose;
            Bounds.Add(Box);
        }
        if (Members.Num()<3) { continue; }
        Centers.Add(Anchor);
        const FName Group(*FString::Printf(TEXT("Stones %d"),Centers.Num()));
        for (auto& Member : Members) { Member.GroupName = Group; Output.Add(MoveTemp(Member)); }
        Used.Append(Bounds);
    }
}

struct FDecorWallRun
{
    int32 Axis;
    int32 Sign;
    double Plane;
    double Start;
    double End;

    bool Faces(const FBox& Box, double Distance) const
    {
        return Box.Min[Axis] <= Plane+Distance && Box.Max[Axis] >= Plane-Distance
            && Box.Max[1-Axis] > Start && Box.Min[1-Axis] < End;
    }
};

static bool DecorFitHanging(const FDecorWallRun& Run, double Along, const FDecorMesh& Mesh, bool bBanner,
    const TArray<FBox>& Walls, const FDecorSite& Site, const TArray<FBox>& Occupied, FTransform& Pose)
{
    const int32 Tangent = 1-Run.Axis;
    const double HalfWidth = Mesh.Bounds.GetExtent().X + 4;
    const double Left = Along-HalfWidth, Right = Along+HalfWidth;
    if (Left < Run.Start+10 || Right > Run.End-10) { return false; }
    const FBox* Backing = Walls.FindByPredicate([&](const FBox& Box)
        { return Along >= Box.Min[Tangent] && Along <= Box.Max[Tangent]; });
    if (!Backing) { return false; }
    const double Top = FMath::Min(Backing->Max.Z-20, Backing->Min.Z+(bBanner ? 244 : 216));
    const double Bottom = Top-Mesh.Bounds.GetSize().Z;
    if (Bottom < Backing->Min.Z+32) { return false; }
    const auto Face = [&Run](const FBox& Box) { return Run.Sign>0 ? Box.Min[Run.Axis] : Box.Max[Run.Axis]; };
    // Adjacent modules can support one hanging. Check actual continuous coverage over its entire width.
    double Covered = Left;
    double Front = Face(*Backing);
    for (const FBox& Box : Walls)
    {
        if (Box.Max[Tangent] < Covered || Box.Min[Tangent] > Covered+1.5 || Box.Min[2] > Bottom
            || Box.Max[2] < Top || FMath::Abs(Face(Box)-Face(*Backing)) > 6) { continue; }
        Covered = FMath::Max(Covered,Box.Max[Tangent]);
        Front = Run.Sign>0 ? FMath::Min(Front,Face(Box)) : FMath::Max(Front,Face(Box));
        if (Covered >= Right) { break; }
    }
    if (Covered < Right) { return false; }
    FVector Anchor = FVector::ZeroVector;
    Anchor[Tangent] = Along; Anchor[Run.Axis] = Front-Run.Sign*1.0; Anchor.Z = Top;
    FVector Inward = FVector::ZeroVector; Inward[Run.Axis] = -Run.Sign;
    const FRotator Rotation(0, Inward.Rotation().Yaw+90, 0); // Wall art faces local -Y.
    const FVector BackAnchor(Mesh.Bounds.GetCenter().X, Mesh.Bounds.Max.Y, Mesh.Bounds.Max.Z);
    Pose = FTransform(Rotation, Anchor-Rotation.RotateVector(BackAnchor));
    const FBox Box = Mesh.Bounds.TransformBy(Pose).ExpandBy(3);
    return !DecorTouches(Site.Entries,Box) && !DecorTouches(Site.Obstacles,Box) && !DecorTouches(Occupied,Box);
}

static void DecorPlaceCornerMoss(const FDecorSite& Site, const TArray<FDecorMesh>& Palette, float Chance,
    FRandomStream& Random, TArray<FDungeonElementPlacement>& Output)
{
    if (Palette.IsEmpty() || Chance <= 0) { return; }
    TArray<FBox> Used;
    for (const FBox& V : Site.Walls)
    {
        if (V.GetSize().Y <= V.GetSize().X) { continue; }
        for (const FBox& H : Site.Walls)
        {
            if (H.GetSize().X <= H.GetSize().Y) { continue; }
            for (int32 X : {-1, 1})
            {
                for (int32 Y : {-1, 1})
                {
                    FVector P(X > 0 ? V.Max.X : V.Min.X, Y > 0 ? H.Max.Y : H.Min.Y, V.Min.Z);
                    if (FMath::Abs((Y > 0 ? V.Min.Y : V.Max.Y) - P.Y) > 8
                        || FMath::Abs((X > 0 ? H.Min.X : H.Max.X) - P.X) > 8) { continue; }
                    double Height;
                    if (!DecorFloorAt(Site,P + FVector(12*X,12*Y,0),4,35,Height)) { continue; }
                    P += FVector(.6*X,.6*Y,Height-P.Z);
                    const double Yaw = X > 0 ? (Y > 0 ? 90 : 0) : (Y > 0 ? 180 : 270);
                    const FTransform Pose(FRotator(0,Yaw,0),P);
                    const FDecorMesh& Mesh = Palette[Random.RandHelper(Palette.Num())];
                    const FBox Box = Mesh.Bounds.TransformBy(Pose);
                    const FVector Arm = Mesh.Bounds.GetSize() * .85;
                    double Z;
                    if (DecorTouches(Used,Box) || DecorTouches(Site.Entries,Box)
                        || !DecorFloorAt(Site,Pose.TransformPosition({Arm.X,-4,0}),1,1,Z)
                        || !DecorFloorAt(Site,Pose.TransformPosition({4,-Arm.Y,0}),1,1,Z)
                        || Random.FRand() > Chance) { continue; }
                    auto& Item = Output.AddDefaulted_GetRef();
                    Item.Element = Mesh.Element;
                    Item.LocalTransform = Pose;
                    Used.Add(Box);
                }
            }
        }
    }
}

static TArray<FBox> DecorBackingWalls(const FDecorWallRun& Run, const FDecorSite& Site, int32 CellSize)
{
    const int32 Tangent = 1-Run.Axis;
    const double Reach = CellSize*.80 + 4;
    TArray<FBox> Walls;
    for (const FBox& Box : Site.Walls)
    {
        // A wall on the far side of the same strip faces another room.
        if (Run.Faces(Box,Reach) && (Box.GetCenter()[Run.Axis]-Run.Plane)*Run.Sign >= -Box.GetExtent()[Run.Axis]
            && Box.GetSize()[Tangent] >= Box.GetSize()[Run.Axis]*1.25) { Walls.Add(Box); }
    }
    Walls.Sort([Tangent](const FBox& A,const FBox& B) { return A.Min[Tangent] < B.Min[Tangent]; });
    return Walls;
}

static void DecorDressWall(const FDecorWallRun& Run, const TArray<FBox>& Walls, const FDecorSite& Site,
    const FDungeonEntityInstanceData& Room, const TArray<FDecorMesh>& Banners, const TArray<FDecorMesh>& Accents,
    int32 Cap, FRandomStream& Random, TArray<FBox>& Occupied, TArray<FDungeonElementPlacement>& Output)
{
    const int32 Tangent = 1-Run.Axis;
    const double Reach = Room.CellSize*.80 + 4;
    const double Center = (Run.Start+Run.End)*.5;
    double Axis = Center, Closest = TNumericLimits<double>::Max();
    for (const FDungeonOpeningFrame& Opening : Site.OpeningAxes)
    {
        const FVector2D Point = FVector2D(Opening.CenterTwice) * (Room.CellSize * .5);
        if (Opening.Outward[Run.Axis] != Run.Sign || !FMath::IsNearlyEqual(Point[Run.Axis],Run.Plane)) { continue; }
        const double Mid = Point[Tangent];
        if (Mid <= Run.Start || Mid >= Run.End) { continue; }
        if (FMath::Abs(Mid-Center) < Closest) { Axis = Mid; Closest = FMath::Abs(Mid-Center); }
    }
    const auto Add = [&](const FDecorMesh& Mesh,const FTransform& Pose)
    {
        auto& Item = Output.AddDefaulted_GetRef();
        Item.Element = Mesh.Element;
        Item.LocalTransform = Pose;
        Occupied.Add(Mesh.Bounds.TransformBy(Pose).ExpandBy(FVector(15,15,3)));
    };
    int32 ManualCount = 0;
    const FDecorMesh* ManualMesh = nullptr;
    double ManualAlong = 0;
    for (const auto& Banner : Site.ManualBanners)
    {
        if (Run.Faces(Banner.Bounds,Reach) && Banner.Bounds.GetCenter()[Tangent] >= Run.Start
            && Banner.Bounds.GetCenter()[Tangent] <= Run.End)
        {
            ++ManualCount;
            ManualAlong = Banner.Bounds.GetCenter()[Tangent];
            ManualMesh = Banners.FindByPredicate([&](const FDecorMesh& Item){ return Item.Element == Banner.Element; });
        }
    }
    int32 Remaining = Cap-ManualCount;
    if (Remaining>0 && !Banners.IsEmpty())
    {
        const FDecorMesh& Mesh = ManualMesh ? *ManualMesh : Banners[Random.RandHelper(Banners.Num())];
        FTransform A,B;
        if (ManualCount == 1 && ManualMesh && FMath::Abs(ManualAlong-Axis) > Mesh.Bounds.GetExtent().X+10
            && DecorFitHanging(Run,2*Axis-ManualAlong,Mesh,true,Walls,Site,Occupied,A))
        {
            Add(Mesh,A); --Remaining;
        }
        const double MinOffset = Mesh.Bounds.GetExtent().X+21;
        const double Available = FMath::Min(Axis-Run.Start,Run.End-Axis)-MinOffset;
        const double Ideal = FMath::Max(MinOffset, Available*.58);
        for (int32 Trial=0; Remaining>=2 && Trial<16; ++Trial)
        {
            const double Shift = ((Trial+1)/2)*26*(Trial%2 ? 1 : -1);
            const double Offset = Ideal+Shift;
            if (Offset < MinOffset || Offset > Available) { continue; }
            if (DecorFitHanging(Run,Axis-Offset,Mesh,true,Walls,Site,Occupied,A)
                && DecorFitHanging(Run,Axis+Offset,Mesh,true,Walls,Site,Occupied,B))
            {
                Add(Mesh,A); Add(Mesh,B); Remaining -= 2;
            }
        }
        if (Remaining == Cap && DecorFitHanging(Run,Axis,Mesh,true,Walls,Site,Occupied,A)) { Add(Mesh,A); }
    }
    if (!Accents.IsEmpty() && Run.End-Run.Start >= 250 && Random.FRand()<.34f)
    {
        const FDecorMesh& Mesh = Accents[Random.RandHelper(Accents.Num())];
        FTransform Pose;
        for (double Fraction : {.5,.24,.76})
        {
            if (DecorFitHanging(Run,FMath::Lerp(Run.Start,Run.End,Fraction),Mesh,false,Walls,Site,Occupied,Pose))
            { Add(Mesh,Pose); break; }
        }
    }
}

bool FDungeonEntityBuilder::BuildDecorations(const FDungeonRoomDecorations& Settings, int32 Seed,
    TConstArrayView<int32> SealedOpenings, FDungeonEntityInstanceData& Instance, FText& Error)
{
    const FGameplayTag Family = Instance.GetFamilyTag();
    if (!Settings.bEnabled || !FDungeonRoomDecorations::SupportsFloor(Family)) { Instance.Decorations.Reset(); return true; }
    const bool bDecorateWalls = Settings.bWalls && FDungeonRoomDecorations::SupportsWalls(Family);
    Instance.VegetationSeed = Seed;
    TArray<FDecorMesh> Pebbles, Banners, Accents, Moss;
    if (Settings.bFloor)
    {
        if (!FMath::IsWithinInclusive(Settings.PebbleDensity, 0.f, 20.f))
        {
            Error = FText::FromString(TEXT("Stone groups per 10 m² must be between 0 and 20."));
            return false;
        }
        if (!Settings.Validate(Error) || !DecorReadPalette(Settings.Pebbles,DungeonCraftTag_FloorDecor,Pebbles,Error)) { return false; }
        if ((!Settings.Grass.IsEmpty() || !Settings.Flowers.IsEmpty()) && !Settings.VegetationGraph)
        {
            Error = FText::FromString(TEXT("Choose a Floor Vegetation Graph for the grass and flower palettes."));
            return false;
        }
    }
    if (bDecorateWalls)
    {
        if (!FMath::IsFinite(Settings.CornerMossChance) || Settings.CornerMossChance<0 || Settings.CornerMossChance>1)
        {
            Error = FText::FromString(TEXT("Corner Moss Chance must be between 0 and 1."));
            return false;
        }
        if (!DecorReadPalette(Settings.Banners,DungeonCraftTag_WallDecor,Banners,Error)
            || !DecorReadPalette(Settings.WallAccents,DungeonCraftTag_WallDecor,Accents,Error)
            || !DecorReadPalette(Settings.WallFootMoss,DungeonCraftTag_WallDecor,Moss,Error)) { return false; }
    }
    if (Pebbles.IsEmpty() && Banners.IsEmpty() && Accents.IsEmpty() && Moss.IsEmpty())
    { Instance.Decorations.Reset(); return true; }
    const FDecorSite Site = DecorGatherSite(Settings, Instance, SealedOpenings,
        bDecorateWalls ? EDecorSiteUse::FloorAndWallDecorations : EDecorSiteUse::FloorDecorations);
    TArray<FDungeonElementPlacement> Result;
    TArray<FBox> Occupied;
    FRandomStream WallRandom(HashCombineFast(Seed,0xc74b1a36u));
    FRandomStream MossRandom(HashCombineFast(Seed,0xac41f57bu));
    DecorPlaceCornerMoss(Site,Moss,Settings.CornerMossChance,MossRandom,Result);
    for (int32 First=0; First<Site.Edges.Num();)
    {
        const FWallEdge& E = Site.Edges[First];
        int32 Last = First+1;
        while (Last<Site.Edges.Num() && Site.Edges[Last].Axis==E.Axis && Site.Edges[Last].Sign==E.Sign
            && Site.Edges[Last].Line==E.Line && Site.Edges[Last].Along==Site.Edges[Last-1].Along+1) { ++Last; }
        const double Size = Instance.CellSize;
        const FDecorWallRun Run{E.Axis,E.Sign,E.Line*Size,E.Along*Size,(Site.Edges[Last-1].Along+1)*Size};
        const TArray<FBox> Walls = DecorBackingWalls(Run,Site,Instance.CellSize);
        if (!Walls.IsEmpty())
        {
            DecorDressWall(Run,Walls,Site,Instance,Banners,Accents,FMath::Clamp(Settings.MaxBannersPerWall,0,16),WallRandom,Occupied,Result);
        }
        First = Last;
    }
    TArray<FBox> GroundFootprints;
    DecorScatterPebbles(Instance,Site,Pebbles,Settings.PebbleDensity,FRandomStream(HashCombineFast(Seed,0xb7e31265u)),GroundFootprints,Result);
    Instance.Decorations = MoveTemp(Result);
    return true;
}

static void DecorScatterMeadowBrush(const FDungeonVegetationPalette& Settings, const TArray<FDecorMesh>& Grass,
    const TArray<FDecorMesh>& Flowers, const FRandomStream& Centers, int32 Seed, int32 Attempt,
    TFunctionRef<void(const FDecorMesh&, FVector2D, double, const FRandomStream&)> Place)
{
    const double Radius = Settings.BrushRadius * Centers.FRandRange(.78f,1.16f);
    const double Width = Radius * Centers.FRandRange(.48f,.85f);
    const double Heading = Centers.FRandRange(0,2*PI);
    const FVector2D Along(FMath::Cos(Heading),FMath::Sin(Heading)), Across(-Along.Y,Along.X);
    const double Area = PI*Radius*Width/10000.;
    const auto Scatter = [&](const TArray<FDecorMesh>& Palette, float Density, int32 Salt)
    {
        if (Palette.IsEmpty() || Density <= 0) { return; }
        FRandomStream R(HashCombineFast(HashCombineFast(Seed,Attempt),Salt));
        const int32 Trials = FMath::FloorToInt(Area*Density+R.FRand());
        for (int32 I=0; I<Trials; ++I)
        {
            const double Radial = FMath::Sqrt(R.FRand()), Angle = R.FRandRange(0,2*PI);
            if (R.FRand() > 1-FMath::SmoothStep(.40,1.,Radial)) { continue; }
            const FVector2D Offset = Along*(Radius*Radial*FMath::Cos(Angle)) + Across*(Width*Radial*FMath::Sin(Angle));
            const FDecorMesh& Mesh = Palette[R.RandHelper(Palette.Num())];
            const double Scale = R.FRandRange(.82f,1.18f) * FMath::Lerp(1.,.78,Radial);
            Place(Mesh, Offset, Scale, R);
        }
    };
    Scatter(Grass,Settings.TuftDensity,0x5861);
    Scatter(Flowers,Settings.FlowerDensity,0x2459);
}

void FDungeonEntityBuilder::SampleVegetation(const FDungeonRoomDecorations& Settings, const FDungeonEntityInstanceData& Room,
    int32 Seed, TArray<FDungeonVegetationSample>& Samples)
{
    TArray<FDecorMesh> Grass, Flowers;
    FText Error;
    if (Settings.GrassDensity <= 0 || !DecorReadPalette(Settings.Grass,DungeonCraftTag_FloorDecor,Grass,Error)
        || !DecorReadPalette(Settings.Flowers,DungeonCraftTag_FloorDecor,Flowers,Error)) { return; }
    const FDecorSite Site = DecorGatherSite(Settings,Room,{},EDecorSiteUse::Vegetation);
    if (Site.Floors.IsEmpty()) { return; }
    FRandomStream Centers(Seed);
    const int32 Count = DecorGroundTarget(Site.FloorAreaEnds.Last(),Settings.GrassDensity,Centers);
    TArray<FVector> Used;
    for (int32 Attempt=0; Used.Num()<Count && Attempt<Count*12; ++Attempt)
    {
        const FFloorPatch& Floor = DecorPickFloor(Site,Centers);
        const double X = Centers.FRandRange(Floor.Bounds.Min.X,Floor.Bounds.Max.X);
        const double Y = Centers.FRandRange(Floor.Bounds.Min.Y,Floor.Bounds.Max.Y);
        const FVector Center = Floor.Placement->LocalTransform.TransformPosition({X,Y,Floor.Bounds.Max.Z});
        const FBox Root(Center-FVector(3),Center+FVector(3));
        if (DecorTouches(Site.Obstacles,Root) || DecorTouches(Site.Walls,Root)
            || Used.ContainsByPredicate([&](const FVector& P){ return FVector::DistSquared(P,Center)<FMath::Square(Settings.BrushRadius*.85); })) { continue; }
        Used.Add(Center);
        DecorScatterMeadowBrush(Settings, Grass, Flowers, Centers, Seed, Attempt,
            [&](const FDecorMesh& Mesh, FVector2D Offset, double Scale, const FRandomStream& Random)
            {
                const FVector Point = Center + FVector(Offset, 0);
                FTransform Pose;
                FBox Bounds(ForceInit);
                if (!DecorSameGround(Site, Center, Point) || !DecorGroundPose(Site, Mesh, Point, Random.FRandRange(0,360),
                    Scale, FMath::Clamp(-Mesh.Bounds.Min.Z, 0., .8), Pose, Bounds)) { return; }
                Samples.Add({Mesh.Element, Pose, FVector2D(Center)});
            });
    }
}

