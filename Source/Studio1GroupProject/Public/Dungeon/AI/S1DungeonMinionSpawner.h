#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S1DungeonMinionSpawner.generated.h"

class UBoxComponent;
class AS1DungeonMinion;

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonMinionSpawner : public AActor
{
    GENERATED_BODY()

private:

    // Area where minions are randomly placed
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawn System",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UBoxComponent> SpawnArea;

    // Handle of the repeating spawn timer
    UPROPERTY()
    FTimerHandle SpawnTimerHandle;

public:

    AS1DungeonMinionSpawner();

    // Minion types that can be spawned (one is picked at random each time)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn System")
    TArray<TSubclassOf<AS1DungeonMinion>> SpawnableMinions;

    // Seconds between spawns
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn System")
    float SpawnDelay = 10.0f;

    // Minions created when the game starts
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn System")
    int32 NumMinionsAtStart = 5;

protected:

    virtual void BeginPlay() override;

    UFUNCTION()
    void Spawn();
};
