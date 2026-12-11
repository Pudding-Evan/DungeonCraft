#include "Samples/DungeonSampleCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Generation/DungeonWalkGrid.h"
#include "Generation/DungeonWorldSubsystem.h"
#include "InputAction.h"
#include "InputMappingContext.h"

ADungeonSampleCharacter::ADungeonSampleCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(32.0f, 88.0f);
    GetMesh()->SetRelativeLocation(FVector(0, 0, -88.0f));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OverrideInputComponentClass = UEnhancedInputComponent::StaticClass();
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->DefaultLandMovementMode = MOVE_None;
    SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    auto* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    Arm->SetupAttachment(GetRootComponent());
    Arm->SetUsingAbsoluteRotation(true);
    Arm->SetRelativeRotation(FRotator(-50.f, 0, 0));
    Arm->TargetArmLength = 780.f;
    Arm->bDoCollisionTest = false;
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Camera->FieldOfView = 55.0f;
}

void ADungeonSampleCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    auto* EnhancedInput = Cast<UEnhancedInputComponent>(Input);
    auto* Player = Cast<APlayerController>(Controller);
    auto* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
    auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
    if (!EnhancedInput || !Subsystem || !MoveAction || !MoveMappingContext) { return; }
    EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADungeonSampleCharacter::Move);
    Subsystem->AddMappingContext(MoveMappingContext, 0);
    InputSubsystem = Subsystem;
}

void ADungeonSampleCharacter::Move(const FInputActionValue& Value)
{
    if (StepTarget.IsSet()) { return; }
    const FVector2D Axes = Value.Get<FVector2D>();
    if (Axes.IsNearlyZero()) { return; }
    const auto Grid = GetWorld()->GetSubsystem<UDungeonWorldSubsystem>()->GetWalkGrid();
    if (!Grid) { return; }
    const FIntPoint Direction = FMath::Abs(Axes.Y) >= FMath::Abs(Axes.X)
        ? FIntPoint(Axes.Y > 0 ? 1 : -1, 0) : FIntPoint(0, Axes.X > 0 ? 1 : -1);
    const FVector Here = GetActorLocation();
    const FIntPoint Next = Grid->GetCellAt(Here) + Direction;
    if (!Grid->Contains(Next)) { return; }
    FVector Center = Grid->GetCellCenter(Next);
    Center.Z = Here.Z;
    StepTarget = Center;
    FaceStepDirection(Direction);
}

void ADungeonSampleCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (DesiredYaw.IsSet()) { SmoothRotation(DeltaSeconds); }
    if (!StepTarget.IsSet()) { return; }
    const FVector Next = FMath::VInterpConstantTo(GetActorLocation(), StepTarget.GetValue(), DeltaSeconds, 420.f);
    SetActorLocation(Next);
    if (Next == StepTarget.GetValue()) { StepTarget.Reset(); }
}

void ADungeonSampleCharacter::FaceStepDirection(FIntPoint Direction)
{
    if (!DesiredYaw.IsSet())
    {
        TurnTargetYaw = GetActorRotation().Yaw;
    }
    DesiredYaw = FRotator3f::ClampAxis(FVector(Direction.X, Direction.Y, 0).Rotation().Yaw);
}

void ADungeonSampleCharacter::SmoothRotation(float DeltaSeconds)
{
    const float StepYaw = DesiredYaw.GetValue();
    TurnTargetYaw = TargetYawTurnSpeed > 0.0f
        ? FMath::FixedTurn(TurnTargetYaw, StepYaw, TargetYawTurnSpeed * DeltaSeconds)
        : StepYaw;

    FRotator Rotation = GetActorRotation();
    const double YawDelta = FMath::FindDeltaAngleDegrees(Rotation.Yaw, TurnTargetYaw);
    if (TurnTargetYaw == StepYaw && FMath::IsNearlyZero(YawDelta, 0.05))
    {
        Rotation.Yaw = StepYaw;
        DesiredYaw.Reset();
    }
    else
    {
        const float Alpha = RotationInterpSpeed > 0.0f
            ? 1.0f - FMath::InvExpApprox(RotationInterpSpeed * DeltaSeconds)
            : 1.0f;
        Rotation.Yaw = FRotator::NormalizeAxis(Rotation.Yaw + YawDelta * Alpha);
    }
    SetActorRotation(Rotation);
}

void ADungeonSampleCharacter::RemoveMapping()
{
    if (auto* Subsystem = InputSubsystem.Get()) { Subsystem->RemoveMappingContext(MoveMappingContext); }
    InputSubsystem.Reset();
}

void ADungeonSampleCharacter::NotifyControllerChanged()
{
    RemoveMapping();
    Super::NotifyControllerChanged();
}

void ADungeonSampleCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    RemoveMapping();
    Super::EndPlay(Reason);
}

