
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "S1DungeonGoldPickup.h"
#include "TimerManager.h"
#include "S1DungeonMinion.generated.h"

class UPawnSensingComponent;
class USphereComponent;
class UDamageType;
class APawn;
class AController;
class UAnimSequence;
class UStaticMeshComponent;
class UStaticMesh;
class USoundBase;
class AS1DungeonDuoCharacter;

UENUM(BlueprintType)
enum class ES1MinionCombatStyle : uint8 { Automatic, Melee, Ranged, Miniboss };

USTRUCT()
struct FS1MinionVisualSet
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UAnimSequence> Idle;
    UPROPERTY() TObjectPtr<UAnimSequence> Walk;
    UPROPERTY() TObjectPtr<UAnimSequence> Run;
    UPROPERTY() TObjectPtr<UAnimSequence> Attack;
    UPROPERTY() TObjectPtr<UAnimSequence> Heavy;
    UPROPERTY() TObjectPtr<UAnimSequence> Shoot;
    UPROPERTY() TObjectPtr<UAnimSequence> Hit;
    UPROPERTY() TObjectPtr<UAnimSequence> Death;
    UPROPERTY() TObjectPtr<UAnimSequence> Down;
};

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonMinion : public ACharacter
{
    GENERATED_BODY()

public:
    AS1DungeonMinion();

    virtual void PostInitializeComponents() override;
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Minion Combat") ES1MinionCombatStyle CombatStyle = ES1MinionCombatStyle::Automatic;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Minion Combat", meta=(ClampMin="0.0")) float MeleeDamage = 12.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Minion Combat", meta=(ClampMin="0.0")) float RangedDamage = 10.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Minion Combat", meta=(ClampMin="0.0")) float HeavyDamage = 24.f;
    UPROPERTY(EditAnywhere, Category="Minion Combat", meta=(ClampMin="50.0")) float MeleeRange = 220.f;
    UPROPERTY(EditAnywhere, Category="Minion Combat", meta=(ClampMin="100.0")) float RangedRange = 1400.f;
    UPROPERTY(EditAnywhere, Category="Minion Combat", meta=(ClampMin="50.0")) float HeavyRange = 300.f;
    UPROPERTY(EditAnywhere, Category="Minion Combat", meta=(ClampMin="0.2")) float AttackCooldown = 1.5f;
    UPROPERTY(EditAnywhere, Category="Minion Combat") FTransform HeldWeaponOffset = FTransform::Identity;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Minion Combat") TObjectPtr<UStaticMeshComponent> HeldEnemyWeapon;
    UPROPERTY(EditAnywhere, Category="Minion Animation") TObjectPtr<UAnimSequence> HitOverride;
    UPROPERTY(EditAnywhere, Category="Minion Animation") TObjectPtr<UAnimSequence> DeathOverride;
    UPROPERTY(EditAnywhere, Category="Minion Audio") TObjectPtr<USoundBase> AttackSound;
    UPROPERTY(EditAnywhere, Category="Minion Audio") TObjectPtr<USoundBase> RangedSound;
    UPROPERTY(EditAnywhere, Category="Minion Audio") TObjectPtr<USoundBase> HeavySound;
    UPROPERTY(EditAnywhere, Category="Minion Audio") TObjectPtr<USoundBase> HitSound;
    UPROPERTY(EditAnywhere, Category="Minion Audio") TObjectPtr<USoundBase> DeathSound;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion AI")
    float PatrolSpeed = 150.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion AI")
    float ChaseSpeed = 350.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion AI")
    float PatrolRadius = 50000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minion AI")
    float AlertRadius = 6000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health")
    float Health = 5.0f;

    // Existing GoldPickup class from this project
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup")
    TSubclassOf<AS1DungeonGoldPickup> SpawnedPickup;

    UFUNCTION(BlueprintCallable, Category = "Minion AI")
    void SetNextPatrolLocation();

    UFUNCTION(BlueprintCallable, Category = "Minion AI")
    void Chase(APawn* Pawn);

    UFUNCTION(BlueprintCallable, Category = "Minion AI")
    void GoToLocation(const FVector& Location);

    UPawnSensingComponent* GetPawnSense() const
    {
        return PawnSense;
    }

    USphereComponent* GetCollision() const
    {
        return Collision;
    }

    UFUNCTION()
    void OnPawnDetected(APawn* Pawn);

    UFUNCTION()
    void OnBeginOverlap(
        AActor* OverlappedActor,
        AActor* OtherActor
    );

    UFUNCTION()
    void OnHearNoise(
        APawn* PawnInstigator,
        const FVector& Location,
        float Volume
    );

    UFUNCTION()
    void OnDamage(
        AActor* DamagedActor,
        float Damage,
        const UDamageType* DamageType,
        AController* InstigatedBy,
        AActor* DamageCauser
    );

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Minion Perception",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UPawnSensingComponent> PawnSense;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Minion Perception",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<USphereComponent> Collision;

    FVector PatrolLocation = FVector::ZeroVector;

    bool bIsChasing = false;
    bool bIsInvestigating = false;
    UPROPERTY(Replicated) bool bIsDead = false;
    UPROPERTY() FS1MinionVisualSet MinionSet;
    UPROPERTY() FS1MinionVisualSet MageSet;
    UPROPERTY() FS1MinionVisualSet ArcherSet;
    UPROPERTY() FS1MinionVisualSet WarriorSet;
    UPROPERTY(Transient) FS1MinionVisualSet ActiveSet;
    UPROPERTY() TObjectPtr<UStaticMesh> SwordAsset;
    UPROPERTY() TObjectPtr<UStaticMesh> StaffAsset;
    UPROPERTY() TObjectPtr<UStaticMesh> AxeAsset;
    ES1MinionCombatStyle ResolvedStyle = ES1MinionCombatStyle::Melee;
    TWeakObjectPtr<AS1DungeonDuoCharacter> CombatTarget;
    TWeakObjectPtr<AS1DungeonDuoCharacter> PendingTarget;
    FTimerHandle AttackTimer;
    double NextAttackAt = 0.0;
    double AttackRecoveryUntil = 0.0;
    double NextDecisionAt = 0.0;
    float VisualLock = 0.f;
    bool bPlayedDeath = false;
    bool bHeavyNext = false;
    bool bChasingDuo = false;
    uint8 PendingAttack = 0;
    void InitializeCombatVisuals();
    void UpdateCombatVisuals(float DeltaTime);
    bool PlayMinionClip(UAnimSequence* Clip, bool bLoop);
    void PlayMinionSound(USoundBase* Sound, uint8 FallbackKind);
    void UpdateCombatAI();
    void StartCombatAttack(AS1DungeonDuoCharacter* Target, uint8 AttackKind);
    void ResolveCombatAttack();
    UFUNCTION(NetMulticast, Reliable) void MulticastCombatAttack(uint8 AttackKind);
    UFUNCTION(NetMulticast, Reliable) void MulticastMinionHit();
    UFUNCTION(NetMulticast, Reliable) void MulticastMinionDeath();
};
