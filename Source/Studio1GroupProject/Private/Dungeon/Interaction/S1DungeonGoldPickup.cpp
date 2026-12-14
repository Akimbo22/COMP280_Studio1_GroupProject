#include "S1DungeonGoldPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "S1DungeonPlayerState.h"
#include "S1DungeonDuoCharacter.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "S1DungeonGameState.h"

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

    static ConstructorHelpers::FObjectFinder<UStaticMesh> PotionFinder(TEXT("/Game/KayKit/DungeonElements/potionMedium_red"));
    DefaultPotionMesh = PotionFinder.Object;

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
    if (!HasAuthority() || !OtherActor || bCollected)
    {
        return;
    }

    APawn* OtherPawn = Cast<APawn>(OtherActor);

    if (!OtherPawn || !OtherPawn->IsPlayerControlled())
    {
        return;
    }

    if (IsHealthPickup())
    {
        AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(OtherPawn);
        if (Duo && Duo->HealDuo(HealAmount) > 0.f)
        {
            bCollected = true;
            Destroy();
        }
        return; // Never grant XP from a health potion, even at full HP.
    }

    //Aware 1 Score if collected
    if (AS1DungeonGameState* GS = GetWorld() ? GetWorld()->GetGameState<AS1DungeonGameState>() : nullptr)
        GS->AddTeamScore(1);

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
    bCollected = true;
    CustomPlayerState->AddXp(XpValue);
    if (AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(OtherPawn)) Duo->ClientGoldCollected();

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("GoldPickup: Awarded %d XP!"),
        XpValue
    );

    // Remove the coin after collection.
    Destroy();
}

bool AS1DungeonGoldPickup::IsHealthPickup() const
{
    if (bHealInsteadOfXp || ActorHasTag(FName(TEXT("HealthPickup")))) return true;
    for (const UClass* Type = GetClass(); Type; Type = Type->GetSuperClass())
        if (Type->GetName() == TEXT("BP_HealthPickup_C")) return true;
    return false;
}

void AS1DungeonGoldPickup::BeginPlay()
{
    Super::BeginPlay();
    if (!IsHealthPickup() || !DefaultPotionMesh) return;
    UStaticMesh* Existing = CoinMesh->GetStaticMesh();
    if (!Existing || Existing->GetName().Contains(TEXT("coin")) || Existing->GetName().Contains(TEXT("gold")))
        CoinMesh->SetStaticMesh(DefaultPotionMesh.Get());
}
