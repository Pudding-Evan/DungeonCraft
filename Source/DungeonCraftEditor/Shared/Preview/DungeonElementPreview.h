#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

class AActor;
class UDungeonElement;
class UWorld;

// One temporary preview instance. Its preview scene must stay alive until this object is destroyed.
class FDungeonElementPreview
{
public:
    FDungeonElementPreview() = default;
    ~FDungeonElementPreview();
    FDungeonElementPreview(const FDungeonElementPreview&) = delete;
    FDungeonElementPreview& operator=(const FDungeonElementPreview&) = delete;

    AActor* GetActor() const;
    const FBox& GetBounds() const { return Bounds; }
    bool Update(UWorld* World, UDungeonElement* Element, const FTransform& Transform, bool bForceRebuild = false);
    bool SetTransform(const FTransform& Transform);
    void Reset();

private:
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UDungeonElement> SourceElement;
    FSoftObjectPath SourceAssetPath;
    FBox Bounds{ForceInit};
};
