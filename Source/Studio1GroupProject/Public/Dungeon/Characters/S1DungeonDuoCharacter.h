#pragma once

#include "CoreMinimal.h"
#include "S1DungeonCharacter.h"
#include "TimerManager.h"
#include "S1DungeonDuoCharacter.generated.h"

class UAnimSequence;
class UAnimationAsset;
class UBlendSpace;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class USkeletalMesh;
class UStaticMeshComponent;
class USoundBase;
class UStaticMesh;

// Native visual layer: no dependency on the old Rogue AnimBP or montages.
UCLASS(Abstract, Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoCharacter : public AS1DungeonCharacter
{
    GENERATED_BODY()
public:
    AS1DungeonDuoCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    void PlayDuoThrow();
    bool UsesMeleePrimary() const { return bMeleePrimary; }
    void ApplyPrimaryMeleeDamage();
    UFUNCTION(Client, Reliable) void ClientGoldCollected();
    FString GetHeroName() const;
    FString GetHeroAudioFolder() const;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UFUNCTION(BlueprintPure, Category="Duo|Health") float GetCurrentHealth() const { return CurrentHealth; }
    UFUNCTION(BlueprintPure, Category="Duo|Health") float GetMaxHealth() const { return MaxHealth; }
    UFUNCTION(BlueprintPure, Category="Duo|Health") bool IsDuoDead() const { return CurrentHealth <= 0.f || bDeathVisualStarted; }
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Duo|Health") float HealDuo(float Amount);
    bool TryBeginPrimaryAttack();
    bool IsDuoGameOver() const { return bDuoGameOver; }
    void SetDuoGameOver();
    UFUNCTION(Server, Reliable) void ServerRequestRestart();
    UFUNCTION(BlueprintPure, Category="Duo|Health") bool HasNearbyDownedAlly() const;
    bool CanFinishPrimaryAttack() const;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

protected:
    virtual void BeginPlay() override;
    virtual void Interact_Server_Implementation() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    void ConfigureVisuals(USkeletalMesh* Model, UAnimSequence* Idle, UAnimSequence* Walk,
        UAnimSequence* Run, UAnimSequence* Throw);

    void ConfigureActionVisuals(UAnimSequence* InJump, UAnimSequence* InSecondary,
        UAnimSequence* InFallbackHit, const TCHAR* InHitPath, bool bInAreaAttack);

    void ConfigureCombatAppearance(UStaticMesh* HeldMesh, UAnimSequence* InDeath, UAnimSequence* InDown);
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Duo|Weapon") TObjectPtr<UStaticMeshComponent> HeldWeapon;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Weapon") FTransform WeaponOffset = FTransform::Identity;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Duo|Health", meta=(ClampMin="1.0")) float MaxHealth = 100.f;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation") TObjectPtr<UAnimSequence> DeathClip;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation") TObjectPtr<UAnimSequence> DownClip;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Audio") TObjectPtr<USoundBase> JumpSound;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Audio") TObjectPtr<USoundBase> PrimarySound;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Audio") TObjectPtr<USoundBase> SecondarySound;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Audio") TObjectPtr<USoundBase> HitSound;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Audio") TObjectPtr<USoundBase> DeathSound;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Audio") TObjectPtr<USoundBase> HealSound;
    // Native defaults use distinct clips for each character.
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation")
    TObjectPtr<UAnimSequence> JumpClip;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation")
    TObjectPtr<UAnimSequence> SecondaryClip;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation")
    TSoftObjectPtr<UAnimSequence> HitReactionAsset;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Combat")
    float SecondaryDamage = 2.f;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Combat")
    float SecondaryRange = 250.f;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Combat")
    float SecondaryCooldown = 1.25f;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Combat")
    float SecondaryWindup = 0.35f;
    bool bMeleePrimary = false;
    float PrimaryMeleeRange = 205.f;
    float PrimaryMeleeDamage = 3.f;
    double HeldWeaponHeightRatio = 0.46;

    // Optional manually assigned override (in a child Blueprint).
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation")
    TObjectPtr<UBlendSpace> LocomotionBlendSpace;

private:
    UPROPERTY(ReplicatedUsing=OnRep_DuoHealth) float CurrentHealth = 100.f;
    UFUNCTION() void OnRep_DuoHealth();
    UPROPERTY(Replicated) bool bDuoGameOver = false;
    UFUNCTION(Server, Reliable) void ServerReviveAlly();
    UFUNCTION(NetMulticast, Reliable) void MulticastDuoRevived(float RestoredHealth);
    UFUNCTION(NetMulticast, Unreliable) void MulticastSecondaryImpact(FVector Origin, FVector Forward);
    void RestoreDuoMovement();
    void RequestRevive();
    AS1DungeonDuoCharacter* FindDownedAlly() const;
    UFUNCTION(NetMulticast, Reliable) void MulticastDuoDeath();
    UFUNCTION(NetMulticast, Unreliable) void MulticastHealSound();
    void EnterDuoDeath();
    void PlayDuoSound(USoundBase* Sound, uint8 FallbackKind);
    bool bDeathVisualStarted = false;
    float DeathVisualRemaining = 0.f;
    double PrimaryBlockedUntil = 0.0;
    double SecondaryBlockedUntil = 0.0;
    double HitBlockedUntil = 0.0;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation", meta=(AllowPrivateAccess="true")) TObjectPtr<UAnimSequence> IdleClip;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation", meta=(AllowPrivateAccess="true")) TObjectPtr<UAnimSequence> WalkClip;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation", meta=(AllowPrivateAccess="true")) TObjectPtr<UAnimSequence> RunClip;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation", meta=(AllowPrivateAccess="true")) TObjectPtr<UAnimSequence> ThrowClip;
    UPROPERTY() TObjectPtr<UInputMappingContext> DuoWeaponContext;
    UPROPERTY(Transient) TObjectPtr<UInputMappingContext> NativeDuoContext;
    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> DuoInputSubsystem;
    UPROPERTY() TObjectPtr<UInputAction> DuoThrowAction;
    UPROPERTY(Transient) TObjectPtr<UInputAction> DuoJumpAction;
    UPROPERTY(Transient) TObjectPtr<UInputAction> DuoSecondaryAction;
    UPROPERTY(Transient) TObjectPtr<UInputAction> DuoReviveAction;
    UPROPERTY() TObjectPtr<UAnimSequence> FallbackHitClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> ResolvedHitClip;
    bool bAreaAttack = false;
    bool bJumpVisual = false;
    float SecondaryRemaining = 0.f;
    float HitRemaining = 0.f;
    double NextSecondaryTime = 0.0;
    FTimerHandle SecondaryDamageTimer;

    void StartDuoJump();
    void EndDuoJump();
    void RequestSecondaryAttack();
    UFUNCTION(Server, Reliable)
    void ServerSecondaryAttack();
    UFUNCTION(NetMulticast, Reliable)
    void MulticastSecondaryAttack();
    UFUNCTION(NetMulticast, Reliable)
    void MulticastHitReaction();
    void ApplySecondaryDamage();
    void ApplyDuoAreaDamage(float Range, float Damage, bool bFullCircle);
    bool CanPlayClip(const UAnimSequence* Clip) const;
    float PlayOneShot(UAnimSequence* Clip);

    FVector IdlePoint = FVector::ZeroVector;
    FVector WalkPoint = FVector::ZeroVector;
    FVector RunPoint = FVector::ZeroVector;
    float ThrowRemaining = 0.f;
    bool bBlendReady = false;
    bool bVisualsInitialized = false;
    bool bRunningVisual = false;
    bool bMovingVisual = false;

    void RequestDuoThrow();
    void InitializeVisuals();
    void FindLocomotionBlendSpace();
    bool ValidateBlendSpace(UBlendSpace* Candidate);
    void UpdateLocomotion();
    void PlayLoop(UAnimationAsset* Asset);
};

UCLASS(Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoMage : public AS1DungeonDuoCharacter
{
    GENERATED_BODY()
public:
    AS1DungeonDuoMage();
};

UCLASS(Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoBarbarian : public AS1DungeonDuoCharacter
{
    GENERATED_BODY()
public:
    AS1DungeonDuoBarbarian();
};

UCLASS(Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoRogue : public AS1DungeonDuoCharacter
{
    GENERATED_BODY()
public:
    AS1DungeonDuoRogue();
};
UCLASS(Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoKnight : public AS1DungeonDuoCharacter
{
    GENERATED_BODY()
public:
    AS1DungeonDuoKnight();
};
