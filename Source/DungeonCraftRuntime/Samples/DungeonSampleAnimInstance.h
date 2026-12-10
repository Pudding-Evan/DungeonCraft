#pragma once

#include "Animation/AnimInstance.h"
#include "DungeonSampleAnimInstance.generated.h"

UCLASS(Transient, Blueprintable)
class DCR_API UDungeonSampleAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

protected:
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

    UPROPERTY(BlueprintReadOnly, Category = "Movement")
    bool bIsMoving{false};
};

