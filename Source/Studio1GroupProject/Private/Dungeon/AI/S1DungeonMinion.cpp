
#include "S1DungeonMinion.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "S1DungeonCharacter.h"
#include "S1DungeonGameMode.h"
#include "S1DungeonGoldPickup.h"

#include "Blueprint/AIBlueprintHelperLibrary.h"

#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/PawnSensingComponent.h"
#include "UObject/ConstructorHelpers.h"

// =========================================
// CONSTRUCTOR
// =========================================

AS1DungeonMinion::AS1DungeonMinion()
{
    PrimaryActorTick.bCanEverTick = true;

    bReplicates = true;
    SetReplicateMovement(true);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    AutoPossessAI =
        EAutoPossessAI::PlacedInWorldOrSpawned;

    AIControllerClass = AAIController::StaticClass();

    // =====================================
    // PAWN SENSING
    // =====================================

    PawnSense =
        CreateDefaultSubobject<UPawnSensingComponent>(
            TEXT("PawnSense")
        );

    PawnSense->SensingInterval = 0.8f;
    PawnSense->SetPeripheralVisionAngle(45.0f);
    PawnSense->SightRadius = 1500.0f;
    PawnSense->HearingThreshold = 400.0f;
    PawnSense->LOSHearingThreshold = 800.0f;

    // =====================================
    // COLLISION
    // =====================================

    Collision =
        CreateDefaultSubobject<USphereComponent>(
            TEXT("Collision")
        );

    Collision->SetupAttachment(GetRootComponent());
    Collision->InitSphereRadius(100.0f);

    Collision->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    Collision->SetCollisionResponseToAllChannels(
        ECR_Ignore
    );

    Collision->SetCollisionResponseToChannel(
        ECC_Pawn,
        ECR_Overlap
    );

    Collision->SetGenerateOverlapEvents(true);

    // =====================================
    // CHARACTER MESH
    // =====================================

    GetCapsuleComponent()->InitCapsuleSize(
        60.0f,
        96.0f
    );

    GetCapsuleComponent()->SetGenerateOverlapEvents(true);

    GetMesh()->SetRelativeLocation(
        FVector(0.0f, 0.0f, -91.0f)
    );

    static ConstructorHelpers::FObjectFinder<USkeletalMesh>
        MeshAsset(
            TEXT("/Game/KayKit/Skeletons/skeleton_minion")
        );

    if (MeshAsset.Succeeded())
    {
        GetMesh()->SetSkeletalMesh(MeshAsset.Object);
    }

    // =====================================
    // MOVEMENT
    // =====================================

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
    Movement->MaxWalkSpeed = PatrolSpeed;
    Movement->MinAnalogWalkSpeed = 20.0f;
    Movement->BrakingDecelerationWalking = 2000.0f;

    // =====================================
    // GOLD PICKUP CLASS
    // =====================================

    // Uses AS1DungeonGoldPickup from US_GoldPickup.h
    static ConstructorHelpers::FClassFinder<AS1DungeonGoldPickup>
        PickupClass(
            TEXT("/Game/Blueprints/BP_GoldPickup")
        );

    if (PickupClass.Succeeded())
    {
        SpawnedPickup = PickupClass.Class;
    }
}

// =========================================
// REGISTER EVENTS
// =========================================

void AS1DungeonMinion::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    if (!HasAuthority())
    {
        return;
    }

    OnActorBeginOverlap.AddDynamic(
        this,
        &AS1DungeonMinion::OnBeginOverlap
    );

    OnTakeAnyDamage.AddDynamic(
        this,
        &AS1DungeonMinion::OnDamage
    );

    if (PawnSense)
    {
        PawnSense->OnSeePawn.AddDynamic(
            this,
            &AS1DungeonMinion::OnPawnDetected
        );

        PawnSense->OnHearNoise.AddDynamic(
            this,
            &AS1DungeonMinion::OnHearNoise
        );
    }
}

// =========================================
// BEGIN PLAY
// =========================================

void AS1DungeonMinion::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        SetNextPatrolLocation();
    }
}

// =========================================
// PLAYER DETECTION
// =========================================

void AS1DungeonMinion::OnPawnDetected(APawn* Pawn)
{
    if (!HasAuthority() || bIsDead || !IsValid(Pawn))
    {
        return;
    }

    if (!Pawn->IsA<AS1DungeonCharacter>())
    {
        return;
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            3.0f,
            FColor::Red,
            TEXT("Character detected!")
        );
    }

    if (!bIsChasing)
    {
        Chase(Pawn);
    }
}

// =========================================
// CAPTURE OVERLAP
// =========================================

void AS1DungeonMinion::OnBeginOverlap(
    AActor* OverlappedActor,
    AActor* OtherActor
)
{
    if (!HasAuthority() || bIsDead || !IsValid(OtherActor))
    {
        return;
    }

    if (!OtherActor->IsA<AS1DungeonCharacter>())
    {
        return;
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            3.0f,
            FColor::Yellow,
            TEXT("Character captured!")
        );
    }
}

// =========================================
// HEARING
// =========================================

void AS1DungeonMinion::OnHearNoise(
    APawn* PawnInstigator,
    const FVector& Location,
    float Volume
)
{
    if (!HasAuthority() || bIsDead || bIsChasing)
    {
        return;
    }

    if (!IsValid(PawnInstigator) || PawnInstigator == this)
    {
        return;
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            3.0f,
            FColor::Green,
            TEXT("Noise detected!")
        );
    }

    GoToLocation(Location);
}

// =========================================
// TAKE DAMAGE AND DROP GOLD
// =========================================

void AS1DungeonMinion::OnDamage(
    AActor* DamagedActor,
    float Damage,
    const UDamageType* DamageType,
    AController* InstigatedBy,
    AActor* DamageCauser
)
{
    if (!HasAuthority() || bIsDead || Damage <= 0.0f)
    {
        return;
    }

    Health -= Damage;

    if (Health > 0.0f)
    {
        return;
    }

    bIsDead = true;

    // =====================================
    // SPAWN EXISTING GOLD PICKUP
    // =====================================

    if (SpawnedPickup && GetWorld())
    {
        FActorSpawnParameters Params;

        Params.SpawnCollisionHandlingOverride =
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

        AS1DungeonGoldPickup* DroppedPickup =
            GetWorld()->SpawnActor<AS1DungeonGoldPickup>(
                SpawnedPickup.Get(),
                GetActorLocation(),
                GetActorRotation(),
                Params
            );

        if (!DroppedPickup)
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("Failed to spawn GoldPickup from minion.")
            );
        }
    }

    Destroy();
}

// =========================================
// PATROL
// =========================================

void AS1DungeonMinion::SetNextPatrolLocation()
{
    if (!HasAuthority() || bIsDead || !GetController())
    {
        return;
    }

    bIsChasing = false;
    bIsInvestigating = false;

    GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;

    FVector NewLocation = FVector::ZeroVector;

    const bool bFoundLocation =
        UNavigationSystemV1::K2_GetRandomReachablePointInRadius(
            this,
            GetActorLocation(),
            NewLocation,
            PatrolRadius
        );

    if (bFoundLocation)
    {
        PatrolLocation = NewLocation;

        UAIBlueprintHelperLibrary::SimpleMoveToLocation(
            GetController(),
            PatrolLocation
        );
    }
}

// =========================================
// INVESTIGATE LOCATION
// =========================================

void AS1DungeonMinion::GoToLocation(const FVector& Location)
{
    if (!HasAuthority() || bIsDead || !GetController())
    {
        return;
    }

    PatrolLocation = Location;
    bIsInvestigating = true;

    GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;

    UAIBlueprintHelperLibrary::SimpleMoveToLocation(
        GetController(),
        PatrolLocation
    );
}

// =========================================
// CHASE PLAYER
// =========================================

void AS1DungeonMinion::Chase(APawn* Pawn)
{
    if (!HasAuthority() ||
        bIsDead ||
        !IsValid(Pawn) ||
        !GetController())
    {
        return;
    }

    bIsChasing = true;
    bIsInvestigating = false;

    GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;

    UAIBlueprintHelperLibrary::SimpleMoveToActor(
        GetController(),
        Pawn
    );

    // Alert nearby minions through GameMode.
    if (AS1DungeonGameMode* GameMode =
        Cast<AS1DungeonGameMode>(GetWorld()->GetAuthGameMode()))
    {
        GameMode->AlertMinions(
            this,
            Pawn->GetActorLocation(),
            AlertRadius
        );
    }
}

// =========================================
// TICK
// =========================================

void AS1DungeonMinion::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!HasAuthority() ||
        bIsDead ||
        !GetController() ||
        bIsChasing)
    {
        return;
    }

    const float DistanceToTarget = FVector::Dist(
        GetActorLocation(),
        PatrolLocation
    );

    if (DistanceToTarget <= 250.0f)
    {
        SetNextPatrolLocation();
    }
}
