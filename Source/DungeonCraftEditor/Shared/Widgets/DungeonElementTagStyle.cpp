#include "Shared/Widgets/DungeonElementTagStyle.h"

#include "DungeonCraftTags.h"

FText FDungeonElementTagStyle::GetLabel(FGameplayTag TypeTag)
{
    return TypeTag.IsValid() ? FText::FromName(TypeTag.GetTagLeafName()) : FText::FromString(TEXT("Unspecified"));
}

FLinearColor FDungeonElementTagStyle::GetColor(FGameplayTag TypeTag)
{
    if (TypeTag.MatchesTag(DungeonCraftTag_ElementFloor)) { return FLinearColor(0.15f, 0.55f, 1.0f); }
    if (TypeTag.MatchesTag(DungeonCraftTag_ElementWall)) { return FLinearColor(1.0f, 0.8f, 0.2f); }
    if (TypeTag.MatchesTag(DungeonCraftTag_ElementDoor)) { return FLinearColor(0.7f, 0.35f, 1.0f); }
    if (TypeTag.MatchesTag(DungeonCraftTag_ElementSupport)) { return FLinearColor(0.25f, 0.8f, 0.75f); }
    if (TypeTag.MatchesTag(DungeonCraftTag_ElementProp)) { return FLinearColor(0.9f, 0.45f, 0.65f); }
    if (!TypeTag.IsValid()) { return FLinearColor(0.65f, 0.65f, 0.65f); }
    return FLinearColor::MakeFromHSV8(static_cast<uint8>(GetTypeHash(TypeTag.ToString())), 145, 235);
}
