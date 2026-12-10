#include "Shared/Preview/DungeonElementPreview.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Element/DungeonElement.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

static FSoftObjectPath GetDungeonPreviewAssetPath(const UDungeonElement* Element)
{
    if (const auto* StaticElement = Cast<UDungeonStaticMeshElement>(Element))
    {
        return StaticElement->Mesh.ToSoftObjectPath();
    }
    if (const auto* SkeletalElement = Cast<UDungeonSkeletalMeshElement>(Element))
    {
        return SkeletalElement->SkeletalMesh.ToSoftObjectPath();
    }
    if (const auto* ActorElement = Cast<UDungeonActorElement>(Element))
    {
        return ActorElement->ActorClass.ToSoftObjectPath();
    }
    return FSoftObjectPath();
}

static AActor* SpawnDungeonPreviewActor(UWorld* World, UDungeonElement* Element, const FTransform& Transform)
{
    if (!World || !IsValid(Element))
    {
        return nullptr;
    }
    FActorSpawnParameters Params;
    Params.ObjectFlags = RF_Transient;
    Params.bTemporaryEditorActor = true;
    Params.bHideFromSceneOutliner = true;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AActor* Actor = nullptr;
    if (const auto* ActorElement = Cast<UDungeonActorElement>(Element))
    {
        UClass* ActorClass = ActorElement->ActorClass.LoadSynchronous();
        if (ActorClass && !ActorClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
        {
            Actor = World->SpawnActor<AActor>(ActorClass, Transform, Params);
        }
    }
    else
    {
        UStaticMesh* StaticMesh = nullptr;
        USkeletalMesh* SkeletalMesh = nullptr;
        if (const auto* StaticElement = Cast<UDungeonStaticMeshElement>(Element))
        {
            StaticMesh = StaticElement->Mesh.LoadSynchronous();
        }
        else if (const auto* SkeletalElement = Cast<UDungeonSkeletalMeshElement>(Element))
        {
            SkeletalMesh = SkeletalElement->SkeletalMesh.LoadSynchronous();
        }
        if (!StaticMesh && !SkeletalMesh)
        {
            return nullptr;
        }
        Actor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
        if (!Actor)
        {
            return nullptr;
        }
        UMeshComponent* Component = nullptr;
        if (StaticMesh)
        {
            auto* MeshComponent = NewObject<UStaticMeshComponent>(Actor, NAME_None, RF_Transient);
            MeshComponent->SetStaticMesh(StaticMesh);
            MeshComponent->bEvaluateWorldPositionOffset = true;
            MeshComponent->bEvaluateWorldPositionOffsetInRayTracing = true;
            Component = MeshComponent;
        }
        else
        {
            auto* MeshComponent = NewObject<USkeletalMeshComponent>(Actor, NAME_None, RF_Transient);
            MeshComponent->SetSkeletalMeshAsset(SkeletalMesh);
            MeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            Component = MeshComponent;
        }
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetTextureForceResidentFlag(true);
        Component->SetMarkTextureAsEditorStreamingPool(true);
        Actor->SetRootComponent(Component);
        Actor->AddInstanceComponent(Component);
        Component->RegisterComponent();
        Actor->SetActorTransform(Transform);
        if (auto* SkeletalComponent = Cast<USkeletalMeshComponent>(Component))
        {
            SkeletalComponent->RefreshBoneTransforms();
        }
    }
    if (Actor)
    {
        Actor->SetActorEnableCollision(false);
        if (USceneComponent* Root = Actor->GetRootComponent())
        {
            Root->SetMobility(EComponentMobility::Movable);
        }
        TInlineComponentArray<UPrimitiveComponent*> Primitives;
        Actor->GetComponents(Primitives, true);
        for (UPrimitiveComponent* Primitive : Primitives)
        {
            Primitive->SetMobility(EComponentMobility::Movable);
            Primitive->UpdateBounds();
        }
    }
    return Actor;
}

FDungeonElementPreview::~FDungeonElementPreview()
{
    Reset();
}

AActor* FDungeonElementPreview::GetActor() const
{
    return Actor.Get();
}

bool FDungeonElementPreview::Update(UWorld* World, UDungeonElement* Element, const FTransform& Transform, bool bForceRebuild)
{
    const FSoftObjectPath AssetPath = GetDungeonPreviewAssetPath(Element);
    if (!bForceRebuild && SourceElement.Get() == Element && SourceAssetPath == AssetPath && Actor.IsValid())
    {
        return SetTransform(Transform);
    }
    Reset();
    SourceElement = Element;
    SourceAssetPath = AssetPath;
    Actor = SpawnDungeonPreviewActor(World, Element, Transform);
    if (Actor.IsValid())
    {
        Bounds = Actor->GetComponentsBoundingBox(true, true);
    }
    return true;
}

bool FDungeonElementPreview::SetTransform(const FTransform& Transform)
{
    if (!Actor.IsValid() || Actor->GetActorTransform().Equals(Transform))
    {
        return false;
    }
    Actor->SetActorTransform(Transform);
    Bounds = Actor->GetComponentsBoundingBox(true, true);
    return true;
}

void FDungeonElementPreview::Reset()
{
    if (Actor.IsValid())
    {
        Actor->Destroy();
    }
    Actor.Reset();
    SourceElement.Reset();
    SourceAssetPath.Reset();
    Bounds = FBox(ForceInit);
}
