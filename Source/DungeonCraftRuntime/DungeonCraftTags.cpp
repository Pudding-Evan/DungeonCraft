#include "DungeonCraftTags.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_Element, "Craft.Element", "Tags for dungeon elements.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_ElementFloor, "Craft.Element.Floor", "A floor element.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_ElementWall, "Craft.Element.Wall", "A wall element.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_ElementDoor, "Craft.Element.Door", "A door element.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_ElementSupport, "Craft.Element.Support", "A structural support.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_ElementProp, "Craft.Element.Prop", "A furnishing or prop.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_FloorDecor, "Craft.Element.Prop.FloorDecor", "A small decoration resting on a floor.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_WallDecor, "Craft.Element.Prop.WallDecor", "A decoration mounted on a wall.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_Entities, "Craft.Entities", "Tags for dungeon entities.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_EntityRoom, "Craft.Entities.Room", "An authored or generated room.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_EntityCorridor, "Craft.Entities.Corridor", "A corridor made of passage parts.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_EntityDoor, "Craft.Entities.Door", "A door connecting two openings.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_OpeningStandard, "Craft.Opening.Standard", "Default opening compatibility class.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_OpeningDoor, "Craft.Opening.Door", "Opening class for authored door connections.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(DungeonCraftTag_OpeningPassage, "Craft.Opening.Passage", "Opening class for authored passage connections.");

bool FDungeonCraftTags::IsElementType(FGameplayTag Tag)
{
    return Tag.MatchesTag(DungeonCraftTag_Element) && Tag != DungeonCraftTag_Element;
}

FGameplayTag FDungeonCraftTags::GetElementType(const FGameplayTagContainer& Tags)
{
    // Geometry uses a single structural family. Other scoped labels can accompany it.
    FGameplayTag Branch = DungeonCraftTag_Element;
    const FGameplayTag StructuralTags[] = { DungeonCraftTag_ElementFloor, DungeonCraftTag_ElementWall,
        DungeonCraftTag_ElementDoor, DungeonCraftTag_ElementSupport, DungeonCraftTag_ElementProp };
    for (FGameplayTag Candidate : StructuralTags)
    {
        if (!Tags.HasTag(Candidate)) { continue; }
        if (Branch != DungeonCraftTag_Element) { return {}; }
        Branch = Candidate;
    }

    FGameplayTag Type;
    for (FGameplayTag Tag : Tags)
    {
        if (!IsElementType(Tag) || !Tag.MatchesTag(Branch)) { continue; }
        if (!Type.IsValid() || Tag.MatchesTag(Type)) { Type = Tag; }
        else if (!Type.MatchesTag(Tag)) { return Branch; }
    }
    return Type;
}

FGameplayTag FDungeonCraftTags::GetEntityFamily(const FGameplayTagContainer& Tags)
{
    FGameplayTag Family;
    const FGameplayTag Builders[] = { DungeonCraftTag_EntityRoom, DungeonCraftTag_EntityCorridor, DungeonCraftTag_EntityDoor };
    for (FGameplayTag Tag : Builders)
    {
        if (!Tags.HasTag(Tag)) { continue; }
        if (Family.IsValid()) { return {}; }
        Family = Tag;
    }
    return Family;
}
