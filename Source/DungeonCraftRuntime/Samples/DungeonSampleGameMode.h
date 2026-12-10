#pragma once

#include "GameFramework/GameModeBase.h"
#include "DungeonSampleGameMode.generated.h"

class UDungeonDefinition;

UCLASS()
class DCR_API ADungeonSampleGameMode : public AGameModeBase
{
    GENERATED_BODY()

protected:
    virtual void StartPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;

    UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
    TObjectPtr<UDungeonDefinition> DungeonDefinition;
};

