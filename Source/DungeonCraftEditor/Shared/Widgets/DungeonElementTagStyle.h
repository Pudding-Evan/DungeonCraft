#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

struct FDungeonElementTagStyle
{
    static FText GetLabel(FGameplayTag TypeTag);
    static FLinearColor GetColor(FGameplayTag TypeTag);
};
