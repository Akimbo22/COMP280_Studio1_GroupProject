#include "S1DungeonDuoCharacter.h"
#include "S1DungeonCharacterStats.h"
#include "S1DungeonWeaponProjectileComponent.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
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
#include "Modules/ModuleManager.h"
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
    static ConstructorHelpers::FObjectFinder<UInputAction> Move(TEXT("/Game/Input/IA_Move"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Look(TEXT("/Game/Input/IA_Look"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Sprint(TEXT("/Game/Input/IA_Sprint"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Interact(TEXT("/Game/Input/IA_Interact"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Throw(TEXT("/Game/Input/IA_Throw"));
    CharacterDataTable = Stats.Object;
    DefaultMappingContext = DefaultIMC.Object;
    MoveAction = Move.Object;
    LookAction = Look.Object;
    SprintAction = Sprint.Object;
    InteractAction = Interact.Object;
    DuoWeaponContext = WeaponsIMC.Object;
    DuoThrowAction = Throw.Object;

    // Original third-person camera, with an explicit active follow camera.
    GetCameraBoom()->TargetArmLength = 800.f;
    GetCameraBoom()->bUsePawnControlRotation = true;
    GetFollowCamera()->bUsePawnControlRotation = false;
    GetFollowCamera()->SetAutoActivate(true);
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    GetMesh()->GlobalAnimRateScale = 1.f;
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
}

AS1DungeonDuoBarbarian::AS1DungeonDuoBarbarian()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/KayKit/Characters/barbarian"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Run"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Throw(TEXT("/Game/KayKit/Characters/BarbarianAnimations/barbarian_Throw"));
    ConfigureVisuals(Model.Object, Idle.Object, Walk.Object, Run.Object, Throw.Object);
}

void AS1DungeonDuoCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_DedicatedServer) InitializeVisuals();
}

void AS1DungeonDuoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    // Possession-safe: BeginPlay may happen before the Controller is assigned.
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (PC->IsLocalController() && PC->GetLocalPlayer())
        {
            if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            {
                if (DefaultMappingContext) Subsystem->AddMappingContext(DefaultMappingContext, 0);
                if (DuoWeaponContext) Subsystem->AddMappingContext(DuoWeaponContext, 1);
            }
            GetFollowCamera()->Activate(true);
        }
    }
    if (auto* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (DuoThrowAction)
            Enhanced->BindAction(DuoThrowAction, ETriggerEvent::Started, this, &AS1DungeonDuoCharacter::RequestDuoThrow);
    }
}

void AS1DungeonDuoCharacter::RequestDuoThrow()
{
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
    // PIE: look for the existing Mage/Barbarian Blend Spaces the user made.
    // No asset is edited; a missing or invalid BS simply falls back to direct sequences.
    FAssetRegistryModule& Module = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    TArray<FAssetData> Assets;
    Module.Get().GetAssetsByClass(UBlendSpace::StaticClass()->GetClassPathName(), Assets, true);
    Assets.Sort([](const FAssetData& A, const FAssetData& B)
    { return A.GetSoftObjectPath().ToString() < B.GetSoftObjectPath().ToString(); });
    for (const FAssetData& Data : Assets)
    {
        if (!Data.PackageName.ToString().StartsWith(TEXT("/Game/"))) continue;
        if (UBlendSpace* Candidate = Cast<UBlendSpace>(Data.GetAsset()))
        {
            if (ValidateBlendSpace(Candidate))
            {
                LocomotionBlendSpace = Candidate;
                bBlendReady = true;
                UE_LOG(LogTemp, Display, TEXT("[Duo] %s using blend space %s"), *GetName(), *Candidate->GetPathName());
                return;
            }
        }
    }
    UE_LOG(LogTemp, Display, TEXT("[Duo] %s using direct idle/walk/run clips (no valid matching blend space found)"), *GetName());
}

void AS1DungeonDuoCharacter::InitializeVisuals()
{
    if (bVisualsInitialized) return;
    bVisualsInitialized = true;
    USkeletalMeshComponent* Mesh = GetMesh();
    if (!Mesh || !Mesh->GetSkeletalMeshAsset()) return;
    Mesh->SetComponentTickEnabled(true);
    Mesh->GlobalAnimRateScale = 1.f;
    Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    const auto* Skeleton = Mesh->GetSkeletalMeshAsset()->GetSkeleton();
    auto Verify = [this, Skeleton](UAnimSequence* Clip, const TCHAR* Label)
    {
        if (!Clip || Clip->GetSkeleton() != Skeleton)
            UE_LOG(LogTemp, Error, TEXT("[Duo] %s missing or mismatched %s clip"), *GetName(), Label);
    };
    Verify(IdleClip, TEXT("idle")); Verify(WalkClip, TEXT("walk"));
    Verify(RunClip, TEXT("run")); Verify(ThrowClip, TEXT("throw"));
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
    Super::Tick(DeltaSeconds);
    // No authority/local-control restriction here: every rendered pawn evaluates its own velocity.
    if (GetNetMode() == NM_DedicatedServer) return;
    if (!bVisualsInitialized) InitializeVisuals();
    if (ThrowRemaining > 0.f)
    {
        ThrowRemaining = FMath::Max(0.f, ThrowRemaining - DeltaSeconds);
        if (ThrowRemaining > 0.f) return;
    }
    UpdateLocomotion();
}

void AS1DungeonDuoCharacter::PlayDuoThrow()
{
    if (GetNetMode() == NM_DedicatedServer) return;
    if (!bVisualsInitialized) InitializeVisuals();
    const auto* Model = GetMesh()->GetSkeletalMeshAsset();
    if (!ThrowClip || !Model || ThrowClip->GetSkeleton() != Model->GetSkeleton()) return;
    GetMesh()->PlayAnimation(ThrowClip, false);
    ThrowRemaining = FMath::Max(0.05f, ThrowClip->GetPlayLength());
    UE_LOG(LogTemp, Verbose, TEXT("[Duo] %s throwing via %s"), *GetName(), *ThrowClip->GetName());
}
