
#include "S1DungeonGameMode.h"
#include "S1DungeonGameState.h"
#include "S1DungeonPlayerController.h"
#include "S1DungeonPlayerState.h"
#include "S1DungeonCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "S1DungeonMinion.h"
#include "Kismet/GameplayStatics.h"

AS1DungeonGameMode::AS1DungeonGameMode()
{
    GameStateClass = AS1DungeonGameState::StaticClass();

    PlayerStateClass = AS1DungeonPlayerState::StaticClass();

    PlayerControllerClass = AS1DungeonPlayerController::StaticClass();

    static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(
        TEXT("/Game/Blueprints/BP_Character")
    );

    if (PlayerPawnBPClass.Class != nullptr)
    {
        DefaultPawnClass = PlayerPawnBPClass.Class;
    }
}

void AS1DungeonGameMode::AlertMinions(AActor* AlertInstigator, const FVector& Location, const float Radius)
{
    if (!AlertInstigator) return;

    TArray<AActor*> Minions;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AS1DungeonMinion::StaticClass(), Minions);

    for (AActor* Minion : Minions)
    {
        if (!Minion || AlertInstigator == Minion) continue;

        const float Distance = FVector::Distance(
            AlertInstigator->GetActorLocation(), Minion->GetActorLocation());

        if (Distance < Radius)
        {
            if (AS1DungeonMinion* MinionCharacter = Cast<AS1DungeonMinion>(Minion))
            {
                MinionCharacter->GoToLocation(Location);
            }
        }
    }
}