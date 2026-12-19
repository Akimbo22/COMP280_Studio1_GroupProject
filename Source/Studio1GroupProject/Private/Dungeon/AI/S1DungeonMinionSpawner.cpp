#include "S1DungeonMinionSpawner.h"

#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "S1DungeonMinion.h"


AS1DungeonMinionSpawner::AS1DungeonMinionSpawner()
{
    PrimaryActorTick.bCanEverTick = false;

    SpawnArea = CreateDefaultSubobject<UBoxComponent>(TEXT("Spawn Area"));
    SetRootComponent(SpawnArea);
    SpawnArea->SetBoxExtent(FVector(1000.0f, 1000.0f, 100.0f));
}

void AS1DungeonMinionSpawner::BeginPlay()
{
    Super::BeginPlay();

    if (SpawnableMinions.IsEmpty()) return;

    // Only the server spawns things
    if (GetLocalRole() != ROLE_Authority) return;

    // Initial pool of minions
    for (int32 i = 0; i < NumMinionsAtStart; i++)
    {
        Spawn();
    }

    // Keep spawning at a fixed interval
    GetWorldTimerManager().SetTimer(
        SpawnTimerHandle, this, &AS1DungeonMinionSpawner::Spawn,
        SpawnDelay, true, SpawnDelay);
}

void AS1DungeonMinionSpawner::Spawn()
{
    if (SpawnableMinions.IsEmpty()) return;

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

    // Random minion type
    TSubclassOf<AS1DungeonMinion> Minion =
        SpawnableMinions[FMath::RandRange(0, SpawnableMinions.Num() - 1)];

    if (!Minion) return;

    const FRotator Rotation(0.0f, FMath::RandRange(0.0f, 360.0f), 0.0f);

    // Random point inside the box
    const FVector Extent = SpawnArea->GetScaledBoxExtent();
    const FVector Location = SpawnArea->GetComponentLocation() + FVector(
        FMath::RandRange(-Extent.X, Extent.X),
        FMath::RandRange(-Extent.Y, Extent.Y),
        0.0f);

    GetWorld()->SpawnActor<AS1DungeonMinion>(Minion, Location, Rotation, SpawnParams);
}