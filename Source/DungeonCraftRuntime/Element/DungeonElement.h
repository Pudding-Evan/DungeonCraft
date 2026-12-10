#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DungeonCraftTags.h"
#include "Element/DungeonWallShape.h"
#include "GameplayTagContainer.h"
#include "DungeonElement.generated.h"

class AActor;
class USkeletalMesh;
class UStaticMesh;

// Pavement joints in mesh-local Unreal centimeters, at the walking surface.
USTRUCT()
struct FDungeonFloorSeam
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Floor")
    FVector Start{FVector::ZeroVector};

    UPROPERTY(EditAnywhere, Category = "Floor")
    FVector End{FVector::ZeroVector};
};

UCLASS(Abstract)
class DCR_API UDungeonElement : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, AssetRegistrySearchable, Category = "Element", meta = (Categories = "Craft.Element"))
    FGameplayTagContainer Tags;

    UPROPERTY(EditAnywhere, AssetRegistrySearchable, Category = "Element",
        meta = (EditCondition = "IsWall || WallShape != EDungeonWallShape::Unspecified", EditConditionHides))
    EDungeonWallShape WallShape{EDungeonWallShape::Unspecified};

    // Floor-edge walls stand inside the last tile and leave its center walkable.
    UPROPERTY(EditAnywhere, Category = "Element",
        meta = (EditCondition = "IsWall || WallPlacement != EDungeonWallPlacement::OutsideCell", EditConditionHides))
    EDungeonWallPlacement WallPlacement{EDungeonWallPlacement::OutsideCell};

    UPROPERTY(EditAnywhere, Category = "Element", meta = (DisplayName = "Blocks Sight"))
    bool bBlocksSight{false};

    UPROPERTY(EditAnywhere, AssetRegistrySearchable, Category = "Element")
    FText DisplayName;

    // Source geometry in element-local centimeters, including its offset from the pivot.
    UPROPERTY(VisibleAnywhere, Category = "Element", meta = (DisplayName = "Local AABB"))
    FBox LocalBounds{ForceInit};

#if WITH_EDITOR
    FBox GetStraightWallBounds(FQuat* Rotation = nullptr) const;
    virtual bool RefreshLocalBounds();
    virtual void PreSave(FObjectPreSaveContext SaveContext) override;
    virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif
    FGameplayTag GetTypeTag() const { return FDungeonCraftTags::GetElementType(Tags); }
    FBox GetLocalBounds() const;

    UFUNCTION()
    bool IsWall() const { return Tags.HasTag(DungeonCraftTag_ElementWall); }

    UFUNCTION()
    bool RequiresWallBase() const { return IsWall() && bBlocksSight; }

    bool ValidateConfiguration(FText& Error) const;
    bool GetGridBoxes(TArray<FBox>& Boxes) const;
};

UCLASS()
class DCR_API UDungeonStaticMeshElement : public UDungeonElement
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Element")
    TSoftObjectPtr<UStaticMesh> Mesh;

    UPROPERTY(EditAnywhere, Category = "Element", meta = (EditCondition = "RequiresWallBase", EditConditionHides,
        ToolTip = "Material slots for the part above the wall base. The camera can hide these slots together."))
    TArray<FName> WallBodyMaterialSlots;

    bool GetWallBodyMaterialIndices(const UStaticMesh& WallMesh, TArray<int32>& Indices) const;

    UFUNCTION()
    bool IsFloor() const { return Tags.HasTag(DungeonCraftTag_ElementFloor); }

    UPROPERTY(EditAnywhere, Category = "Element", meta = (EditCondition = "IsFloor", EditConditionHides))
    TArray<FDungeonFloorSeam> FloorSeams;
};

UCLASS()
class DCR_API UDungeonSkeletalMeshElement : public UDungeonElement
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Element")
    TSoftObjectPtr<USkeletalMesh> SkeletalMesh;
};

UCLASS()
class DCR_API UDungeonActorElement : public UDungeonElement
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Element")
    TSoftClassPtr<AActor> ActorClass;

#if WITH_EDITOR
    virtual bool RefreshLocalBounds() override;
    void InvalidateGridBoxes();
#endif
    const TArray<FBox>& GetActorGridBoxes() const;

private:
    // Cooked actors use mesh bounds measured after their construction script runs.
    UPROPERTY()
    TArray<FBox> GridBoxes;
#if WITH_EDITOR
    mutable TOptional<TArray<FBox>> EditorGridBoxes;
#endif
};
