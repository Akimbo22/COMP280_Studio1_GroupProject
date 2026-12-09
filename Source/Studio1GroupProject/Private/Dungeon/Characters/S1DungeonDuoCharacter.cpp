#include "S1DungeonDuoCharacter.h"
#include "S1DungeonDuoFeedback.h"
#include "S1DungeonDuoGameMode.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "S1DungeonCharacterStats.h"
#include "S1DungeonBaseWeaponProjectile.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "S1DungeonMinion.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "S1DungeonWeaponProjectileComponent.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DataTable.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

AS1DungeonDuoCharacter::AS1DungeonDuoCharacter()
{
    bReplicates = true;
    SetReplicateMovement(true);
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::Disabled;
    static ConstructorHelpers::FObjectFinder<UDataTable> Stats(TEXT("/Game/Data/DT_CharacterStats"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultIMC(TEXT("/Game/Input/IMC_Default"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> WeaponsIMC(TEXT("/Game/Input/IMC_Weapons"));
    static ConstructorHelpers::FObjectFinder<UInputAction> MoveFinder(TEXT("/Game/Input/IA_Move"));
    static ConstructorHelpers::FObjectFinder<UInputAction> LookFinder(TEXT("/Game/Input/IA_Look"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Sprint(TEXT("/Game/Input/IA_Sprint"));
    static ConstructorHelpers::FObjectFinder<UInputAction> InteractFinder(TEXT("/Game/Input/IA_Interact"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Throw(TEXT("/Game/Input/IA_Throw"));
    CharacterDataTable = Stats.Object;
    DefaultMappingContext = DefaultIMC.Object;
    MoveAction = MoveFinder.Object;
    LookAction = LookFinder.Object;
    SprintAction = Sprint.Object;
    InteractAction = InteractFinder.Object;
    DuoWeaponContext = WeaponsIMC.Object;
    DuoThrowAction = Throw.Object;

    // Original third-person camera, with an explicit active follow camera.
    GetCameraBoom()->TargetArmLength = 800.f;
    GetCameraBoom()->bUsePawnControlRotation = true;
    GetFollowCamera()->bUsePawnControlRotation = false;
    GetFollowCamera()->SetAutoActivate(true);
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    GetMesh()->GlobalAnimRateScale = 1.f;
    GetCharacterMovement()->JumpZVelocity = 559.017f;
    GetCharacterMovement()->AirControl = 0.35f;
    JumpMaxCount = 1;
    HeldWeapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DuoHeldWeapon"));
    HeldWeapon->SetupAttachment(GetMesh(), FName(TEXT("armRightSocket")));
    HeldWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeldWeapon->SetGenerateOverlapEvents(false);
}

void AS1DungeonDuoCharacter::ConfigureVisuals(USkeletalMesh* Model, UAnimSequence* Idle,
    UAnimSequence* Walk, UAnimSequence* Run, UAnimSequence* Throw)
{
    if (Model) GetMesh()->SetSkeletalMesh(Model);
    IdleClip = Idle;
    WalkClip = Walk;
    RunClip = Run;
    ThrowClip = Throw;
}

AS1DungeonDuoMage::AS1DungeonDuoMage()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/KayKit/Characters/mage"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Run"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Throw(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Throw"));
    ConfigureVisuals(Model.Object, Idle.Object, Walk.Object, Run.Object, Throw.Object);
    static ConstructorHelpers::FObjectFinder<UAnimSequence> JumpAsset(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Jump"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> SecondaryAsset(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Attack_1h_"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> FallbackHitAsset(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Block"));
    ConfigureActionVisuals(JumpAsset.Object, SecondaryAsset.Object, FallbackHitAsset.Object,
        TEXT("/Game/KayKit/Characters/MageAnimations/mage_Hit.mage_Hit"), true);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> StaffAsset(TEXT("/Game/KayKit/DungeonElements/staff_common"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DeathAsset(TEXT("/Game/KayKit/Characters/MageAnimations/mage_Defeat"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DownAsset(TEXT("/Game/KayKit/Characters/MageAnimations/mage_LayingDownIdle"));
    ConfigureCombatAppearance(StaffAsset.Object, DeathAsset.Object, DownAsset.Object);
    GetWeapon()->SetProjectileClass(AS1DungeonMageBolt::StaticClass());
    HeldWeaponHeightRatio = 0.78;
    SecondaryDamage = 3.f;
    SecondaryRange = 350.f;
    SecondaryCooldown = 1.5f;
    SecondaryWindup = 0.3f;
}

AS1DungeonDuoBarbarian::AS1DungeonDuoBarbarian()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/KayKit/Characters/barbarian"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Run"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Throw(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Throw"));
    ConfigureVisuals(Model.Object, Idle.Object, Walk.Object, Run.Object, Throw.Object);
    static ConstructorHelpers::FObjectFinder<UAnimSequence> JumpAsset(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Jump"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> SecondaryAsset(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_HeavyAttack"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> FallbackHitAsset(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Block"));
    ConfigureActionVisuals(JumpAsset.Object, SecondaryAsset.Object, FallbackHitAsset.Object,
        TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Hit.barbarian_Hit"), false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> AxeAsset(TEXT("/Game/KayKit/DungeonElements/axe_common"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DeathAsset(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Defeat"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DownAsset(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_LayingDownIdle"));
    ConfigureCombatAppearance(AxeAsset.Object, DeathAsset.Object, DownAsset.Object);
    GetWeapon()->SetProjectileClass(AS1DungeonBarbarianAxe::StaticClass());
    SecondaryDamage = 4.5f;
    SecondaryRange = 275.f;
    SecondaryCooldown = 1.25f;
    SecondaryWindup = 0.45f;
}

AS1DungeonDuoRogue::AS1DungeonDuoRogue()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/KayKit/Characters/rogue"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Run"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Primary(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Throw"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> JumpAsset(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Jump"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> SecondaryAsset(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_AttackSpinning"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> FallbackHitAsset(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Block"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DeathAsset(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Defeat"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DownAsset(TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_LayingDownIdle"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponAsset(TEXT("/Game/KayKit/DungeonElements/dagger_common"));
    ConfigureVisuals(Model.Object, Idle.Object, Walk.Object, Run.Object, Primary.Object);
    ConfigureActionVisuals(JumpAsset.Object, SecondaryAsset.Object, FallbackHitAsset.Object,
        TEXT("/Game/KayKit/Characters/RogueAnimation/rogue_Hit.rogue_Hit"), true);
    ConfigureCombatAppearance(WeaponAsset.Object, DeathAsset.Object, DownAsset.Object);
    GetWeapon()->SetProjectileClass(AS1DungeonRogueDagger::StaticClass());
    HeldWeaponHeightRatio = 0.25;
    SecondaryDamage = 3.50f;
    SecondaryRange = 260.00f;
    SecondaryCooldown = 1.25f;
    SecondaryWindup = 0.35f;
}

AS1DungeonDuoKnight::AS1DungeonDuoKnight()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/KayKit/Characters/knight"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Run"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Primary(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Attack_1h_"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> JumpAsset(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Jump"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> SecondaryAsset(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_HeavyAttack"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> FallbackHitAsset(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Block"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DeathAsset(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Defeat"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> DownAsset(TEXT("/Game/KayKit/Characters/KnightAnimations/knight_LayingDownIdle"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponAsset(TEXT("/Game/KayKit/DungeonElements/sword_common"));
    ConfigureVisuals(Model.Object, Idle.Object, Walk.Object, Run.Object, Primary.Object);
    ConfigureActionVisuals(JumpAsset.Object, SecondaryAsset.Object, FallbackHitAsset.Object,
        TEXT("/Game/KayKit/Characters/KnightAnimations/knight_Hit.knight_Hit"), false);
    ConfigureCombatAppearance(WeaponAsset.Object, DeathAsset.Object, DownAsset.Object);
    GetWeapon()->SetProjectileClass(AS1DungeonBaseWeaponProjectile::StaticClass());
    HeldWeaponHeightRatio = 0.48;
    SecondaryDamage = 5.00f;
    SecondaryRange = 285.00f;
    SecondaryCooldown = 1.40f;
    SecondaryWindup = 0.45f;
    bMeleePrimary = true;
    PrimaryMeleeDamage = 3.5f;
    PrimaryMeleeRange = 220.f;
}

void AS1DungeonDuoCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority()) CurrentHealth = FMath::Max(1.f, MaxHealth);
    // V5.1: keep the socket's position and rotation, but never inherit its scale.
    // Normalize imported mesh units to a sensible world-space weapon length.
    HeldWeapon->SetAbsolute(false, false, true);
    HeldWeapon->SetRelativeLocationAndRotation(WeaponOffset.GetLocation(), WeaponOffset.GetRotation());
    const double WeaponHeightRatio = HeldWeaponHeightRatio;
    const double TargetWeaponLength = 2.0 * GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * WeaponHeightRatio;
    if (const UStaticMesh* EquippedAsset = HeldWeapon->GetStaticMesh())
    {
        const double AssetLength = EquippedAsset->GetBoundingBox().GetSize().GetMax();
        if (FMath::IsFinite(AssetLength) && AssetLength > KINDA_SMALL_NUMBER &&
            FMath::IsFinite(TargetWeaponLength) && TargetWeaponLength > KINDA_SMALL_NUMBER)
        {
            const double UniformWorldScale = TargetWeaponLength / AssetLength;
            HeldWeapon->SetWorldScale3D(FVector(UniformWorldScale));
        }
    }
    if (!GetMesh()->DoesSocketExist(FName(TEXT("armRightSocket"))))
    {
        HeldWeapon->SetVisibility(false);
        UE_LOG(LogTemp, Warning, TEXT("[Duo] %s has no armRightSocket"), *GetName());
    }
    if (GetNetMode() != NM_DedicatedServer) InitializeVisuals();
}

void AS1DungeonDuoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    // Build an isolated Enhanced Input context before the parent binds its actions.
    // Do not modify any shared input assets or animation assets in the Content Browser.
    APlayerController* PC = Cast<APlayerController>(GetController());
    UEnhancedInputLocalPlayerSubsystem* Subsystem = PC && PC->GetLocalPlayer()
        ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
    if (!NativeDuoContext)
    {
        if (Subsystem && DefaultMappingContext) Subsystem->RemoveMappingContext(DefaultMappingContext);
        if (Subsystem && DuoWeaponContext) Subsystem->RemoveMappingContext(DuoWeaponContext);
        NativeDuoContext = NewObject<UInputMappingContext>(this, NAME_None, RF_Transient);
        auto CreateAction = [this](EInputActionValueType Type)
        {
            UInputAction* NewAction = NewObject<UInputAction>(this, NAME_None, RF_Transient);
            NewAction->ValueType = Type;
            return NewAction;
        };
        MoveAction = CreateAction(EInputActionValueType::Axis2D);
        LookAction = CreateAction(EInputActionValueType::Axis2D);
        SprintAction = CreateAction(EInputActionValueType::Boolean);
        InteractAction = CreateAction(EInputActionValueType::Boolean);
        DuoThrowAction = CreateAction(EInputActionValueType::Boolean);
        DuoJumpAction = CreateAction(EInputActionValueType::Boolean);
        DuoSecondaryAction = CreateAction(EInputActionValueType::Boolean);
        DuoReviveAction = CreateAction(EInputActionValueType::Boolean);
        auto MapMoveKey = [this](const FKey& Key, bool bNegative, bool bForwardAxis)
        {
            FEnhancedActionKeyMapping& Mapping = NativeDuoContext->MapKey(MoveAction, Key);
            if (bNegative)
            {
                Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(NativeDuoContext));
            }
            if (bForwardAxis)
            {
                UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(NativeDuoContext);
                Swizzle->Order = EInputAxisSwizzle::YXZ;
                Mapping.Modifiers.Add(Swizzle);
            }
        };
        MapMoveKey(EKeys::W, false, true);
        MapMoveKey(EKeys::S, true, true);
        MapMoveKey(EKeys::A, true, false);
        MapMoveKey(EKeys::D, false, false);
        NativeDuoContext->MapKey(MoveAction, EKeys::Gamepad_Left2D);
        NativeDuoContext->MapKey(LookAction, EKeys::Mouse2D);
        NativeDuoContext->MapKey(SprintAction, EKeys::LeftShift);
        NativeDuoContext->MapKey(InteractAction, EKeys::E);
        NativeDuoContext->MapKey(DuoThrowAction, EKeys::LeftMouseButton);
        NativeDuoContext->MapKey(DuoJumpAction, EKeys::SpaceBar);
        NativeDuoContext->MapKey(DuoSecondaryAction, EKeys::RightMouseButton);
        NativeDuoContext->MapKey(DuoReviveAction, EKeys::R);
        DefaultMappingContext = NativeDuoContext;
    }
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    if (Subsystem && PC && PC->IsLocalController())
    {
        DuoInputSubsystem = Subsystem;
        Subsystem->AddMappingContext(NativeDuoContext, 0);
        GetFollowCamera()->Activate(true);
        UE_LOG(LogTemp, Display, TEXT("[Duo] %s native WASD/Look/Sprint/Interact/Throw context installed"), *GetName());
    }
    if (auto* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        Enhanced->BindAction(DuoThrowAction, ETriggerEvent::Started, this, &AS1DungeonDuoCharacter::RequestDuoThrow);
        Enhanced->BindAction(DuoJumpAction, ETriggerEvent::Started, this, &AS1DungeonDuoCharacter::StartDuoJump);
        Enhanced->BindAction(DuoJumpAction, ETriggerEvent::Completed, this, &AS1DungeonDuoCharacter::EndDuoJump);
        Enhanced->BindAction(DuoJumpAction, ETriggerEvent::Canceled, this, &AS1DungeonDuoCharacter::EndDuoJump);
        Enhanced->BindAction(DuoSecondaryAction, ETriggerEvent::Started, this, &AS1DungeonDuoCharacter::RequestSecondaryAttack);
        Enhanced->BindAction(DuoReviveAction, ETriggerEvent::Started, this, &AS1DungeonDuoCharacter::RequestRevive);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[Duo] %s missing Enhanced Input component"), *GetName());
    }
}

void AS1DungeonDuoCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = DuoInputSubsystem.Get())
    {
        if (NativeDuoContext) Subsystem->RemoveMappingContext(NativeDuoContext);
    }
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(SecondaryDamageTimer);
    Super::EndPlay(EndPlayReason);
}

void AS1DungeonDuoCharacter::RequestDuoThrow()
{
    if (IsDuoDead() || HitRemaining > 0.f || SecondaryRemaining > 0.f) return;
    if (GetWeapon()) GetWeapon()->RequestDuoThrow();
}

bool AS1DungeonDuoCharacter::ValidateBlendSpace(UBlendSpace* Candidate)
{
    const USkeletalMesh* Model = GetMesh()->GetSkeletalMeshAsset();
    if (!Candidate || !Model || Candidate->GetSkeleton() != Model->GetSkeleton()) return false;
    bool bIdle = false, bWalk = false, bRun = false;
    FVector I = FVector::ZeroVector, W = FVector::ZeroVector, R = FVector::ZeroVector;
    for (int32 Index = 0; Index < Candidate->GetNumberOfBlendSamples(); ++Index)
    {
        const FBlendSample& Sample = Candidate->GetBlendSample(Index);
        if (!Sample.Animation || Sample.Animation->GetSkeleton() != Model->GetSkeleton()) return false;
        const FString Name = Sample.Animation->GetName();
        if (!bIdle && (Sample.Animation == IdleClip.Get() || Name.EndsWith(TEXT("_Idle")))) { I = Sample.SampleValue; bIdle = true; }
        if (!bWalk && (Sample.Animation == WalkClip.Get() || Name.EndsWith(TEXT("_Walk")))) { W = Sample.SampleValue; bWalk = true; }
        if (!bRun && (Sample.Animation == RunClip.Get() || Name.EndsWith(TEXT("_Run")))) { R = Sample.SampleValue; bRun = true; }
    }
    if (!(bIdle && bWalk && bRun) || I.Equals(W) || W.Equals(R)) return false;
    IdlePoint = I; WalkPoint = W; RunPoint = R;
    return true;
}

void AS1DungeonDuoCharacter::FindLocomotionBlendSpace()
{
    if (ValidateBlendSpace(LocomotionBlendSpace)) { bBlendReady = true; return; }
    LocomotionBlendSpace = nullptr;
    bBlendReady = false;
    UE_LOG(LogTemp, Display, TEXT("[Duo] %s using direct character-specific idle/walk/run clips"), *GetName());
}

void AS1DungeonDuoCharacter::InitializeVisuals()
{
    if (bVisualsInitialized) return;
    bVisualsInitialized = true;
    USkeletalMeshComponent* VisualMesh = GetMesh();
    if (!VisualMesh || !VisualMesh->GetSkeletalMeshAsset()) return;
    VisualMesh->SetComponentTickEnabled(true);
    VisualMesh->GlobalAnimRateScale = 1.f;
    VisualMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    const auto* Skeleton = VisualMesh->GetSkeletalMeshAsset()->GetSkeleton();
    auto Verify = [this, Skeleton](UAnimSequence* Clip, const TCHAR* Label)
    {
        if (!Clip || Clip->GetSkeleton() != Skeleton)
            UE_LOG(LogTemp, Error, TEXT("[Duo] %s missing or mismatched %s clip"), *GetName(), Label);
    };
    Verify(IdleClip, TEXT("idle")); Verify(WalkClip, TEXT("walk"));
    Verify(RunClip, TEXT("run")); Verify(ThrowClip, TEXT("throw"));
    Verify(JumpClip, TEXT("jump")); Verify(SecondaryClip, TEXT("secondary attack"));
    // The archived pack has no dedicated Hit clip. Load one if the user imports it.
    ResolvedHitClip = nullptr;
    if (!HitReactionAsset.IsNull()) ResolvedHitClip = HitReactionAsset.LoadSynchronous();
    if (!CanPlayClip(ResolvedHitClip.Get())) ResolvedHitClip = nullptr;
    if (!ResolvedHitClip)
        UE_LOG(LogTemp, Display, TEXT("[Duo] %s has no compatible Hit clip; using Block as temporary reaction"), *GetName());
    FindLocomotionBlendSpace();
    UpdateLocomotion();
}

void AS1DungeonDuoCharacter::PlayLoop(UAnimationAsset* Asset)
{
    if (!Asset || !GetMesh()->GetSkeletalMeshAsset() || Asset->GetSkeleton() != GetMesh()->GetSkeletalMeshAsset()->GetSkeleton()) return;
    UAnimSingleNodeInstance* Single = GetMesh()->GetSingleNodeInstance();
    if (!Single || Single->GetAnimationAsset() != Asset || !Single->IsPlaying() || !Single->IsLooping())
        GetMesh()->PlayAnimation(Asset, true);
}

void AS1DungeonDuoCharacter::UpdateLocomotion()
{
    const float Speed = static_cast<float>(GetVelocity().Size2D());
    const auto* Stats = GetCharacterStats();
    const float WalkSpeed = Stats ? FMath::Max(Stats->WalkSpeed, 20.f) : 250.f;
    const float RunSpeed = Stats ? FMath::Max(Stats->SprintSpeed, WalkSpeed + 1.f) : 500.f;
    if (bBlendReady && LocomotionBlendSpace)
    {
        PlayLoop(LocomotionBlendSpace);
        if (auto* Single = GetMesh()->GetSingleNodeInstance())
        {
            const FVector Position = Speed <= WalkSpeed
                ? FMath::Lerp(IdlePoint, WalkPoint, FMath::Clamp(Speed / WalkSpeed, 0.f, 1.f))
                : FMath::Lerp(WalkPoint, RunPoint, FMath::Clamp((Speed-WalkSpeed)/(RunSpeed-WalkSpeed), 0.f, 1.f));
            Single->SetBlendSpacePosition(Position);
            return;
        }
    }
    // Stable clip transitions with hysteresis when no compatible Blend Space exists.
    bMovingVisual = Speed > (bMovingVisual ? 5.f : 12.f);
    const float RunThreshold = (WalkSpeed + RunSpeed) * .5f;
    bRunningVisual = bMovingVisual && Speed > (RunThreshold + (bRunningVisual ? -10.f : 10.f));
    UAnimSequence* Clip = !bMovingVisual ? IdleClip.Get() : (bRunningVisual ? RunClip.Get() : WalkClip.Get());
    PlayLoop(Clip);
}

void AS1DungeonDuoCharacter::Tick(float DeltaSeconds)
{
    if (IsDuoDead())
    {
        if (!bDeathVisualStarted) EnterDuoDeath();
        if (GetNetMode() != NM_DedicatedServer)
        {
            DeathVisualRemaining = FMath::Max(0.f, DeathVisualRemaining - DeltaSeconds);
            if (DeathVisualRemaining <= 0.f && CanPlayClip(DownClip.Get())) PlayLoop(DownClip.Get());
        }
        return;
    }
    Super::Tick(DeltaSeconds);
    if (GetNetMode() == NM_DedicatedServer) return;
    if (!bVisualsInitialized) InitializeVisuals();
    HitRemaining = FMath::Max(0.f, HitRemaining - DeltaSeconds);
    SecondaryRemaining = FMath::Max(0.f, SecondaryRemaining - DeltaSeconds);
    ThrowRemaining = FMath::Max(0.f, ThrowRemaining - DeltaSeconds);
    if (HitRemaining > 0.f || SecondaryRemaining > 0.f || ThrowRemaining > 0.f) return;

    // Every rendered pawn uses its own replicated/predicted movement mode.
    if (GetCharacterMovement()->IsFalling() && CanPlayClip(JumpClip.Get()))
    {
        if (!bJumpVisual)
        {
            PlayOneShot(JumpClip.Get());
            PlayDuoSound(JumpSound.Get(), 0);
            bJumpVisual = true;
        }
        // Single-node non-looping playback holds its end pose until landing.
        return;
    }
    bJumpVisual = false;
    UpdateLocomotion();
}

void AS1DungeonDuoCharacter::ConfigureActionVisuals(UAnimSequence* InJump,
    UAnimSequence* InSecondary, UAnimSequence* InFallbackHit, const TCHAR* InHitPath,
    bool bInAreaAttack)
{
    JumpClip = InJump;
    SecondaryClip = InSecondary;
    FallbackHitClip = InFallbackHit;
    HitReactionAsset = TSoftObjectPtr<UAnimSequence>(FSoftObjectPath(InHitPath));
    bAreaAttack = bInAreaAttack;
}

bool AS1DungeonDuoCharacter::CanPlayClip(const UAnimSequence* Clip) const
{
    const USkeletalMesh* Model = GetMesh() ? GetMesh()->GetSkeletalMeshAsset() : nullptr;
    return Clip && Model && Clip->GetSkeleton() == Model->GetSkeleton();
}

float AS1DungeonDuoCharacter::PlayOneShot(UAnimSequence* Clip)
{
    if (!CanPlayClip(Clip)) return 0.f;
    GetMesh()->PlayAnimation(Clip, false);
    if (UAnimSingleNodeInstance* Single = GetMesh()->GetSingleNodeInstance())
    {
        Single->SetPosition(0.f, false);
        Single->SetPlaying(true);
    }
    return FMath::Max(0.05f, Clip->GetPlayLength());
}

void AS1DungeonDuoCharacter::PlayDuoThrow()
{
    if (IsDuoDead() || GetNetMode() == NM_DedicatedServer) return;
    if (!bVisualsInitialized) InitializeVisuals();
    if (HitRemaining > 0.f || SecondaryRemaining > 0.f) return;
    ThrowRemaining = PlayOneShot(ThrowClip.Get());
    PlayDuoSound(PrimarySound.Get(), IsA<AS1DungeonDuoMage>() ? 1 : 2);
    bJumpVisual = false;
}

void AS1DungeonDuoCharacter::StartDuoJump() { if (!IsDuoDead()) Jump(); }
void AS1DungeonDuoCharacter::EndDuoJump() { StopJumping(); }

void AS1DungeonDuoCharacter::RequestSecondaryAttack()
{
    if (IsDuoDead() || HitRemaining > 0.f || ThrowRemaining > 0.f || SecondaryRemaining > 0.f) return;
    ServerSecondaryAttack();
}

void AS1DungeonDuoCharacter::ServerSecondaryAttack_Implementation()
{
    UWorld* World = GetWorld();
    if (!HasAuthority() || IsDuoDead() || !World || !GetController() || GetCharacterMovement()->IsFalling()) return;
    const double Now = World->GetTimeSeconds();
    if (Now < NextSecondaryTime || Now < PrimaryBlockedUntil || Now < HitBlockedUntil || World->GetTimerManager().IsTimerActive(SecondaryDamageTimer)) return;
    SecondaryBlockedUntil = Now + FMath::Max(SecondaryWindup + 0.05f, SecondaryClip ? SecondaryClip->GetPlayLength() : 0.8f);
    NextSecondaryTime = Now + FMath::Max(SecondaryCooldown, SecondaryWindup + 0.05f);
    MulticastSecondaryAttack();
    World->GetTimerManager().SetTimer(SecondaryDamageTimer, this,
        &AS1DungeonDuoCharacter::ApplySecondaryDamage, FMath::Max(0.01f, SecondaryWindup), false);
}

void AS1DungeonDuoCharacter::MulticastSecondaryAttack_Implementation()
{
    if (GetNetMode() == NM_DedicatedServer) return;
    if (!bVisualsInitialized) InitializeVisuals();
    if (HitRemaining > 0.f) return;
    if (IsDuoDead()) return;
    PlayDuoSound(SecondarySound.Get(), IsA<AS1DungeonDuoMage>() ? 3 : 4);
    const float Duration = PlayOneShot(SecondaryClip.Get());
    if (Duration > 0.f)
    {
        SecondaryRemaining = Duration;
        ThrowRemaining = 0.f;
        bJumpVisual = false;
    }
}

void AS1DungeonDuoCharacter::ApplySecondaryDamage()
{
    UWorld* World = GetWorld();
    if (!HasAuthority() || IsDuoDead() || !World || !GetController()) return;
    const FVector Origin = GetActorLocation();
    const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
    MulticastSecondaryImpact(Origin - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 12.f), Forward);
    ApplyDuoAreaDamage(SecondaryRange, SecondaryDamage, bAreaAttack);
}

void AS1DungeonDuoCharacter::ApplyPrimaryMeleeDamage()
{
    if (!HasAuthority() || !bMeleePrimary || !CanFinishPrimaryAttack()) return;
    ApplyDuoAreaDamage(PrimaryMeleeRange, PrimaryMeleeDamage, false);
}

void AS1DungeonDuoCharacter::ApplyDuoAreaDamage(float Range, float Damage, bool bFullCircle)
{
    UWorld* World = GetWorld();
    if (!HasAuthority() || IsDuoDead() || !World || !GetController()) return;
    const FVector Origin = GetActorLocation();
    const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(DuoSecondaryAttack), false, this);
    TArray<FOverlapResult> Overlaps;
    World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, Objects,
        FCollisionShape::MakeSphere(Range), QueryParams);
    TSet<AActor*> SeenTargets;
    float Amount = Damage;
    if (const FS1DungeonCharacterStats* Stats = GetCharacterStats()) Amount *= Stats->DamageMultiplier;
    for (const FOverlapResult& Overlap : Overlaps)
    {
        AActor* Target = Overlap.GetActor();
        if (!IsValid(Target) || Target == this || Target->IsA<AS1DungeonCharacter>() || SeenTargets.Contains(Target)) continue;
        // Limit to the Lab dungeon minions or explicitly tagged enemy pawns.
        if (!Target->IsA<AS1DungeonMinion>() && !Target->ActorHasTag(FName(TEXT("Enemy")))) continue;
        if (FVector::DistSquared(Origin, Target->GetActorLocation()) > FMath::Square(static_cast<double>(Range))) continue;
        if (!bFullCircle && FVector::DotProduct(Forward, (Target->GetActorLocation() - Origin).GetSafeNormal2D()) < 0.5) continue;
        FHitResult Obstruction;
        if (World->LineTraceSingleByChannel(Obstruction, Origin, Target->GetActorLocation(), ECC_Visibility, QueryParams)
            && Obstruction.GetActor() != Target) continue;
        SeenTargets.Add(Target);
        UGameplayStatics::ApplyDamage(Target, Amount, GetController(), this, UDamageType::StaticClass());
    }
}

float AS1DungeonDuoCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (!HasAuthority() || IsDuoDead() || DamageAmount <= 0.f) return 0.f;
    // Player projectiles and attacks cannot hurt teammates in this co-op mode.
    if (EventInstigator && EventInstigator->GetPawn() && EventInstigator->GetPawn()->IsA<AS1DungeonCharacter>()) return 0.f;
    const float ActualDamage = FMath::Min(CurrentHealth, DamageAmount);
    CurrentHealth = FMath::Max(0.f, CurrentHealth - ActualDamage);
    ForceNetUpdate();
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(SecondaryDamageTimer);
        HitBlockedUntil = World->GetTimeSeconds() + 0.45;
        PrimaryBlockedUntil = FMath::Max(PrimaryBlockedUntil, HitBlockedUntil);
    }
    if (IsDuoDead()) MulticastDuoDeath();
    else MulticastHitReaction();
    return Super::TakeDamage(ActualDamage, DamageEvent, EventInstigator, DamageCauser);
}

void AS1DungeonDuoCharacter::MulticastHitReaction_Implementation()
{
    if (GetNetMode() == NM_DedicatedServer) return;
    if (!bVisualsInitialized) InitializeVisuals();
    if (IsDuoDead()) return;
    PlayDuoSound(HitSound.Get(), 5);
    const float Duration = PlayOneShot(ResolvedHitClip ? ResolvedHitClip.Get() : FallbackHitClip.Get());
    if (Duration > 0.f)
    {
        HitRemaining = ResolvedHitClip ? Duration : FMath::Min(Duration, 0.45f);
        SecondaryRemaining = 0.f;
        ThrowRemaining = 0.f;
        bJumpVisual = false;
    }
}

void AS1DungeonDuoCharacter::ConfigureCombatAppearance(UStaticMesh* HeldMesh, UAnimSequence* InDeath, UAnimSequence* InDown)
{
    HeldWeapon->SetStaticMesh(HeldMesh);
    DeathClip = InDeath;
    DownClip = InDown;
}

void AS1DungeonDuoCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AS1DungeonDuoCharacter, CurrentHealth);
    DOREPLIFETIME(AS1DungeonDuoCharacter, bDuoGameOver);
}

void AS1DungeonDuoCharacter::OnRep_DuoHealth()
{
    if (CurrentHealth <= 0.f) EnterDuoDeath();
    else if (bDeathVisualStarted) RestoreDuoMovement();
}

void AS1DungeonDuoCharacter::PlayDuoSound(USoundBase* Sound, uint8 FallbackKind)
{
    S1DuoFeedback::Play(this, Sound, FallbackKind, GetHeroAudioFolder());
}

float AS1DungeonDuoCharacter::HealDuo(float Amount)
{
    if (!HasAuthority() || IsDuoDead() || Amount <= 0.f) return 0.f;
    const float Healed = FMath::Max(0.f, FMath::Min(Amount, MaxHealth - CurrentHealth));
    CurrentHealth += Healed;
    if (Healed > 0.f) { ForceNetUpdate(); MulticastHealSound(); }
    return Healed;
}

void AS1DungeonDuoCharacter::MulticastHealSound_Implementation() { PlayDuoSound(HealSound.Get(), 7); }

void AS1DungeonDuoCharacter::MulticastDuoDeath_Implementation() { EnterDuoDeath(); }

void AS1DungeonDuoCharacter::EnterDuoDeath()
{
    if (bDeathVisualStarted) return;
    bDeathVisualStarted = true;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    StopJumping();
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
        if (PC->IsLocalController()) PC->SetIgnoreMoveInput(true);
    if (GetNetMode() == NM_DedicatedServer) return;
    if (!bVisualsInitialized) InitializeVisuals();
    HitRemaining = SecondaryRemaining = ThrowRemaining = 0.f;
    DeathVisualRemaining = PlayOneShot(DeathClip.Get());
    if (DeathVisualRemaining <= 0.f && CanPlayClip(DownClip.Get())) PlayLoop(DownClip.Get());
    PlayDuoSound(DeathSound.Get(), 6);
}

bool AS1DungeonDuoCharacter::TryBeginPrimaryAttack()
{
    if (!HasAuthority() || IsDuoDead() || !GetWorld()) return false;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now < PrimaryBlockedUntil || Now < SecondaryBlockedUntil || Now < HitBlockedUntil) return false;
    PrimaryBlockedUntil = Now + FMath::Max(0.45f, ThrowClip ? ThrowClip->GetPlayLength() : 0.6f);
    return true;
}

bool AS1DungeonDuoCharacter::CanFinishPrimaryAttack() const
{
    return !IsDuoDead() && GetWorld() && GetWorld()->GetTimeSeconds() >= HitBlockedUntil;
}

void AS1DungeonDuoCharacter::Interact_Server_Implementation()
{
    if (!IsDuoDead() && !bDuoGameOver) Super::Interact_Server_Implementation();
}

void AS1DungeonDuoCharacter::MulticastSecondaryImpact_Implementation(FVector Origin, FVector Forward)
{
    if (GetNetMode() == NM_DedicatedServer) return;
    if (AS1DungeonDuoBurstFX* FX = GetWorld()->SpawnActor<AS1DungeonDuoBurstFX>(Origin, Forward.Rotation()))
        FX->StartBurst(bAreaAttack, SecondaryRange);
}

AS1DungeonDuoCharacter* AS1DungeonDuoCharacter::FindDownedAlly() const
{
    if (IsDuoDead() || bDuoGameOver || !GetWorld()) return nullptr;
    AS1DungeonDuoCharacter* Best = nullptr;
    double BestDistance = FMath::Square(250.0);
    for (TActorIterator<AS1DungeonDuoCharacter> It(GetWorld()); It; ++It)
    {
        AS1DungeonDuoCharacter* Ally = *It;
        if (Ally == this || !Ally->IsDuoDead() || Ally->IsDuoGameOver() || !Ally->GetPlayerState()) continue;
        const double Distance = FVector::DistSquared(GetActorLocation(), Ally->GetActorLocation());
        if (Distance > BestDistance) continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(DuoRevive), false, this);
        Query.AddIgnoredActor(Ally);
        if (GetWorld()->LineTraceTestByChannel(GetActorLocation(), Ally->GetActorLocation(), ECC_Visibility, Query)) continue;
        BestDistance = Distance; Best = Ally;
    }
    return Best;
}
bool AS1DungeonDuoCharacter::HasNearbyDownedAlly() const { return FindDownedAlly() != nullptr; }
void AS1DungeonDuoCharacter::RequestRevive() { if (!IsDuoDead() && !bDuoGameOver) ServerReviveAlly(); }
void AS1DungeonDuoCharacter::ServerReviveAlly_Implementation()
{
    if (!HasAuthority() || IsDuoDead() || bDuoGameOver) return;
    if (AS1DungeonDuoCharacter* Ally = FindDownedAlly())
    {
        Ally->CurrentHealth = FMath::Max(1.f, Ally->MaxHealth * 0.5f);
        Ally->ForceNetUpdate();
        Ally->MulticastDuoRevived(Ally->CurrentHealth);
    }
}
void AS1DungeonDuoCharacter::MulticastDuoRevived_Implementation(float RestoredHealth)
{
    CurrentHealth = RestoredHealth;
    RestoreDuoMovement();
    PlayDuoSound(HealSound.Get(), 7);
}
void AS1DungeonDuoCharacter::RestoreDuoMovement()
{
    const bool bWasDown = bDeathVisualStarted;
    bDeathVisualStarted = false;
    DeathVisualRemaining = HitRemaining = SecondaryRemaining = ThrowRemaining = 0.f;
    bJumpVisual = false;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if (const FS1DungeonCharacterStats* Stats = GetCharacterStats()) GetCharacterMovement()->MaxWalkSpeed = Stats->WalkSpeed;
    if (bWasDown)
        if (APlayerController* PC = Cast<APlayerController>(GetController()))
            if (PC->IsLocalController()) PC->SetIgnoreMoveInput(false);
    if (GetWorld())
    {
        const double Now = GetWorld()->GetTimeSeconds();
        PrimaryBlockedUntil = SecondaryBlockedUntil = HitBlockedUntil = NextSecondaryTime = Now + .5;
        GetWorld()->GetTimerManager().ClearTimer(SecondaryDamageTimer);
    }
    if (GetNetMode() != NM_DedicatedServer) UpdateLocomotion();
}
void AS1DungeonDuoCharacter::SetDuoGameOver()
{
    if (HasAuthority()) { bDuoGameOver = true; ForceNetUpdate(); }
}
void AS1DungeonDuoCharacter::ServerRequestRestart_Implementation()
{
    if (!HasAuthority() || !bDuoGameOver || !GetWorld()) return;
    if (AS1DungeonDuoGameMode* Mode = GetWorld()->GetAuthGameMode<AS1DungeonDuoGameMode>()) Mode->RestartDuoSession();
}

FString AS1DungeonDuoCharacter::GetHeroName() const
{
    if (IsA<AS1DungeonDuoMage>()) return TEXT("WIZARD");
    if (IsA<AS1DungeonDuoRogue>()) return TEXT("ROGUE");
    if (IsA<AS1DungeonDuoKnight>()) return TEXT("KNIGHT");
    return TEXT("BARBARIAN");
}
FString AS1DungeonDuoCharacter::GetHeroAudioFolder() const
{
    if (IsA<AS1DungeonDuoMage>()) return TEXT("Wizard");
    if (IsA<AS1DungeonDuoRogue>()) return TEXT("Rogue");
    if (IsA<AS1DungeonDuoKnight>()) return TEXT("Knight");
    return TEXT("Barbarian");
}
void AS1DungeonDuoCharacter::ClientGoldCollected_Implementation()
{
    S1DuoFeedback::Play(this, nullptr, 8, TEXT("Pickups"));
}
