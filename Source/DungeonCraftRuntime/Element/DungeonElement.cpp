#include "Element/DungeonElement.h"

#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#if WITH_EDITOR
#include "Components/MeshComponent.h"
#include "GameFramework/Actor.h"
#include "PreviewScene.h"
#include "UObject/ObjectSaveContext.h"
#endif

FBox UDungeonElement::GetLocalBounds() const
{
#if WITH_EDITOR
    // In-memory authoring tools can assign a source before there is an asset to save.
    if (!IsAsset() && !LocalBounds.IsValid)
    {
        if (const auto* Static = Cast<UDungeonStaticMeshElement>(this))
        {
            if (const UStaticMesh* Mesh = Static->Mesh.Get()) { return Mesh->GetBoundingBox(); }
        }
        else if (const auto* Skeletal = Cast<UDungeonSkeletalMeshElement>(this))
        {
            if (const USkeletalMesh* Mesh = Skeletal->SkeletalMesh.Get()) { return Mesh->GetImportedBounds().GetBox(); }
        }
        else if (const auto* Actor = Cast<UDungeonActorElement>(this); Actor && Actor->ActorClass.Get())
        {
            FBox Box(ForceInit);
            for (const FBox& Part : Actor->GetActorGridBoxes()) { Box += Part; }
            return Box.IsValid ? Box : FBox(FVector::ZeroVector, FVector::ZeroVector);
        }
    }
#endif
    return LocalBounds;
}

bool UDungeonElement::GetGridBoxes(TArray<FBox>& Boxes) const
{
    if (const auto* Actor = Cast<UDungeonActorElement>(this))
    {
        Boxes = Actor->GetActorGridBoxes();
        return true;
    }
    const FBox Box = GetLocalBounds();
    if (!Box.IsValid) { return false; }
    Boxes.Add(Box);
    return true;
}

#if WITH_EDITOR
FBox UDungeonElement::GetStraightWallBounds(FQuat* Rotation) const
{
    const FBox Bounds = GetLocalBounds();
    const FVector Size = Bounds.GetSize();
    // Room slots run along X. Keep X for a square footprint.
    const FQuat Alignment = Bounds.IsValid && Size.Y > Size.X + 0.1
        ? FRotator(0, -90, 0).Quaternion() : FQuat::Identity;
    if (Rotation) { *Rotation = Alignment; }
    return Bounds.IsValid ? Bounds.TransformBy(FTransform(Alignment)) : Bounds;
}

bool UDungeonElement::RefreshLocalBounds()
{
    FBox Box(ForceInit);
    if (const auto* Static = Cast<UDungeonStaticMeshElement>(this))
    {
        if (const UStaticMesh* Mesh = Static->Mesh.LoadSynchronous()) { Box = Mesh->GetBoundingBox(); }
    }
    else if (const auto* Skeletal = Cast<UDungeonSkeletalMeshElement>(this))
    {
        if (const USkeletalMesh* Mesh = Skeletal->SkeletalMesh.LoadSynchronous()) { Box = Mesh->GetImportedBounds().GetBox(); }
    }
    if (LocalBounds.Equals(Box)) { return false; }
    LocalBounds = Box;
    return true;
}

void UDungeonElement::PreSave(FObjectPreSaveContext SaveContext)
{
    if (IsAsset() && !SaveContext.IsCooking()) { RefreshLocalBounds(); }
    Super::PreSave(SaveContext);
}

void UDungeonElement::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
    const FName Name = Event.GetMemberPropertyName();
    if (Name == GET_MEMBER_NAME_CHECKED(UDungeonActorElement, ActorClass))
    {
        CastChecked<UDungeonActorElement>(this)->InvalidateGridBoxes();
        RefreshLocalBounds();
    }
    else if (Name == GET_MEMBER_NAME_CHECKED(UDungeonStaticMeshElement, Mesh)
        || Name == GET_MEMBER_NAME_CHECKED(UDungeonSkeletalMeshElement, SkeletalMesh)) { RefreshLocalBounds(); }
    Super::PostEditChangeProperty(Event);
}

static TArray<FBox> DungeonMeasureActorGridBoxes(UClass* Class)
{
    TArray<FBox> Boxes;
    if (!Class || Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists)) { return Boxes; }
    FPreviewScene Scene(FPreviewScene::ConstructionValues().SetCreateDefaultLighting(false).SetTransactional(false));
    FActorSpawnParameters Params;
    Params.ObjectFlags = RF_Transient;
    Params.bTemporaryEditorActor = true;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Actor = Scene.GetWorld()->SpawnActor<AActor>(Class, FTransform::Identity, Params);
    if (!Actor) { return Boxes; }
    TInlineComponentArray<UMeshComponent*> Meshes;
    Actor->GetComponents(Meshes, true);
    for (const UMeshComponent* Mesh : Meshes)
    {
        if (Mesh->IsEditorOnly() || !Mesh->IsRegistered() || !Mesh->IsVisible()) { continue; }
        const FBox Box = Mesh->CalcBounds(Mesh->GetComponentTransform()).GetBox();
        if (Box.IsValid && Box.GetSize().GetMax() > UE_KINDA_SMALL_NUMBER) { Boxes.Add(Box); }
    }
    return Boxes;
}

void UDungeonActorElement::InvalidateGridBoxes()
{
    EditorGridBoxes.Reset();
}

bool UDungeonActorElement::RefreshLocalBounds()
{
    if (!EditorGridBoxes.IsSet()) { EditorGridBoxes = DungeonMeasureActorGridBoxes(ActorClass.LoadSynchronous()); }
    const TArray<FBox>& Measured = EditorGridBoxes.GetValue();
    FBox Box(ForceInit);
    for (const FBox& Part : Measured) { Box += Part; }
    // A visual-less actor occupies no grid cells and its bounds reduce to its pivot.
    if (!Box.IsValid && ActorClass.Get()) { Box = FBox(FVector::ZeroVector, FVector::ZeroVector); }
    if (LocalBounds.Equals(Box) && GridBoxes == Measured) { return false; }
    LocalBounds = Box;
    GridBoxes = Measured;
    return true;
}
#endif

const TArray<FBox>& UDungeonActorElement::GetActorGridBoxes() const
{
#if WITH_EDITOR
    if (!IsAsset())
    {
        if (!EditorGridBoxes.IsSet()) { EditorGridBoxes = DungeonMeasureActorGridBoxes(ActorClass.LoadSynchronous()); }
        return EditorGridBoxes.GetValue();
    }
#endif
    return GridBoxes;
}

bool UDungeonElement::ValidateConfiguration(FText& Error) const
{
    Error = FText::GetEmpty();
    if (!GetTypeTag().IsValid())
    {
        Error = FText::Format(FText::FromString(TEXT("Element '{0}' needs one identity under Craft.Element (for example Craft.Element.Prop).")),
            FText::FromString(GetPathName()));
        return false;
    }
    if (static_cast<uint8>(WallShape) > static_cast<uint8>(EDungeonWallShape::InnerCorner))
    {
        Error = FText::Format(FText::FromString(TEXT("Element '{0}' has an invalid Wall Shape.")),
            FText::FromString(GetPathName()));
        return false;
    }
    if (!IsWall() && WallShape != EDungeonWallShape::Unspecified)
    {
        Error = FText::Format(FText::FromString(TEXT("Element '{0}' needs a Craft.Element.Wall tag to use Wall Shape.")),
            FText::FromString(GetPathName()));
        return false;
    }

    if (WallPlacement != EDungeonWallPlacement::OutsideCell && (!IsWall() || WallPlacement != EDungeonWallPlacement::FloorEdge))
    {
        Error = FText::Format(FText::FromString(TEXT("Element '{0}' needs a valid Wall Placement and wall tag.")), FText::FromString(GetPathName()));
        return false;
    }

    bool bHasResource = false;
    if (const auto* StaticElement = Cast<UDungeonStaticMeshElement>(this))
    {
        bHasResource = !StaticElement->Mesh.IsNull();
        if (StaticElement->IsFloor())
        {
            for (const FDungeonFloorSeam& Seam : StaticElement->FloorSeams)
            {
                if (Seam.Start.ContainsNaN() || Seam.End.ContainsNaN() || Seam.Start.Equals(Seam.End))
                {
                    Error = FText::Format(FText::FromString(TEXT("Floor '{0}' needs two distinct finite endpoints for each seam.")),
                        FText::FromString(GetPathName()));
                    return false;
                }
            }
        }
    }
    else if (const auto* SkeletalElement = Cast<UDungeonSkeletalMeshElement>(this))
    {
        bHasResource = !SkeletalElement->SkeletalMesh.IsNull();
    }
    else if (const auto* ActorElement = Cast<UDungeonActorElement>(this))
    {
        bHasResource = !ActorElement->ActorClass.IsNull();
    }
    if (!bHasResource)
    {
        Error = FText::Format(FText::FromString(TEXT("Element '{0}' needs a mesh or Actor class.")), FText::FromString(GetPathName()));
        return false;
    }
    const FBox Box = GetLocalBounds();
    if (!Box.IsValid || Box.Min.ContainsNaN() || Box.Max.ContainsNaN())
    {
        Error = FText::Format(FText::FromString(TEXT("Element '{0}' needs local bounds from its source geometry.")), FText::FromString(GetPathName()));
        return false;
    }
    if (RequiresWallBase())
    {
        const auto* Wall = Cast<UDungeonStaticMeshElement>(this);
        const UStaticMesh* WallMesh = Wall ? Wall->Mesh.LoadSynchronous() : nullptr;
        TArray<int32> BodyIndices;
        if (!WallMesh || !Wall->GetWallBodyMaterialIndices(*WallMesh, BodyIndices))
        {
            Error = FText::Format(FText::FromString(TEXT("Sight-blocking wall '{0}' needs a static mesh with separate wall base and Wall Body Material Slots.")),
                FText::FromString(GetPathName()));
            return false;
        }
    }
    return true;
}

bool UDungeonStaticMeshElement::GetWallBodyMaterialIndices(const UStaticMesh& WallMesh, TArray<int32>& Indices) const
{
    Indices.Reset();
    for (const FName Slot : WallBodyMaterialSlots)
    {
        const int32 Index = WallMesh.GetMaterialIndex(Slot);
        if (Index == INDEX_NONE) { return false; }
        Indices.AddUnique(Index);
    }
    return !Indices.IsEmpty() && Indices.Num() < WallMesh.GetStaticMaterials().Num();
}
