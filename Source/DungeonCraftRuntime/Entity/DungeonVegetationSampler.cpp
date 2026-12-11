#include "Entity/DungeonVegetationSampler.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Data/PCGBasePointData.h"
#include "Engine/StaticMesh.h"
#include "PCGDefaultWorldObjectExecutionSource.h"
#include "PCGGraph.h"
#include "Subsystems/PCGSubsystem.h"
#include "Entity/DungeonEntity.h"
#include "Entity/DungeonEntityActor.h"
#include "Entity/DungeonEntityBuilder.h"
#include "Metadata/PCGMetadata.h"
#include "PCGContext.h"
#include "PCGElement.h"
#include "UObject/UObjectGlobals.h"

const FName UDungeonVegetationSamplerSettings::MeshAttribute(TEXT("Mesh"));

const FName UDungeonVegetationSamplerSettings::BrushCenterAttribute(TEXT("BrushCenter"));

class FDungeonVegetationSampler : public IPCGElement
{
    virtual bool CanExecuteOnlyOnMainThread(FPCGContext*) const override { return true; }
    virtual bool IsCacheable(const UPCGSettings*) const override { return false; }
    virtual bool ShouldComputeFullOutputDataCrc(FPCGContext*) const override { return true; }

    virtual bool ExecuteInternal(FPCGContext* Context) const override
    {
        const UObject* Source = Context->ExecutionSource.GetObject();
        const auto* Owner = Source ? Source->GetTypedOuter<AActor>() : nullptr;
        if (!IsValid(Owner)) { return true; }
        TArray<FDungeonVegetationSample> Plants;
        if (const auto* Actor = Cast<ADungeonEntityActor>(Owner); Actor && Actor->GetSourceEntity())
        {
            FDungeonEntityBuilder::SampleVegetation(Actor->GetSourceEntity()->Decorations, Actor->GetInstanceData(), Context->GetSeed(), Plants);
        }
        TMap<const UDungeonElement*, TArray<const FDungeonVegetationSample*>> Groups;
        for (const auto& Plant : Plants) { Groups.FindOrAdd(Plant.Element).Add(&Plant); }
        for (const auto& Group : Groups)
        {
            const auto* Element = Cast<UDungeonStaticMeshElement>(Group.Key);
            if (!Element || Element->Mesh.IsNull())
            {
                UE_LOG(LogTemp, Warning, TEXT("Meadow element '%s' needs a static mesh."), *GetNameSafe(Group.Key));
                continue;
            }
            auto* Data = FPCGContext::NewPointData_AnyThread(Context);
            Data->MutableMetadata()->CreateAttribute<FSoftObjectPath>(UDungeonVegetationSamplerSettings::MeshAttribute,
                Element->Mesh.ToSoftObjectPath(),false,false);
            auto* Metadata = Data->MutableMetadata();
            Data->SetNumPoints(Group.Value.Num());
            Data->AllocateProperties(EPCGPointNativeProperties::Transform | EPCGPointNativeProperties::Seed | EPCGPointNativeProperties::MetadataEntry);
            auto* BrushCenters = Metadata->CreateAttribute<FVector2D>(UDungeonVegetationSamplerSettings::BrushCenterAttribute,
                FVector2D::ZeroVector, false, false);
            auto Entries = Data->GetMetadataEntryValueRange(false);
            auto Transforms = Data->GetTransformValueRange(false);
            auto Seeds = Data->GetSeedValueRange(false);
            for (int32 I = 0; I < Group.Value.Num(); ++I)
            {
                const auto& Plant = *Group.Value[I];
                Transforms[I] = Plant.Pose;
                Seeds[I] = HashCombineFast(Context->GetSeed(), GetTypeHash(Plant.Pose.GetLocation()));
                Entries[I] = Metadata->AddEntry();
                BrushCenters->SetValue(Entries[I], Plant.BrushCenter);
            }
            auto& Out = Context->OutputData.TaggedData.Emplace_GetRef();
            Out.Data = Data;
            Out.Pin = PCGPinConstants::DefaultOutputLabel;
        }
        return true;
    }
};

FPCGElementPtr UDungeonVegetationSamplerSettings::CreateElement() const
{
    return MakeShared<FDungeonVegetationSampler>();
}

UPCGDefaultExecutionSource* UDungeonVegetationSamplerSettings::CreateSource(AActor& Owner, UPCGGraphInterface& Graph,
    int32 Seed, FPCGGenerationPostProcessCallback Callback)
{
    FPCGDefaultWorldObjectExecutionSourceParams Params;
    Params.GraphInterface = &Graph;
    Params.Seed = Seed;
    Params.PostProcessCallback = MoveTemp(Callback);
    if (UPCGSubsystem::GetInstance(Owner.GetWorld()))
    {
        Params.WorldObject = &Owner;
        auto* Source = NewObject<UPCGDefaultWorldObjectExecutionSource>(&Owner);
        Source->Initialize(Params);
        return Source;
    }
#if WITH_EDITOR
    // Asset preview worlds run the same graph through the engine executor.
    if (Owner.GetWorld()->WorldType == EWorldType::EditorPreview)
    {
        return IPCGBaseSubsystem::CreateExecutionSource<UPCGDefaultExecutionSource>(Params, &Owner);
    }
#endif
    return nullptr;
}

void UDungeonVegetationSamplerSettings::ApplyInstances(AActor& Owner, const FPCGDataCollection& Output,
    TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Components)
{
    struct FPlantBatch
    {
        TArray<FTransform> Poses;
        TArray<float> BrushCoordinates;
    };
    TMap<FSoftObjectPath, FPlantBatch> Groups;
    for (const FPCGTaggedData& Tagged : Output.TaggedData)
    {
        const auto* Points = Cast<UPCGBasePointData>(Tagged.Data);
        if (!Points || !Points->ConstMetadata()) { continue; }
        const auto* Mesh = Points->ConstMetadata()->GetConstTypedAttribute<FSoftObjectPath>(UDungeonVegetationSamplerSettings::MeshAttribute);
        if (!Mesh) { continue; }
        const auto* Centers = Points->ConstMetadata()->GetConstTypedAttribute<FVector2D>(UDungeonVegetationSamplerSettings::BrushCenterAttribute);
        const auto Poses = Points->GetConstTransformValueRange();
        const auto Entries = Points->GetConstMetadataEntryValueRange();
        for (int32 I=0; I<Points->GetNumPoints(); ++I)
        {
            const FTransform& Pose = Poses[I];
            FVector Position = Pose.GetLocation();
            auto& Batch = Groups.FindOrAdd(Mesh->GetValueFromItemKey(Entries[I]));
            FVector Axis = Pose.GetScaledAxis(EAxis::X);
            FVector2D Center = Centers ? Centers->GetValueFromItemKey(Entries[I]) : FVector2D(Position);
            const float Variant = float(GetTypeHash(Center) & 0xffffu)/65536.f;
            Batch.BrushCoordinates.Append({float(Position.X - Center.X), float(Position.Y - Center.Y), float(Axis.X), float(Axis.Y), Variant});
            Batch.Poses.Add(Pose);
        }
    }
    for (UInstancedStaticMeshComponent* Component : Components) { if (IsValid(Component)) { Component->DestroyComponent(); } }
    Components.Reset();
    for (const auto& Group : Groups)
    {
        UStaticMesh* Mesh = Cast<UStaticMesh>(Group.Key.TryLoad());
        if (!Mesh) { UE_LOG(LogTemp,Warning,TEXT("Floor vegetation mesh could not load: %s"),*Group.Key.ToString()); continue; }
        auto* Component = NewObject<UInstancedStaticMeshComponent>(&Owner, NAME_None, RF_Transient);
        Component->SetupAttachment(Owner.GetRootComponent());
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetStaticMesh(Mesh);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCastShadow(false);
        Component->SetNumCustomDataFloats(5);
        Component->AddInstances(Group.Value.Poses,false,false,false);
        Component->SetCustomData(0,Group.Value.Poses.Num()-1,Group.Value.BrushCoordinates);
        Component->RegisterComponent();
        Components.Add(Component);
    }
}
