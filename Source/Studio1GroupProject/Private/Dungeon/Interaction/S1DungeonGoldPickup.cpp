#include "S1DungeonGoldPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "S1DungeonPlayerState.h"

AS1DungeonGoldPickup::AS1DungeonGoldPickup()
{
    PrimaryActorTick.bCanEverTick = false;

    // Create the root component.
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    // Create the collision sphere.
    CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
    CollisionSphere->SetupAttachment(SceneRoot);
    CollisionSphere->SetSphereRadius(100.0f);
    CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
    CollisionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
    CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    CollisionSphere->SetGenerateOverlapEvents(true);

    // Create the coin mesh.
    CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
    CoinMesh->SetupAttachment(SceneRoot);
    CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Bind the collision event.
    CollisionSphere->OnComponentBeginOverlap.AddDynamic(
        this,
        &AS1DungeonGoldPickup::OnOverlapBegin
    );

    // Replicate the pickup for multiplayer.
    SetReplicates(true);
}

void AS1DungeonGoldPickup::OnOverlapBegin(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComponent,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    // Award XP on the server only.
    if (!HasAuthority() || !OtherActor)
    {
        return;
    }

    APawn* OtherPawn = Cast<APawn>(OtherActor);

    if (!OtherPawn || !OtherPawn->IsPlayerControlled())
    {
        return;
    }

    // Get our custom Player State.
    AS1DungeonPlayerState* CustomPlayerState =
        OtherPawn->GetPlayerState<AS1DungeonPlayerState>();

    if (!CustomPlayerState)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("GoldPickup: US_PlayerState was not found!")
        );

        return;
    }

    // Award XP.
    CustomPlayerState->AddXp(XpValue);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("GoldPickup: Awarded %d XP!"),
        XpValue
    );

    // Remove the coin after collection.
    Destroy();
}