
#include "S1DungeonMinion.h"
#include "S1DungeonDuoFeedback.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "S1DungeonCharacter.h"
#include "S1DungeonDuoCharacter.h"
#include "S1DungeonBaseWeaponProjectile.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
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

    // Resolve per-skeleton animation sets at construction; never retarget shared assets.
    auto LoadClip = [](const TCHAR* Path) -> UAnimSequence*
    {
        ConstructorHelpers::FObjectFinder<UAnimSequence> Found(Path);
        return Found.Object;
    };
    MinionSet.Idle = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_Idle"));
    MinionSet.Walk = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_Walk"));
    MinionSet.Run = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_Run"));
    MinionSet.Attack = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_Attack_1h_"));
    MinionSet.Heavy = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_HeavyAttack"));
    MinionSet.Shoot = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_Shoot_1h_"));
    MinionSet.Hit = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_Block"));
    MinionSet.Death = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_Defeat"));
    MinionSet.Down = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMinionAnimations/skeleton_minion_LayingDownIdle"));
    MageSet.Idle = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_Idle"));
    MageSet.Walk = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_Walk"));
    MageSet.Run = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_Run"));
    MageSet.Attack = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_Attack_1h_"));
    MageSet.Heavy = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_HeavyAttack"));
    MageSet.Shoot = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_Shoot_1h_"));
    MageSet.Hit = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_Block"));
    MageSet.Death = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_Defeat"));
    MageSet.Down = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonMageAnimations/skeleton_mage_LayingDownIdle"));
    ArcherSet.Idle = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_Idle"));
    ArcherSet.Walk = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_Walk"));
    ArcherSet.Run = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_Run"));
    ArcherSet.Attack = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_Attack_1h_"));
    ArcherSet.Heavy = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_HeavyAttack"));
    ArcherSet.Shoot = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_Shoot_1h_"));
    ArcherSet.Hit = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_Block"));
    ArcherSet.Death = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_Defeat"));
    ArcherSet.Down = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonArcherAnimations/skeleton_archer_LayingDownIdle"));
    WarriorSet.Idle = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_Idle"));
    WarriorSet.Walk = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_Walk"));
    WarriorSet.Run = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_Run"));
    WarriorSet.Attack = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_Attack_1h_"));
    WarriorSet.Heavy = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_HeavyAttack"));
    WarriorSet.Shoot = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_Shoot_1h_"));
    WarriorSet.Hit = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_Block"));
    WarriorSet.Death = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_Defeat"));
    WarriorSet.Down = LoadClip(TEXT("/Game/KayKit/Skeletons/SkeletonWarrionAnimations/skeleton_warrior_LayingDownIdle"));
    HeldEnemyWeapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MinionHeldWeapon"));
    HeldEnemyWeapon->SetupAttachment(GetMesh(), FName(TEXT("armRightSocket")));
    HeldEnemyWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeldEnemyWeapon->SetGenerateOverlapEvents(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SwordFinder(TEXT("/Game/KayKit/DungeonElements/sword_common"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> StaffFinder(TEXT("/Game/KayKit/DungeonElements/staff_common"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> AxeFinder(TEXT("/Game/KayKit/DungeonElements/axeDouble_common"));
    SwordAsset = SwordFinder.Object; StaffAsset = StaffFinder.Object; AxeAsset = AxeFinder.Object;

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
    InitializeCombatVisuals();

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

    if (AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(Pawn))
    {
        if (Duo->IsDuoDead()) return;
        if (!CombatTarget.IsValid()) Chase(Duo);
    }
    else if (!bIsChasing) Chase(Pawn);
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

    if (AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(OtherActor))
    {
        if (!Duo->IsDuoDead() && !CombatTarget.IsValid()) Chase(Duo);
        return;
    }
    if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, TEXT("Character captured!"));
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

    Health = FMath::Max(0.f, Health - Damage);

    if (Health > 0.0f)
    {
        GetWorldTimerManager().ClearTimer(AttackTimer);
        PendingTarget.Reset();
        AttackRecoveryUntil = GetWorld()->GetTimeSeconds() + 0.45;
        NextAttackAt = FMath::Max(NextAttackAt, AttackRecoveryUntil);
        MulticastMinionHit();
        return;
    }

    bIsDead = true;
    GetWorldTimerManager().ClearTimer(AttackTimer);
    CombatTarget.Reset();
    PendingTarget.Reset();
    if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    SetActorEnableCollision(false);
    MulticastMinionDeath();
    ForceNetUpdate();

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

    // Preserve existing gold drop and despawn, but allow defeat animation to finish.
    UAnimSequence* Death = DeathOverride ? DeathOverride.Get() : ActiveSet.Death.Get();
    SetLifeSpan(FMath::Clamp(Death ? Death->GetPlayLength() + 0.6f : 2.f, 1.3f, 5.f));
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
    CombatTarget.Reset();
    bChasingDuo = false;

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

    if (CombatTarget.IsValid()) return;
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

    CombatTarget = Cast<AS1DungeonDuoCharacter>(Pawn);
    bChasingDuo = CombatTarget.IsValid();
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
    if (GetNetMode() != NM_DedicatedServer) UpdateCombatVisuals(DeltaTime);
    if (!HasAuthority() || bIsDead || !GetController()) return;
    if (GetWorld()->GetTimeSeconds() >= NextDecisionAt)
    {
        NextDecisionAt = GetWorld()->GetTimeSeconds() + 0.22;
        UpdateCombatAI();
        if (!bIsChasing && FVector::Dist(GetActorLocation(), PatrolLocation) <= 250.f)
            SetNextPatrolLocation();
    }
}

void AS1DungeonMinion::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AS1DungeonMinion, bIsDead);
}

void AS1DungeonMinion::InitializeCombatVisuals()
{
    const USkeletalMesh* Model = GetMesh()->GetSkeletalMeshAsset();
    const FString ModelName = Model ? Model->GetName() : FString();
    if (ModelName.Equals(TEXT("skeleton_mage"), ESearchCase::IgnoreCase)) ActiveSet = MageSet;
    else if (ModelName.Equals(TEXT("skeleton_warrior"), ESearchCase::IgnoreCase)) ActiveSet = WarriorSet;
    else if (ModelName.Equals(TEXT("skeleton_archer"), ESearchCase::IgnoreCase)) ActiveSet = ArcherSet;
    else ActiveSet = MinionSet;
    ResolvedStyle = CombatStyle;
    if (ResolvedStyle == ES1MinionCombatStyle::Automatic)
    {
        const FString ClassName = GetClass()->GetName();
        if (ClassName.Contains(TEXT("Miniboss"))) ResolvedStyle = ES1MinionCombatStyle::Miniboss;
        else if (ClassName.Contains(TEXT("Sentinel"))) ResolvedStyle = ES1MinionCombatStyle::Ranged;
        else ResolvedStyle = ES1MinionCombatStyle::Melee;
    }
    HeldEnemyWeapon->SetStaticMesh(ResolvedStyle == ES1MinionCombatStyle::Ranged ? StaffAsset.Get() :
        (ResolvedStyle == ES1MinionCombatStyle::Miniboss ? AxeAsset.Get() : SwordAsset.Get()));
    // V5.1: keep the socket's position and rotation, but never inherit its scale.
    // Normalize imported mesh units to a sensible world-space weapon length.
    HeldEnemyWeapon->SetAbsolute(false, false, true);
    HeldEnemyWeapon->SetRelativeLocationAndRotation(HeldWeaponOffset.GetLocation(), HeldWeaponOffset.GetRotation());
    const double WeaponHeightRatio = ResolvedStyle == ES1MinionCombatStyle::Ranged ? 0.72 :
        (ResolvedStyle == ES1MinionCombatStyle::Miniboss ? 0.60 : 0.43);
    const double TargetWeaponLength = 2.0 * GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * WeaponHeightRatio;
    if (const UStaticMesh* EquippedAsset = HeldEnemyWeapon->GetStaticMesh())
    {
        const double AssetLength = EquippedAsset->GetBoundingBox().GetSize().GetMax();
        if (FMath::IsFinite(AssetLength) && AssetLength > KINDA_SMALL_NUMBER &&
            FMath::IsFinite(TargetWeaponLength) && TargetWeaponLength > KINDA_SMALL_NUMBER)
        {
            const double UniformWorldScale = TargetWeaponLength / AssetLength;
            HeldEnemyWeapon->SetWorldScale3D(FVector(UniformWorldScale));
        }
    }
    HeldEnemyWeapon->SetVisibility(GetMesh()->DoesSocketExist(FName(TEXT("armRightSocket"))));
    if (GetNetMode() == NM_DedicatedServer) return;
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    GetMesh()->GlobalAnimRateScale = 1.f;
    GetMesh()->SetComponentTickEnabled(true);
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    PlayMinionClip(ActiveSet.Idle.Get(), true);
}

bool AS1DungeonMinion::PlayMinionClip(UAnimSequence* Clip, bool bLoop)
{
    if (!Clip || !GetMesh()->GetSkeletalMeshAsset() || Clip->GetSkeleton() != GetMesh()->GetSkeletalMeshAsset()->GetSkeleton()) return false;
    UAnimSingleNodeInstance* Single = GetMesh()->GetSingleNodeInstance();
    if (!bLoop || !Single || Single->GetAnimationAsset() != Clip || !Single->IsPlaying() || !Single->IsLooping())
        GetMesh()->PlayAnimation(Clip, bLoop);
    if (!bLoop)
        if (UAnimSingleNodeInstance* NewSingle = GetMesh()->GetSingleNodeInstance())
        { NewSingle->SetPosition(0.f, false); NewSingle->SetPlaying(true); }
    return true;
}

void AS1DungeonMinion::PlayMinionSound(USoundBase* Sound, uint8 FallbackKind)
{
    const TCHAR* Folder = ResolvedStyle == ES1MinionCombatStyle::Ranged ? TEXT("Sentinel") :
        (ResolvedStyle == ES1MinionCombatStyle::Miniboss ? TEXT("Miniboss") : TEXT("Minion"));
    S1DuoFeedback::Play(this, Sound, FallbackKind, Folder);
}

void AS1DungeonMinion::UpdateCombatVisuals(float DeltaTime)
{
    VisualLock = FMath::Max(0.f, VisualLock - DeltaTime);
    if (bIsDead)
    {
        if (!bPlayedDeath) MulticastMinionDeath_Implementation();
        if (VisualLock <= 0.f) PlayMinionClip(ActiveSet.Down.Get(), true);
        return;
    }
    if (VisualLock > 0.f) return;
    const float Speed = static_cast<float>(GetVelocity().Size2D());
    PlayMinionClip(Speed < 10.f ? ActiveSet.Idle.Get() :
        (Speed > (PatrolSpeed + ChaseSpeed) * 0.5f ? ActiveSet.Run.Get() : ActiveSet.Walk.Get()), true);
}

void AS1DungeonMinion::UpdateCombatAI()
{
    AAIController* AI = Cast<AAIController>(GetController());
    if (!AI || !GetWorld()) return;
    AS1DungeonDuoCharacter* Target = CombatTarget.Get();
    const float DetectionRange = FMath::Max(1500.f, PawnSense ? PawnSense->SightRadius : 1500.f);
    if (!IsValid(Target) || Target->IsDuoDead() || FVector::DistSquared(Target->GetActorLocation(), GetActorLocation()) > FMath::Square(static_cast<double>(DetectionRange * 2.f)))
    {
        Target = nullptr;
        double Best = FMath::Square(static_cast<double>(DetectionRange));
        for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        {
            APlayerController* PC = It->Get();
            AS1DungeonDuoCharacter* Candidate = PC ? Cast<AS1DungeonDuoCharacter>(PC->GetPawn()) : nullptr;
            if (!IsValid(Candidate) || Candidate->IsDuoDead()) continue;
            const double Distance = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());
            if (Distance < Best && AI->LineOfSightTo(Candidate)) { Target = Candidate; Best = Distance; }
        }
        if (Target) Chase(Target);
        else if (bChasingDuo)
        {
            // Preserve legacy non-Duo chase behaviour if no Duo is present.
            SetNextPatrolLocation();
            return;
        }
    }
    if (!Target) return;
    if (GetWorldTimerManager().IsTimerActive(AttackTimer)) return;
    if (GetWorld()->GetTimeSeconds() < AttackRecoveryUntil) return;
    const bool bRanged = ResolvedStyle == ES1MinionCombatStyle::Ranged;
    const bool bHeavy = ResolvedStyle == ES1MinionCombatStyle::Miniboss && bHeavyNext;
    const float Range = bRanged ? RangedRange : (bHeavy ? HeavyRange : MeleeRange);
    const double Distance = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
    if (Distance <= Range && AI->LineOfSightTo(Target))
    {
        AI->StopMovement();
        GetCharacterMovement()->StopMovementImmediately();
        FVector Direction = Target->GetActorLocation() - GetActorLocation(); Direction.Z = 0.f;
        if (!Direction.IsNearlyZero()) SetActorRotation(Direction.Rotation());
        if (GetWorld()->GetTimeSeconds() >= NextAttackAt)
            StartCombatAttack(Target, bRanged ? 1 : (bHeavy ? 2 : 0));
    }
    else
    {
        GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;
        AI->MoveToActor(Target, FMath::Max(40.f, Range * 0.65f), false);
    }
}

void AS1DungeonMinion::StartCombatAttack(AS1DungeonDuoCharacter* Target, uint8 AttackKind)
{
    if (!HasAuthority() || bIsDead || !IsValid(Target) || Target->IsDuoDead()) return;
    PendingAttack = AttackKind;
    PendingTarget = Target;
    const float Windup = AttackKind == 2 ? 0.65f : (AttackKind == 1 ? 0.45f : 0.35f);
    UAnimSequence* AttackClip = AttackKind == 2 ? ActiveSet.Heavy.Get() : (AttackKind == 1 ? ActiveSet.Shoot.Get() : ActiveSet.Attack.Get());
    AttackRecoveryUntil = GetWorld()->GetTimeSeconds() + FMath::Max(Windup, AttackClip ? AttackClip->GetPlayLength() : Windup + 0.3f);
    NextAttackAt = FMath::Max(AttackRecoveryUntil, static_cast<double>(GetWorld()->GetTimeSeconds()) + AttackCooldown);
    if (ResolvedStyle == ES1MinionCombatStyle::Miniboss) bHeavyNext = !bHeavyNext;
    MulticastCombatAttack(AttackKind);
    GetWorldTimerManager().SetTimer(AttackTimer, this, &AS1DungeonMinion::ResolveCombatAttack, Windup, false);
}

void AS1DungeonMinion::ResolveCombatAttack()
{
    AS1DungeonDuoCharacter* Target = PendingTarget.Get();
    PendingTarget.Reset();
    AAIController* AI = Cast<AAIController>(GetController());
    if (!HasAuthority() || bIsDead || !AI || !IsValid(Target) || Target->IsDuoDead() || !AI->LineOfSightTo(Target)) return;
    const float Range = PendingAttack == 1 ? RangedRange : (PendingAttack == 2 ? HeavyRange : MeleeRange);
    if (FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > Range + 25.f) return;
    if (PendingAttack == 1)
    {
        const FVector Direction = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal();
        const FVector Start = GetActorLocation() + Direction * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 24.f);
        FActorSpawnParameters Params;
        Params.Owner = this; Params.Instigator = this;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AS1DungeonMageBolt* Bolt = GetWorld()->SpawnActor<AS1DungeonMageBolt>(AS1DungeonMageBolt::StaticClass(), Start, Direction.Rotation(), Params);
        if (Bolt) Bolt->SetDamageAmount(RangedDamage);
        return;
    }
    // Heavy attack checks all living players within its forward cone. Standard attack hits its target only.
    if (PendingAttack == 2)
    {
        for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        {
            APlayerController* PC = It->Get();
            AS1DungeonDuoCharacter* Candidate = PC ? Cast<AS1DungeonDuoCharacter>(PC->GetPawn()) : nullptr;
            if (!IsValid(Candidate) || Candidate->IsDuoDead()) continue;
            const FVector Delta = Candidate->GetActorLocation() - GetActorLocation();
            if (Delta.Size() <= HeavyRange && FVector::DotProduct(GetActorForwardVector(), Delta.GetSafeNormal2D()) >= 0.35 && AI->LineOfSightTo(Candidate))
                UGameplayStatics::ApplyDamage(Candidate, HeavyDamage, AI, this, UDamageType::StaticClass());
        }
    }
    else if (FVector::DotProduct(GetActorForwardVector(), (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D()) >= 0.15)
        UGameplayStatics::ApplyDamage(Target, MeleeDamage, AI, this, UDamageType::StaticClass());
}

void AS1DungeonMinion::MulticastCombatAttack_Implementation(uint8 AttackKind)
{
    if (bIsDead || GetNetMode() == NM_DedicatedServer) return;
    UAnimSequence* Clip = AttackKind == 2 ? ActiveSet.Heavy.Get() : (AttackKind == 1 ? ActiveSet.Shoot.Get() : ActiveSet.Attack.Get());
    if (PlayMinionClip(Clip, false)) VisualLock = Clip->GetPlayLength();
    PlayMinionSound(AttackKind == 2 ? HeavySound.Get() : (AttackKind == 1 ? RangedSound.Get() : AttackSound.Get()), AttackKind == 2 ? 4 : (AttackKind == 1 ? 1 : 2));
}

void AS1DungeonMinion::MulticastMinionHit_Implementation()
{
    if (bIsDead || GetNetMode() == NM_DedicatedServer) return;
    UAnimSequence* Clip = HitOverride ? HitOverride.Get() : ActiveSet.Hit.Get();
    if (PlayMinionClip(Clip, false)) VisualLock = FMath::Min(Clip->GetPlayLength(), 0.45f);
    PlayMinionSound(HitSound.Get(), 5);
}

void AS1DungeonMinion::MulticastMinionDeath_Implementation()
{
    bIsDead = true;
    SetActorEnableCollision(false);
    GetCharacterMovement()->DisableMovement();
    if (bPlayedDeath || GetNetMode() == NM_DedicatedServer) return;
    bPlayedDeath = true;
    UAnimSequence* Clip = DeathOverride ? DeathOverride.Get() : ActiveSet.Death.Get();
    if (PlayMinionClip(Clip, false)) VisualLock = Clip->GetPlayLength();
    else VisualLock = 0.f;
    PlayMinionSound(DeathSound.Get(), 6);
}
