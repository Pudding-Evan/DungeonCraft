#include "Samples/DungeonSampleGameMode.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Generation/DungeonDefinition.h"
#include "Generation/DungeonWorldSubsystem.h"

void ADungeonSampleGameMode::StartPlay()
{
    UWorld& World = *GetWorld();
    UDungeonWorldSubsystem& Dungeon = *World.GetSubsystem<UDungeonWorldSubsystem>();
    FText Error;
    if (!DungeonDefinition)
    {
        Error = FText::FromString(TEXT("Assign a dungeon definition to the sample game mode."));
    }
    else if (Dungeon.GenerateDungeon(*DungeonDefinition, DungeonDefinition->PreviewSeed, Error)
        && !Dungeon.SpawnDungeonActors(Error))
    {
        Dungeon.ClearDungeon();
    }
    if (!Error.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("Could not start the dungeon sample: %s"), *Error.ToString());
    }
    Super::StartPlay();
    if (!Dungeon.GetEntrance().IsSet()) { return; }
    for (FConstPlayerControllerIterator It = World.GetPlayerControllerIterator(); It; ++It)
    {
        if (APlayerController* Player = It->Get(); Player && !Player->GetPawn()) { HandleStartingNewPlayer(Player); }
    }
}

void ADungeonSampleGameMode::RestartPlayer(AController* NewPlayer)
{
    const auto& Entrance = GetWorld()->GetSubsystem<UDungeonWorldSubsystem>()->GetEntrance();
    if (!Entrance.IsSet()) { return; }
    FTransform Spawn = Entrance.GetValue();
    const UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
    if (const auto* Character = PawnClass ? Cast<ACharacter>(PawnClass->GetDefaultObject()) : nullptr)
    {
        Spawn.AddToTranslation(FVector(0, 0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0f));
    }
    RestartPlayerAtTransform(NewPlayer, Spawn);
}

