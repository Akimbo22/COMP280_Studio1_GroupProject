

#include "S1DungeonCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PawnNoiseEmitterComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Math/RotationMatrix.h"
#include "UObject/ConstructorHelpers.h"

#include "S1DungeonCharacterStats.h"
#include "S1DungeonInteractable.h"
#include "S1DungeonWeaponProjectileComponent.h"

// =========================================
// CONSTRUCTOR
// =========================================

AS1DungeonCharacter::AS1DungeonCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    // Required for server RPCs in a network game.
    bReplicates = true;

    // =====================================
    // CAMERA BOOM
    // =====================================

    CameraBoom =
        CreateDefaultSubobject<USpringArmComponent>(
            TEXT("CameraBoom")
        );

    CameraBoom->SetupAttachment(GetRootComponent());

    CameraBoom->TargetArmLength = 800.0f;

    CameraBoom->bUsePawnControlRotation = true;

    // =====================================
    // FOLLOW CAMERA
    // =====================================

    FollowCamera =
        CreateDefaultSubobject<UCameraComponent>(
            TEXT("FollowCamera")
        );

    FollowCamera->SetupAttachment(
        CameraBoom,
        USpringArmComponent::SocketName
    );

    FollowCamera->bUsePawnControlRotation = false;

    // =====================================
    // NOISE EMITTER
    // =====================================

    NoiseEmitter =
        CreateDefaultSubobject<UPawnNoiseEmitterComponent>(
            TEXT("NoiseEmitter")
        );

    NoiseEmitter->NoiseLifetime = 0.01f;

    // =====================================
    // WEAPON COMPONENT
    // =====================================

    Weapon =
        CreateDefaultSubobject<US1DungeonWeaponProjectileComponent>(
            TEXT("Weapon")
        );

    // Requires this component to derive
    // from USceneComponent.
    Weapon->SetupAttachment(GetRootComponent());

    Weapon->SetRelativeLocation(
        FVector(120.0f, 70.0f, 0.0f)
    );

    // Lab 10: multicast throw animations on the replicated component.
    Weapon->SetIsReplicated(true);

    // =====================================
    // CHARACTER ROTATION
    // =====================================

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    // =====================================
    // CAPSULE
    // =====================================

    GetCapsuleComponent()->InitCapsuleSize(
        60.0f,
        96.0f
    );

    // =====================================
    // CHARACTER MESH
    // =====================================

    GetMesh()->SetRelativeLocation(
        FVector(0.0f, 0.0f, -91.0f)
    );

    static ConstructorHelpers::FObjectFinder<USkeletalMesh>
        RogueMesh(
            TEXT("/Game/KayKit/Characters/rogue")
        );

    if (RogueMesh.Succeeded())
    {
        GetMesh()->SetSkeletalMesh(RogueMesh.Object);
    }

    // =====================================
    // MOVEMENT
    // =====================================

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    Movement->bOrientRotationToMovement = true;

    Movement->RotationRate =
        FRotator(0.0f, 500.0f, 0.0f);

    Movement->MaxWalkSpeed = 500.0f;

    Movement->MinAnalogWalkSpeed = 20.0f;

    Movement->BrakingDecelerationWalking = 2000.0f;
}

// =========================================
// BEGIN PLAY
// =========================================

void AS1DungeonCharacter::BeginPlay()
{
    Super::BeginPlay();

    // Start at level 1.
    UpdateCharacterStats(1);

    UE_LOG(LogTemp, Log,
        TEXT("[DungeonInput] BeginPlay: Pawn=%s WalkSpeed=%.1f Controller=%s"),
        *GetName(), GetCharacterMovement()->MaxWalkSpeed,
        *GetNameSafe(GetController()));

}

// =========================================
// TICK
// =========================================

void AS1DungeonCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Only server controls interaction and AI noise.
    if (!HasAuthority())
    {
        return;
    }

    UpdateInteractableTarget();

    // =====================================
    // SPRINT NOISE
    // =====================================

    if (bIsSprinting && NoiseEmitter)
    {
        float Loudness = 1.0f;

        if (const FS1DungeonCharacterStats* Stats =
            GetCharacterStats())
        {
            if (Stats->StealthMultiplier > 0.0f)
            {
                Loudness /= Stats->StealthMultiplier;
            }
        }

        NoiseEmitter->MakeNoise(
            this,
            Loudness,
            GetActorLocation()
        );
    }
}

// =========================================
// SERVER INTERACTION TRACE
// =========================================

void AS1DungeonCharacter::UpdateInteractableTarget()
{
    InteractableActor = nullptr;

    if (!GetWorld())
    {
        return;
    }

    const FVector Forward =
        GetActorForwardVector();

    const FVector Start =
        GetActorLocation() + Forward * 150.0f;

    const FVector End =
        Start + Forward * 500.0f;

    FHitResult Hit;

    TArray<AActor*> IgnoredActors;
    IgnoredActors.Add(this);

    const bool bHit =
        UKismetSystemLibrary::SphereTraceSingle(
            this,
            Start,
            End,
            50.0f,
            UEngineTypes::ConvertToTraceType(
                ECC_WorldStatic
            ),
            false,
            IgnoredActors,
            EDrawDebugTrace::None,
            Hit,
            true
        );

    AActor* HitActor =
        bHit ? Hit.GetActor() : nullptr;

    if (IsValid(HitActor) &&
        HitActor->GetClass()->ImplementsInterface(
            US1DungeonInteractable::StaticClass()
        ))
    {
        InteractableActor = HitActor;
    }
}

// =========================================
// SETUP PLAYER INPUT
// =========================================

void AS1DungeonCharacter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(
        PlayerInputComponent
    );

    UEnhancedInputComponent* Enhanced =
        Cast<UEnhancedInputComponent>(
            PlayerInputComponent
        );

    if (!Enhanced)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Enhanced Input component missing on %s"),
            *GetName()
        );

        return;
    }

    // Register the Lab mapping when the local player actually initializes
    // this pawn's input, rather than relying on BeginPlay possession order.
    APlayerController* PC = Cast<APlayerController>(GetController());
    ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;
    UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer
        ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer)
        : nullptr;

    if (Subsystem && DefaultMappingContext)
    {
        // Do not clear other contexts: the weapon component and UI may own them.
        Subsystem->AddMappingContext(DefaultMappingContext, 0);
        UE_LOG(LogTemp, Log,
            TEXT("[DungeonInput] Registered context=%s Move=%s Look=%s Sprint=%s Interact=%s"),
            *GetPathNameSafe(DefaultMappingContext.Get()),
            *GetPathNameSafe(MoveAction.Get()),
            *GetPathNameSafe(LookAction.Get()),
            *GetPathNameSafe(SprintAction.Get()),
            *GetPathNameSafe(InteractAction.Get()));
        if (!MoveAction || !LookAction)
        {
            UE_LOG(LogTemp, Warning,
                TEXT("[DungeonInput] MoveAction or LookAction missing on %s"), *GetName());
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[DungeonInput] Cannot register mapping: Controller=%s LocalPlayer=%s Context=%s"),
            *GetNameSafe(PC), *GetNameSafe(LocalPlayer),
            *GetPathNameSafe(DefaultMappingContext.Get()));
    }

    // Movement
    if (MoveAction)
    {
        Enhanced->BindAction(
            MoveAction,
            ETriggerEvent::Triggered,
            this,
            &AS1DungeonCharacter::Move
        );
    }

    // Camera
    if (LookAction)
    {
        Enhanced->BindAction(
            LookAction,
            ETriggerEvent::Triggered,
            this,
            &AS1DungeonCharacter::Look
        );
    }

    // Interaction
    if (InteractAction)
    {
        Enhanced->BindAction(
            InteractAction,
            ETriggerEvent::Started,
            this,
            &AS1DungeonCharacter::Interact
        );
    }

    // Sprint
    if (SprintAction)
    {
        Enhanced->BindAction(
            SprintAction,
            ETriggerEvent::Started,
            this,
            &AS1DungeonCharacter::SprintStart
        );

        Enhanced->BindAction(
            SprintAction,
            ETriggerEvent::Completed,
            this,
            &AS1DungeonCharacter::SprintEnd
        );

        Enhanced->BindAction(
            SprintAction,
            ETriggerEvent::Canceled,
            this,
            &AS1DungeonCharacter::SprintEnd
        );
    }
}

// =========================================
// MOVEMENT
// =========================================

void AS1DungeonCharacter::Move(
    const FInputActionValue& Value)
{
    const FVector2D Axis =
        Value.Get<FVector2D>();

    if (!Controller)
    {
        return;
    }

    const FRotator YawOnly(
        0.0f,
        Controller->GetControlRotation().Yaw,
        0.0f
    );

    const FVector Forward =
        FRotationMatrix(YawOnly).GetUnitAxis(
            EAxis::X
        );

    const FVector Right =
        FRotationMatrix(YawOnly).GetUnitAxis(
            EAxis::Y
        );

    AddMovementInput(Forward, Axis.Y);

    AddMovementInput(Right, Axis.X);
}

// =========================================
// CAMERA LOOK
// =========================================

void AS1DungeonCharacter::Look(
    const FInputActionValue& Value)
{
    const FVector2D Axis =
        Value.Get<FVector2D>();

    if (Controller)
    {
        AddControllerYawInput(Axis.X);

        AddControllerPitchInput(Axis.Y);
    }
}

// =========================================
// SPRINT INPUT
// =========================================

void AS1DungeonCharacter::SprintStart(
    const FInputActionValue& Value)
{
    SprintStart_Server();
}

void AS1DungeonCharacter::SprintEnd(
    const FInputActionValue& Value)
{
    SprintEnd_Server();
}

// =========================================
// SERVER SPRINT IMPLEMENTATIONS
// =========================================

void AS1DungeonCharacter::SprintStart_Server_Implementation()
{
    // Keep the authority-side flag: Lab 9 uses it for sprinting noise.
    bIsSprinting = true;
    SprintStart_Client();
}

void AS1DungeonCharacter::SprintEnd_Server_Implementation()
{
    bIsSprinting = false;
    SprintEnd_Client();
}

void AS1DungeonCharacter::SprintStart_Client_Implementation()
{
    // Called by the server on every currently connected copy.
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed =
            CharacterStats ? CharacterStats->SprintSpeed : 3000.0f;
    }
}

void AS1DungeonCharacter::SprintEnd_Client_Implementation()
{
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed =
            CharacterStats ? CharacterStats->WalkSpeed : 500.0f;
    }
}

// =========================================
// INTERACTION INPUT
// =========================================

void AS1DungeonCharacter::Interact(
    const FInputActionValue& Value)
{
    Interact_Server();
}

// =========================================
// SERVER INTERACTION
// =========================================

void AS1DungeonCharacter::Interact_Server_Implementation()
{
    if (IsValid(InteractableActor) &&
        InteractableActor->GetClass()->ImplementsInterface(
            US1DungeonInteractable::StaticClass()
        ))
    {
        // Requires the existing interface function:
        // Interact(AS1DungeonCharacter*)
        IS1DungeonInteractable::Execute_Interact(
            InteractableActor.Get(),
            this
        );
    }
}

// =========================================
// CHARACTER STATISTICS
// =========================================

void AS1DungeonCharacter::UpdateCharacterStats(
    int32 CharacterLevel)
{
    // Validate level.
    if (CharacterLevel < 1)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Invalid level %d."),
            CharacterLevel
        );

        return;
    }

    // Validate DataTable.
    if (!CharacterDataTable)
    {
        CharacterStats = nullptr;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("CharacterDataTable not assigned on %s."),
            *GetName()
        );

        return;
    }

    // Validate row structure.
    if (CharacterDataTable->GetRowStruct() !=
        FS1DungeonCharacterStats::StaticStruct())
    {
        CharacterStats = nullptr;

        UE_LOG(
            LogTemp,
            Error,
            TEXT("Incorrect DataTable row structure.")
        );

        return;
    }

    // Expected names: Level1, Level2, Level3...
    const FName RowName(
        *FString::Printf(
            TEXT("Level%d"),
            CharacterLevel
        )
    );

    FS1DungeonCharacterStats* Found =
        CharacterDataTable->FindRow<FS1DungeonCharacterStats>(
            RowName,
            TEXT("UpdateCharacterStats"),
            false
        );

    if (!Found)
    {
        CharacterStats = nullptr;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Missing DataTable row: %s"),
            *RowName.ToString()
        );

        return;
    }

    CharacterStats = Found;

    // Keep the current movement state.
    GetCharacterMovement()->MaxWalkSpeed =
        bIsSprinting
        ? Found->SprintSpeed
        : Found->WalkSpeed;

    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "Stats Level %d: Walk %.1f Sprint %.1f"
        ),
        CharacterLevel,
        Found->WalkSpeed,
        Found->SprintSpeed
    );
}
