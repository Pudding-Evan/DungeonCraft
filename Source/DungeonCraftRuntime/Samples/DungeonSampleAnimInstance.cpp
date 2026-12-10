#include "Samples/DungeonSampleAnimInstance.h"
#include "Samples/DungeonSampleCharacter.h"

void UDungeonSampleAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    const auto* Character = Cast<ADungeonSampleCharacter>(TryGetPawnOwner());
    bIsMoving = Character && Character->IsTakingStep();
}

