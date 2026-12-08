
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "TimerManager.h"
#include "S1DungeonWeaponProjectileComponent.generated.h"

class AS1DungeonBaseWeaponProjectile;
class UInputMappingContext;
class UInputAction;
class UAnimMontage;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class STUDIO1GROUPPROJECT_API US1DungeonWeaponProjectileComponent : public USceneComponent
{
    GENERATED_BODY()

private:

    // Projectile that gets spawned (can be swapped for a subclass)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile",
        meta = (AllowPrivateAccess = "true"))
    TSubclassOf<AS1DungeonBaseWeaponProjectile> ProjectileClass;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputMappingContext> WeaponMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> ThrowAction;

    // Assign AM_Throw on BP_Character's Weapon component.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UAnimMontage> ThrowAnimation;

    // Timer uses a UObject-bound method, never a dangling lambda capture.
    FTimerHandle ThrowDelayHandle;
    void SpawnDelayedProjectile();

public:

    US1DungeonWeaponProjectileComponent();

    // Duo character input delegates to the existing authoritative projectile path.
    void RequestDuoThrow() { Throw(); }

    // Lets a weapon pickup change the thrown projectile
    UFUNCTION(BlueprintCallable, Category = "Projectile")
    void SetProjectileClass(TSubclassOf<AS1DungeonBaseWeaponProjectile> NewProjectileClass);

protected:

    virtual void BeginPlay() override;

    // Called on the local client when the throw input fires
    void Throw();

    // Spawns the projectile on the server
    UFUNCTION(Server, Reliable)
    void Throw_Server();

    virtual void Throw_Server_Implementation();

    // Lab 10: play the throw montage on all currently connected clients.
    UFUNCTION(NetMulticast, Unreliable)
    void Throw_Client();

    virtual void Throw_Client_Implementation();
};