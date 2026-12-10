#include "Services/Entities/EntityPartSlots.h"
#include "Models/Elements/ElementListItem.h"

#include "Element/DungeonElement.h"
#include "Entity/DungeonEntity.h"
#include "ScopedTransaction.h"
#include "Services/Entities/EntityEdit.h"
#include "Shared/Preview/DungeonElementPreview.h"
#include "UObject/StrongObjectPtr.h"

static bool FitEntitySlotElement(UWorld* World, UDungeonElement* Element, FGameplayTag RequiredTag,
    int32 CellSize, int32 DoorWidth, FDungeonElementPlacement& Result, FText& Error,
    int32 WallLength, FVector2D* Footprint = nullptr)
{
    Error = FText::GetEmpty();
    if (!World || !IsValid(Element) || !Element->Tags.HasTag(RequiredTag) || CellSize < 1 || CellSize > 10000)
    {
        Error = FText::FromString(TEXT("Choose a resource with the required element tag and a valid Cell Size."));
        return false;
    }

    FQuat Rotation = FQuat::Identity;
    FDungeonElementPreview Preview;
    FBox Bounds(ForceInit);
    if (WallLength > 0)
    {
        Bounds = Element->GetStraightWallBounds(&Rotation);
    }
    else
    {
        Preview.Update(World, Element, FTransform::Identity);
        Bounds = Preview.GetBounds();
    }
    FVector Size = Bounds.GetSize();
    if (!Bounds.IsValid || Size.ContainsNaN() || Size.X <= UE_KINDA_SMALL_NUMBER
        || Size.Y <= UE_KINDA_SMALL_NUMBER || (RequiredTag != DungeonCraftTag_ElementFloor && Size.Z <= UE_KINDA_SMALL_NUMBER))
    {
        Error = FText::FromString(TEXT("The element needs a model with valid bounds."));
        return false;
    }

    FVector Scale = FVector::OneVector;
    if (RequiredTag == DungeonCraftTag_ElementDoor)
    {
        // Align the longer model axis to the width of the doorway.
        if (Size.X > Size.Y + 0.1)
        {
            Rotation = FRotator(0, 90, 0).Quaternion();
            Preview.Update(World, Element, FTransform(Rotation));
            Bounds = Preview.GetBounds();
            Size = Bounds.GetSize();
        }
        constexpr double Tolerance = 0.1;
        if (!Bounds.IsValid || Size.ContainsNaN() || Size.X > CellSize + Tolerance
            || Size.Y > CellSize * DoorWidth + Tolerance || Size.Y <= CellSize * (DoorWidth - 1))
        {
            Error = FText::FromString(TEXT("The door model does not fit the selected width."));
            return false;
        }
    }
    else if (WallLength > 0)
    {
        if (!FMath::IsNearlyEqual(Size.X, static_cast<double>(WallLength), 0.1) || WallLength % CellSize != 0)
        {
            Error = FText::Format(FText::FromString(TEXT("Choose a wall with a {0} cm long side. Cell Size must divide its length.")),
                FText::AsNumber(WallLength));
            return false;
        }
    }
    else if (RequiredTag == DungeonCraftTag_ElementFloor)
    {
        Scale.X = CellSize / Size.X;
        Scale.Y = CellSize / Size.Y;
    }

    FVector Anchor(Bounds.GetCenter().X, Bounds.GetCenter().Y,
        RequiredTag == DungeonCraftTag_ElementFloor ? Bounds.Max.Z : Bounds.Min.Z);
    // In slot space +Y faces the floor. Seat that face on the shared grid edge.
    if (WallLength > 0) { Anchor.Y = Bounds.Max.Y - 0.5 * CellSize; }
    if (Footprint) { *Footprint = FVector2D(Size.X, Size.Y); }
    Result.Element = Element;
    Result.LocalTransform = FTransform(Rotation, -Rotation.RotateVector(Rotation.UnrotateVector(Anchor) * Scale), Scale);
    return true;
}

static bool FitEntitySlotCorners(UWorld* World, FDungeonRoomParts& Parts, FText& Error)
{
    double WallHeight = 0;
    double WallCenter = 0;
    for (const FDungeonElementPlacement* Part : {&Parts.Wall1m, &Parts.Wall2m})
    {
        if (!Part->Element) { continue; }
        FDungeonElementPreview Wall;
        Wall.Update(World, Part->Element, Part->LocalTransform);
        const double Height = Wall.GetBounds().GetSize().Z;
        if (!Wall.GetBounds().IsValid || !FMath::IsFinite(Height) || Height <= UE_KINDA_SMALL_NUMBER)
        {
            Error = FText::FromString(TEXT("Walls need valid model heights."));
            return false;
        }
        if (WallHeight > 0 && !FMath::IsNearlyEqual(WallHeight, Height, 0.1))
        {
            Error = FText::FromString(TEXT("Wall 1m and Wall 2m must have the same height."));
            return false;
        }
        if (WallHeight == 0) { WallCenter = Wall.GetBounds().GetCenter().Y; }
        WallHeight = Height;
    }
    if (WallHeight <= 0) { return true; }
    for (FDungeonElementPlacement* Part : {&Parts.Corner, &Parts.InnerCorner})
    {
        if (!Part->Element) { continue; }
        FDungeonElementPreview Corner;
        Corner.Update(World, Part->Element, Part->LocalTransform);
        const double CornerHeight = Corner.GetBounds().GetSize().Z;
        if (!Corner.GetBounds().IsValid || !FMath::IsFinite(CornerHeight) || CornerHeight <= UE_KINDA_SMALL_NUMBER)
        {
            Error = FText::FromString(TEXT("Corners need valid model heights."));
            return false;
        }
        FTransform& Transform = Part->LocalTransform;
        // The coping stands proud of the wall so their overlapping tops have a single visible face.
        const FVector HeightScale(1, 1, 1.02 * WallHeight / CornerHeight);
        Transform.SetScale3D(Transform.GetScale3D() * HeightScale);
        const double Center = Part == &Parts.Corner ? WallCenter : -WallCenter;
        Transform.SetLocation(FVector(Center, Center, Transform.GetLocation().Z * HeightScale.Z));
    }
    return true;
}

FDungeonElementPlacement* FEntityPartSlots::GetRoomPart(FDungeonRoomParts& Parts, EDungeonEntityElementSlot Slot)
{
    switch (Slot)
    {
    case EDungeonEntityElementSlot::Floor: return Parts.Floors.IsEmpty() ? nullptr : &Parts.Floors[0];
    case EDungeonEntityElementSlot::Wall1m: return &Parts.Wall1m;
    case EDungeonEntityElementSlot::Wall2m: return &Parts.Wall2m;
    case EDungeonEntityElementSlot::Corner: return &Parts.Corner;
    case EDungeonEntityElementSlot::InnerCorner: return &Parts.InnerCorner;
    default: return nullptr;
    }
}

static FGameplayTag EntitySlotTag(EDungeonEntityElementSlot Slot)
{
    if (Slot == EDungeonEntityElementSlot::Floor) { return DungeonCraftTag_ElementFloor; }
    return Slot == EDungeonEntityElementSlot::Door ? DungeonCraftTag_ElementDoor : DungeonCraftTag_ElementWall;
}

static bool EntitySlotMatchesShape(EDungeonWallShape Shape, EDungeonEntityElementSlot Slot)
{
    if (Slot == EDungeonEntityElementSlot::Corner) { return Shape == EDungeonWallShape::OuterCorner; }
    if (Slot == EDungeonEntityElementSlot::InnerCorner) { return Shape == EDungeonWallShape::InnerCorner; }
    return Shape == EDungeonWallShape::Straight;
}

bool FEntityPartSlots::MatchesRuleElement(const FDungeonElementListItem& Item, EDungeonEntityElementSlot Slot)
{
    const FGameplayTag RequiredTag = EntitySlotTag(Slot);
    return Item.Tags.HasTag(RequiredTag) && (RequiredTag != DungeonCraftTag_ElementWall || EntitySlotMatchesShape(Item.WallShape, Slot));
}


static int32 GetRoomWallLength(const UDungeonElement& Element, FText& Error)
{
    Error = FText::GetEmpty();
    const FBox Bounds = Element.GetStraightWallBounds();
    const double Length = Bounds.GetSize().X;
    if (Bounds.IsValid)
    {
        if (FMath::IsNearlyEqual(Length, 100.0, 0.1)) { return 100; }
        if (FMath::IsNearlyEqual(Length, 200.0, 0.1)) { return 200; }
    }
    Error = FText::FromString(TEXT("Choose a wall with a 1m or 2m long side."));
    return 0;
}

bool FEntityPartSlots::FindRoomSlot(const FAssetData& BrushAsset, EDungeonEntityElementSlot& Slot, FText& Error)
{
    const TStrongObjectPtr<UDungeonElement> Element(Cast<UDungeonElement>(BrushAsset.GetAsset()));
    if (Element.IsValid() && Element->Tags.HasTag(DungeonCraftTag_ElementFloor))
    {
        Slot = EDungeonEntityElementSlot::Floor;
    }
    else if (Element.IsValid() && Element->Tags.HasTag(DungeonCraftTag_ElementWall))
    {
        if (Element->WallShape == EDungeonWallShape::OuterCorner) { Slot = EDungeonEntityElementSlot::Corner; }
        else if (Element->WallShape == EDungeonWallShape::InnerCorner) { Slot = EDungeonEntityElementSlot::InnerCorner; }
        else if (Element->WallShape != EDungeonWallShape::Straight)
        {
            Error = FText::FromString(TEXT("Set the wall element's Wall Shape before using Rectangle."));
            return false;
        }
        else
        {
            const int32 Length = GetRoomWallLength(*Element.Get(), Error);
            if (Length == 0) { return false; }
            Slot = Length == 100 ? EDungeonEntityElementSlot::Wall1m : EDungeonEntityElementSlot::Wall2m;
        }
    }
    else
    {
        Error = FText::FromString(TEXT("Rectangle needs Floor or Wall elements. Use Paint for other element types."));
        return false;
    }
    return true;
}

static bool PrepareEntitySlot(const UDungeonEntity& Entity, FDungeonRoomParts& Parts, FDungeonDoorRules& Door,
    UWorld* World, EDungeonEntityElementSlot Slot, UDungeonElement* Element, FText& Error, bool bToggleRoomFloor)
{
    Error = FText::GetEmpty();
    FDungeonElementPlacement Pending;
    const bool bRoom = Entity.GetFamilyTag() == DungeonCraftTag_EntityRoom;
    const bool bFloor = Slot == EDungeonEntityElementSlot::Floor;
    const int32 WallLength = Slot == EDungeonEntityElementSlot::Wall1m ? 100 : Slot == EDungeonEntityElementSlot::Wall2m ? 200 : 0;
    const FGameplayTag RequiredTag = EntitySlotTag(Slot);
    if ((!bRoom && (Entity.GetFamilyTag() != DungeonCraftTag_EntityDoor || (!bFloor && Slot != EDungeonEntityElementSlot::Door)))
        || (bRoom && !bFloor && !FEntityPartSlots::GetRoomPart(Parts, Slot)))
    {
        Error = FText::FromString(TEXT("This element slot does not belong to the selected entity."));
        return false;
    }
    if (Element && (!Element->Tags.HasTag(RequiredTag) || (RequiredTag == DungeonCraftTag_ElementWall && !EntitySlotMatchesShape(Element->WallShape, Slot))))
    {
        Error = FText::FromString(TEXT("Choose an element that matches the slot's element tag and shape."));
        return false;
    }
    if (bRoom && bFloor)
    {
        if (!Element)
        {
            Parts.Floors.Reset();
            return true;
        }
        const int32 Index = Parts.Floors.IndexOfByPredicate([Element](const FDungeonElementPlacement& Floor)
            { return Floor.Element == Element; });
        if (bToggleRoomFloor && Index != INDEX_NONE)
        {
            Parts.Floors.RemoveAt(Index);
            return true;
        }
        if (!FitEntitySlotElement(World, Element, RequiredTag, Entity.CellSize, 1, Pending, Error, 0)) { return false; }
        if (Index != INDEX_NONE) { Parts.Floors[Index] = MoveTemp(Pending); }
        else { Parts.Floors.Add(MoveTemp(Pending)); }
        return true;
    }
    FVector2D Footprint = FVector2D::ZeroVector;
    if (Element && !FitEntitySlotElement(World, Element, RequiredTag, Entity.CellSize, Door.Width,
        Pending, Error, WallLength, &Footprint)) { return false; }
    if (bRoom)
    {
        *FEntityPartSlots::GetRoomPart(Parts, Slot) = Pending;
        if (!FitEntitySlotCorners(World, Parts, Error)) { return false; }
    }
    else if (bFloor) { Door.Floor = MoveTemp(Pending); }
    else { Door.Door = MoveTemp(Pending); Door.DoorFootprint = Footprint; }
    return true;
}

bool FEntityPartSlots::SetRuleElement(UDungeonEntity& Entity, UWorld* World, EDungeonEntityElementSlot Slot,
    const FAssetData& Asset, FText& Error, bool bToggleRoomFloor)
{
    FDungeonRoomParts Parts = Entity.RoomParts;
    FDungeonDoorRules Door = Entity.DoorRules;
    const TStrongObjectPtr<UDungeonElement> Element(Asset.IsValid() ? Cast<UDungeonElement>(Asset.GetAsset()) : nullptr);
    if (Asset.IsValid() && !Element.IsValid())
    {
        Error = FText::FromString(TEXT("Choose a valid element."));
        return false;
    }
    if (!PrepareEntitySlot(Entity, Parts, Door, World, Slot, Element.Get(), Error, bToggleRoomFloor)) { return false; }
    const bool bRoom = Entity.GetFamilyTag() == DungeonCraftTag_EntityRoom;
    if (bRoom ? FDungeonRoomParts::StaticStruct()->CompareScriptStruct(&Entity.RoomParts, &Parts, 0)
        : FDungeonDoorRules::StaticStruct()->CompareScriptStruct(&Entity.DoorRules, &Door, 0)) { return false; }
    const FScopedTransaction Transaction(FText::FromString(TEXT("Set Entity Element")));
    Entity.Modify();
    if (Entity.GetFamilyTag() == DungeonCraftTag_EntityRoom)
    {
        Entity.RoomParts = MoveTemp(Parts);
        FEntityEdit::NotifyPropertyChanged(Entity, GET_MEMBER_NAME_CHECKED(UDungeonEntity, RoomParts));
    }
    else
    {
        Entity.DoorRules = MoveTemp(Door);
        FEntityEdit::NotifyPropertyChanged(Entity, GET_MEMBER_NAME_CHECKED(UDungeonEntity, DoorRules));
    }
    return true;
}
