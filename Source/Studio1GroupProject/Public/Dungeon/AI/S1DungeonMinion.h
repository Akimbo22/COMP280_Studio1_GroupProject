
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "S1DungeonGoldPickup.h"
#include "S1DungeonMinion.generated.h"

class UPawnSensingComponent;
class USphereComponent;
class UDamageType;
class APawn;
class AController;

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonMinion : public ACharacter
{
    GENERATED_BODY()

public:
    AS1DungeonMinion();

    virtual void PostInitializeComponents() override;
    virtual void Tick(float DeltaTime) override;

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
    bool bIsDead = false;
};
