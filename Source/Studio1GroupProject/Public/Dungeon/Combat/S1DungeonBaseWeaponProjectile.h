
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S1DungeonBaseWeaponProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonBaseWeaponProjectile : public AActor
{
    GENERATED_BODY()

private:

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USphereComponent> SphereCollision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon",
        meta = (AllowPrivateAccess = "true"))
    float Damage = 1.f;

public:

    AS1DungeonBaseWeaponProjectile();
    void SetDamageAmount(float Amount) { Damage = FMath::Max(0.f, Amount); }

    FORCEINLINE USphereComponent* GetSphereCollision() const { return SphereCollision; }
    FORCEINLINE UStaticMeshComponent* GetMesh() const { return Mesh; }
    FORCEINLINE UProjectileMovementComponent* GetProjectileMovement() const { return ProjectileMovement; }

protected:

    virtual void BeginPlay() override;

    UFUNCTION()
    void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
};

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonMageBolt : public AS1DungeonBaseWeaponProjectile
{
    GENERATED_BODY()
public:
    AS1DungeonMageBolt();
};

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonBarbarianAxe : public AS1DungeonBaseWeaponProjectile
{
    GENERATED_BODY()
public:
    AS1DungeonBarbarianAxe();
};

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonRogueDagger : public AS1DungeonBaseWeaponProjectile
{
    GENERATED_BODY()
public:
    AS1DungeonRogueDagger();
};
