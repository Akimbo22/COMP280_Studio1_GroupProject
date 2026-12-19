
#include "S1DungeonWeaponProjectileComponent.h"

#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "S1DungeonBaseWeaponProjectile.h"
#include "S1DungeonCharacter.h"
#include "S1DungeonDuoCharacter.h"


US1DungeonWeaponProjectileComponent::US1DungeonWeaponProjectileComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    // Required so the Server RPC on this component works from clients
    SetIsReplicatedByDefault(true);

    ProjectileClass = AS1DungeonBaseWeaponProjectile::StaticClass();
}

void US1DungeonWeaponProjectileComponent::BeginPlay()
{
    Super::BeginPlay();

    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!Character) return;

    APlayerController* PlayerController = Cast<APlayerController>(Character->GetController());

    // Only the locally controlled player needs input set up
    if (!PlayerController || !PlayerController->IsLocalController()) return;

    if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
        ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
    {
        if (WeaponMappingContext)
        {
            Subsystem->AddMappingContext(WeaponMappingContext, 1);
        }
    }

    if (UEnhancedInputComponent* EnhancedInputComponent =
        Cast<UEnhancedInputComponent>(PlayerController->InputComponent))
    {
        if (ThrowAction)
        {
            // "Started" = one dagger per press (Triggered would fire every frame while held)
            EnhancedInputComponent->BindAction(
                ThrowAction, ETriggerEvent::Started, this,
                &US1DungeonWeaponProjectileComponent::Throw);
        }
    }
}

void US1DungeonWeaponProjectileComponent::Throw()
{
    Throw_Server();
}

void US1DungeonWeaponProjectileComponent::Throw_Server_Implementation()
{
    UWorld* World = GetWorld();
    if (!World || !ProjectileClass || !IsValid(GetOwner())) return;
    if (!GetOwner()->HasAuthority()) return;

    // Avoid stacking throw timers while the current animation starts.
    if (World->GetTimerManager().IsTimerActive(ThrowDelayHandle)) return;

    if (AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(GetOwner()))
        if (!Duo->TryBeginPrimaryAttack()) return;

    // Immediate animation; actual dagger appears 0.4 seconds later.
    Throw_Client();

    World->GetTimerManager().SetTimer(
        ThrowDelayHandle,
        this,
        &US1DungeonWeaponProjectileComponent::SpawnDelayedProjectile,
        0.4f,
        false
    );
}

void US1DungeonWeaponProjectileComponent::Throw_Client_Implementation()
{
    if (AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(GetOwner()))
    { Duo->PlayDuoThrow(); return; }
    AS1DungeonCharacter* Character = Cast<AS1DungeonCharacter>(GetOwner());
    if (!Character || !ThrowAnimation) return;

    USkeletalMeshComponent* Mesh = Character->GetMesh();
    if (!Mesh) return;

    if (UAnimInstance* AnimInstance = Mesh->GetAnimInstance())
    {
        AnimInstance->Montage_Play(ThrowAnimation, 1.0f);
    }
}

void US1DungeonWeaponProjectileComponent::SpawnDelayedProjectile()
{
    UWorld* World = GetWorld();
    AS1DungeonCharacter* Character = Cast<AS1DungeonCharacter>(GetOwner());

    if (!World || !ProjectileClass || !IsValid(Character) || !Character->HasAuthority())
    {
        return;
    }

    if (AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(Character))
    {
        if (!Duo->CanFinishPrimaryAttack()) return;
        if (Duo->UsesMeleePrimary()) { Duo->ApplyPrimaryMeleeDamage(); return; }
    }
    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = Character;
    SpawnParams.Instigator = Character; // Preserve Lab 9 damage multiplier.

    World->SpawnActor<AS1DungeonBaseWeaponProjectile>(
        ProjectileClass,
        GetComponentLocation(),
        GetComponentRotation(),
        SpawnParams
    );
}

void US1DungeonWeaponProjectileComponent::SetProjectileClass(
    TSubclassOf<AS1DungeonBaseWeaponProjectile> NewProjectileClass)
{
    ProjectileClass = NewProjectileClass;
}