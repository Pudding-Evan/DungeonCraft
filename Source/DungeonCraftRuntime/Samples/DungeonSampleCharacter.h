#pragma once

#include "GameFramework/Character.h"
#include "DungeonSampleCharacter.generated.h"

class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class DCR_API ADungeonSampleCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ADungeonSampleCharacter();
    bool IsTakingStep() const { return StepTarget.IsSet(); }

protected:
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void NotifyControllerChanged() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> MoveMappingContext;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    // Speed of the turn target in degrees per second. Zero moves the target immediately.
    UPROPERTY(EditDefaultsOnly, Category = "Grid Movement|Rotation", meta = (ClampMin = "0.0", Units = "deg/s"))
    float TargetYawTurnSpeed{800.0f};

    // How quickly the character follows the turn target. Zero follows it immediately.
    UPROPERTY(EditDefaultsOnly, Category = "Grid Movement|Rotation", meta = (ClampMin = "0.0"))
    float RotationInterpSpeed{12.0f};

private:
    void Move(const FInputActionValue& Value);
    void FaceStepDirection(FIntPoint Direction);
    void SmoothRotation(float DeltaSeconds);
    void RemoveMapping();
    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> InputSubsystem;
    TOptional<FVector> StepTarget;
    TOptional<float> DesiredYaw;
    float TurnTargetYaw{0.0f};
};

