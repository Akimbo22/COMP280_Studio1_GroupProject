#include "CryptVictoryPickup.h"
#include "CryptWinTriggerComponent.h"
#include "Components/StaticMeshComponent.h"

ACryptVictoryPickup::ACryptVictoryPickup()
{
    PrimaryActorTick.bCanEverTick = false;

    // All clients should receive the victory state regardless of distance.
    bReplicates = true;
    bAlwaysRelevant = true;
    SetReplicateMovement(false);

    GobletMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GobletMesh"));
    SetRootComponent(GobletMesh);
    GobletMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    WinTrigger = CreateDefaultSubobject<UCryptWinTriggerComponent>(TEXT("WinTrigger"));
    WinTrigger->SetupAttachment(GobletMesh);
}
