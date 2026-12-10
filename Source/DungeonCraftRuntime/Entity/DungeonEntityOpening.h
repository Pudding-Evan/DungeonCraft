#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "DungeonEntityOpening.generated.h"

struct FDungeonGridTransform;

struct DCR_API FDungeonOpeningFrame
{
    FIntPoint CenterTwice{FIntPoint::ZeroValue};
    FIntPoint Outward{FIntPoint::ZeroValue};

    FDungeonOpeningFrame Transformed(const FDungeonGridTransform& Pose) const;
    bool IsAlignedWith(const FDungeonOpeningFrame& Other) const
    {
        return CenterTwice == Other.CenterTwice && Outward == Other.Outward * -1;
    }
    bool AlignTo(const FDungeonOpeningFrame& Target, FDungeonGridTransform& Result) const;
};

USTRUCT()
struct DCR_API FDungeonEntityOpening
{
    GENERATED_BODY()

    // The first inside cell, ordered along local +X or +Y.
    UPROPERTY(VisibleAnywhere, Category = "Opening")
    FIntPoint FirstCell{FIntPoint::ZeroValue};

    UPROPERTY(VisibleAnywhere, Category = "Opening")
    FIntPoint Outward{FIntPoint::ZeroValue};

    UPROPERTY(VisibleAnywhere, Category = "Opening")
    int32 WidthInCells{1};

    UPROPERTY(EditAnywhere, Category = "Opening", meta = (Categories = "Craft.Opening"))
    FGameplayTag Tag;

    UPROPERTY(EditAnywhere, Category = "Opening", meta = (Categories = "Craft.Opening"))
    FGameplayTagContainer AllowedTags;

    UPROPERTY(EditAnywhere, Category = "Opening", meta = (Categories = "Craft.Opening"))
    FGameplayTagContainer BlockedTags;

    bool IsValid() const;
    bool HasValidGeometry() const;
    bool Accepts(const FDungeonEntityOpening& Other) const;
    FIntPoint GetSpan() const;
    FIntPoint GetInsideCell(int32 Offset) const { return FirstCell + GetSpan() * Offset; }
    FIntPoint GetOutsideCell(int32 Offset) const { return GetInsideCell(Offset) + Outward; }
    FIntPoint GetCenterTwice() const;
    FDungeonOpeningFrame GetFrame() const { return {GetCenterTwice(), Outward}; }
    FDungeonEntityOpening Transformed(const FDungeonGridTransform& Transform) const;
};

USTRUCT()
struct DCR_API FDungeonOpeningRules
{
    GENERATED_BODY()

    FDungeonOpeningRules();
    static FDungeonOpeningRules ForEntityFamily(FGameplayTag Family);

    UPROPERTY(EditAnywhere, Category = "Openings", meta = (Categories = "Craft.Opening", NoResetToDefault))
    FGameplayTag Tag;

    UPROPERTY(EditAnywhere, Category = "Openings", meta = (Categories = "Craft.Opening", NoResetToDefault))
    FGameplayTagContainer AllowedTags;

    UPROPERTY(EditAnywhere, Category = "Openings", meta = (Categories = "Craft.Opening"))
    FGameplayTagContainer BlockedTags;

    bool IsValid() const;
    FDungeonEntityOpening MakeOpening(FIntPoint FirstCell, FIntPoint Outward, int32 Width) const;
};
