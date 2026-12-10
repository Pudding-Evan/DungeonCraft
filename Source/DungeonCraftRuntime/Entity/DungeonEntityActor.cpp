#include "Entity/DungeonEntityActor.h"

#include "Components/ChildActorComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Element/DungeonElement.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityBuilder.h"
#include "Entity/DungeonVegetationSampler.h"
#include "PCGGraph.h"
#include "Generation/DungeonSeed.h"
#include "UObject/StrongObjectPtr.h"

ADungeonEntityActor::ADungeonEntityActor()
{
    PrimaryActorTick.bCanEverTick = false;
    auto* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
}

void ADungeonEntityActor::Build(UDungeonEntity* InEntity)
{
    if (IsValid(InEntity)) { Build(InEntity, {FDungeonSeed::Default, InEntity->CorridorPreview}); }
    else { UE_LOG(LogTemp, Error, TEXT("Cannot build an invalid dungeon entity.")); }
}

void ADungeonEntityActor::Build(UDungeonEntity* InEntity, const FDungeonEntityBuildParameters& Parameters)
{
    FText Error;
    FDungeonEntityInstanceData Pending;
    const TStrongObjectPtr<UDungeonEntity> Source(InEntity);
    if (!IsValid(Source.Get()))
    {
        UE_LOG(LogTemp, Error, TEXT("Choose a valid entity."));
        return;
    }
    if (!FDungeonEntityBuilder::Build(*Source.Get(), Parameters, Pending, Error))
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot build entity '%s': %s"), *Source->GetPathName(), *Error.ToString());
        return;
    }
    if (!BuildInstance(Source.Get(), Pending, Error)) { UE_LOG(LogTemp, Error, TEXT("%s"), *Error.ToString()); }
}

bool ADungeonEntityActor::BuildInstance(UDungeonEntity* InEntity, const FDungeonEntityInstanceData& Data, FText& Error)
{
    Error = FText::GetEmpty();
    const auto Fail = [&Error, InEntity](const FText& Reason)
    {
        Error = FText::Format(FText::FromString(TEXT("Cannot build entity '{0}': {1}")),
            FText::FromString(GetPathNameSafe(InEntity)), Reason);
        return false;
    };
    if (bBuildingInstance) { return Fail(FText::FromString(TEXT("An instance build is already in progress."))); }
    if (!IsValid(InEntity) || !GetWorld() || !IsValid(GetRootComponent()) || IsActorBeingDestroyed())
    {
        return Fail(FText::FromString(TEXT("A valid source entity and actor world are required.")));
    }
    TGuardValue<bool> BuildingGuard(bBuildingInstance, true);
    const TStrongObjectPtr<ADungeonEntityActor> ActorGuard(this);
    const TStrongObjectPtr<UDungeonEntity> Source(InEntity);
    FDungeonEntityInstanceData Pending = Data;
    const FGameplayTag Family = Pending.GetFamilyTag();
    if (!Family.IsValid() || Family != Source->GetFamilyTag()
        || Pending.CellSize != Source->CellSize || Pending.CellSize < 1 || Pending.CellSize > 10000 || !Pending.Grid.IsValid())
    {
        return Fail(FText::FromString(TEXT("The instance type, cell size and grid must match its source.")));
    }
    FText Reason;
    if (!FDungeonEntityBuilder::ValidateOpenings(Pending.Grid.WalkCells, Pending.Openings, Reason)
        || !FDungeonEntityBuilder::ValidatePlacements(Pending.Placements, Reason)
        || !FDungeonEntityBuilder::ValidatePlacements(Pending.Decorations, Reason)) { return Fail(Reason); }

    const EObjectFlags ComponentFlags = HasAnyFlags(RF_Transient) ? RF_Transient : RF_Transactional;
    TArray<TStrongObjectPtr<USceneComponent>> PendingComponents;
    const auto DiscardPending = [&PendingComponents]()
    {
        for (const auto& Component : PendingComponents)
        {
            if (IsValid(Component.Get())) { Component->DestroyComponent(); }
        }
    };
    const auto PrepareElement = [&](const FDungeonElementPlacement& Placement)
    {
        USceneComponent* Component = CreateElementComponent(Placement.Element.Get(), ComponentFlags);
        if (!Component) { return false; }
        Component->CreationMethod = EComponentCreationMethod::Instance;
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetupAttachment(GetRootComponent());
        Component->SetRelativeTransform(Placement.LocalTransform);
        PendingComponents.Emplace(Component);
        return true;
    };
    for (int32 Index = 0; Index < Pending.Placements.Num(); ++Index)
    {
        const FDungeonElementPlacement& Placement = Pending.Placements[Index];
        if (!PrepareElement(Placement))
        {
            DiscardPending();
            return Fail(FText::Format(FText::FromString(TEXT("Placement {0}: could not load or create element '{1}'.")),
                FText::AsNumber(Index + 1), FText::FromString(GetPathNameSafe(Placement.Element.Get()))));
        }
    }

    // Wall decorations must remain individually visible when other walls use the same mesh.
    for (const FDungeonElementPlacement& Placement : Pending.Decorations)
    {
        if (!Placement.GetTypeTag().MatchesTag(DungeonCraftTag_WallDecor)) { continue; }
        if (!PrepareElement(Placement))
        {
            DiscardPending();
            return Fail(FText::Format(FText::FromString(TEXT("Could not create wall decoration '{0}'.")),
                FText::FromString(Placement.Element->GetPathName())));
        }
        if (auto* Mesh = Cast<UStaticMeshComponent>(PendingComponents.Last().Get()))
        {
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
        }
    }

    TMap<UStaticMesh*, UInstancedStaticMeshComponent*> DecorationComponents;
    for (const FDungeonElementPlacement& Placement : Pending.Decorations)
    {
        if (Placement.GetTypeTag().MatchesTag(DungeonCraftTag_WallDecor)) { continue; }
        const auto* Element = Cast<UDungeonStaticMeshElement>(Placement.Element);
        if (!Element)
        {
            if (PrepareElement(Placement)) { continue; }
            DiscardPending();
            return Fail(FText::Format(FText::FromString(TEXT("Could not create decoration '{0}'.")),
                FText::FromString(GetPathNameSafe(Placement.Element.Get()))));
        }
        UStaticMesh* Mesh = Element->Mesh.LoadSynchronous();
        if (!Mesh)
        {
            DiscardPending();
            return Fail(FText::Format(FText::FromString(TEXT("Could not load the mesh for decoration '{0}'.")),
                FText::FromString(Element->GetPathName())));
        }
        auto*& Component = DecorationComponents.FindOrAdd(Mesh);
        if (!Component)
        {
            Component = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, ComponentFlags);
            Component->CreationMethod = EComponentCreationMethod::Instance;
            Component->SetMobility(EComponentMobility::Movable);
            Component->SetupAttachment(GetRootComponent());
            Component->SetStaticMesh(Mesh);
            Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Component->SetCanEverAffectNavigation(false);
            PendingComponents.Emplace(Component);
        }
        Component->AddInstance(Placement.LocalTransform);
    }

    // Register the prepared components before replacing the previous instance.
    for (const auto& Component : PendingComponents)
    {
        Component->RegisterComponent();
        const UChildActorComponent* Child = Cast<UChildActorComponent>(Component.Get());
        if (!Component->IsRegistered() || (Child && !IsValid(Child->GetChildActor())) || IsActorBeingDestroyed())
        {
            DiscardPending();
            return Fail(FText::FromString(TEXT("A generated component or child actor could not be registered.")));
        }
    }
    if (!HasAnyFlags(RF_Transient)) { Modify(); }
    ClearInstance();
    Entity = Source.Get();
    InstanceData = MoveTemp(Pending);
    for (const auto& Component : PendingComponents)
    {
        GeneratedComponents.Add(Component.Get());
        AddInstanceComponent(Component.Get());
    }
    StartVegetation();
    return true;
}

void ADungeonEntityActor::ForEachWallDecoration(TFunctionRef<void(USceneComponent&)> Visit) const
{
    for (int32 Index = 0; Index < InstanceData.Placements.Num(); ++Index)
    {
        if (InstanceData.Placements[Index].GetTypeTag().MatchesTag(DungeonCraftTag_WallDecor)) { Visit(GetPlacementComponent(Index)); }
    }
    int32 Index = InstanceData.Placements.Num();
    for (const FDungeonElementPlacement& Placement : InstanceData.Decorations)
    {
        if (Placement.GetTypeTag().MatchesTag(DungeonCraftTag_WallDecor)) { Visit(*GeneratedComponents[Index++]); }
    }
}

void ADungeonEntityActor::Clear()
{
    if (bBuildingInstance)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot clear dungeon entity '%s' while an instance build is in progress."), *GetPathName());
        return;
    }
    if (!HasAnyFlags(RF_Transient)) { Modify(); }
    ClearInstance();
}

USceneComponent* ADungeonEntityActor::CreateElementComponent(const UDungeonElement* Element, EObjectFlags Flags)
{
    if (const auto* StaticElement = Cast<UDungeonStaticMeshElement>(Element))
    {
        if (UStaticMesh* Mesh = StaticElement->Mesh.LoadSynchronous())
        {
            auto* Component = NewObject<UStaticMeshComponent>(this, NAME_None, Flags);
            Component->SetStaticMesh(Mesh);
            return Component;
        }
    }
    else if (const auto* SkeletalElement = Cast<UDungeonSkeletalMeshElement>(Element))
    {
        if (USkeletalMesh* Mesh = SkeletalElement->SkeletalMesh.LoadSynchronous())
        {
            auto* Component = NewObject<USkeletalMeshComponent>(this, NAME_None, Flags);
            Component->SetSkeletalMeshAsset(Mesh);
            return Component;
        }
    }
    else if (const auto* ActorElement = Cast<UDungeonActorElement>(Element))
    {
        UClass* ActorClass = ActorElement->ActorClass.LoadSynchronous();
        if (ActorClass && !ActorClass->HasAnyClassFlags(CLASS_Abstract))
        {
            auto* Component = NewObject<UChildActorComponent>(this, NAME_None, Flags);
            Component->SetChildActorOwnerOnCreation(true);
            Component->SetChildActorClass(ActorClass);
            return Component;
        }
    }
    return nullptr;
}

void ADungeonEntityActor::ClearInstance()
{
    StopVegetation();
    for (USceneComponent* Component : GeneratedComponents)
    {
        if (!IsValid(Component)) { continue; }
        if (!Component->HasAnyFlags(RF_Transient)) { Component->Modify(); }
        RemoveInstanceComponent(Component);
        Component->DestroyComponent();
    }
    GeneratedComponents.Empty();
    Entity = nullptr;
    InstanceData = FDungeonEntityInstanceData();
}

void ADungeonEntityActor::BuildVegetationPreview(UDungeonEntity& Source, const FDungeonEntityInstanceData& Data)
{
    StopVegetation();
    Entity = &Source;
    InstanceData = Data;
    StartVegetation();
}

void ADungeonEntityActor::StartVegetation()
{
    const auto& Settings = Entity->Decorations;
    if (!Settings.bEnabled || !Settings.bFloor || !Settings.VegetationGraph || Settings.GrassDensity <= 0
        || (Settings.Grass.IsEmpty() && Settings.Flowers.IsEmpty()) || !FDungeonRoomDecorations::SupportsFloor(InstanceData.GetFamilyTag())) { return; }
    VegetationSource = UDungeonVegetationSamplerSettings::CreateSource(*this, *Settings.VegetationGraph, InstanceData.VegetationSeed,
        FPCGGenerationPostProcessCallback::CreateUObject(this, &ADungeonEntityActor::ApplyVegetation));
    if (VegetationSource) { VegetationSource->Generate(); }
}

void ADungeonEntityActor::ApplyVegetation(const FPCGDataCollection& Output)
{
    if (!IsValid(this) || IsActorBeingDestroyed()) { return; }
    UDungeonVegetationSamplerSettings::ApplyInstances(*this, Output, VegetationComponents);
}

int32 ADungeonEntityActor::GetVegetationCount() const
{
    int32 Count = 0;
    for (const UInstancedStaticMeshComponent* Component : VegetationComponents) { Count += Component->GetInstanceCount(); }
    return Count;
}

void ADungeonEntityActor::StopVegetation()
{
    if (VegetationSource)
    {
        VegetationSource->Sunset();
        VegetationSource->GetExecutionState().Cancel();
        VegetationSource = nullptr;
    }
    for (UInstancedStaticMeshComponent* Component : VegetationComponents) { if (IsValid(Component)) { Component->DestroyComponent(); } }
    VegetationComponents.Reset();
}

void ADungeonEntityActor::Destroyed()
{
    StopVegetation();
    Super::Destroyed();
}
