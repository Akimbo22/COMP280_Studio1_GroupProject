
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "S1DungeonWeaponProjectileComponent.h"
#include "S1DungeonCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class UDataTable;
class UPawnNoiseEmitterComponent;
class US1DungeonWeaponProjectileComponent;

struct FInputActionValue;
struct FS1DungeonCharacterStats;

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AS1DungeonCharacter();

    virtual void Tick(float DeltaTime) override;

    virtual void SetupPlayerInputComponent(
        UInputComponent* PlayerInputComponent
    ) override;

    // =========================================
    // CHARACTER STATISTICS
    // =========================================

    UFUNCTION(BlueprintCallable, Category = "Character Data")
    void UpdateCharacterStats(int32 CharacterLevel);

    FS1DungeonCharacterStats* GetCharacterStats() const
    {
        return CharacterStats;
    }

    // =========================================
    // COMPONENT GETTERS
    // =========================================

    USpringArmComponent* GetCameraBoom() const
    {
        return CameraBoom;
    }

    UCameraComponent* GetFollowCamera() const
    {
        return FollowCamera;
    }

    US1DungeonWeaponProjectileComponent* GetWeapon() const
    {
        return Weapon;
    }

protected:
    virtual void BeginPlay() override;

    // =========================================
    // CAMERA
    // =========================================

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Camera"
    )
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Camera"
    )
    TObjectPtr<UCameraComponent> FollowCamera;

    // =========================================
    // STEALTH AND WEAPON
    // =========================================

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Stealth"
    )
    TObjectPtr<UPawnNoiseEmitterComponent> NoiseEmitter;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Weapon"
    )
    TObjectPtr<US1DungeonWeaponProjectileComponent> Weapon;

    // =========================================
    // DATA TABLE
    // =========================================

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Character Data"
    )
    TObjectPtr<UDataTable> CharacterDataTable;

    // =========================================
    // ENHANCED INPUT
    // =========================================

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input"
    )
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input"
    )
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input"
    )
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input"
    )
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input"
    )
    TObjectPtr<UInputAction> InteractAction;

    // =========================================
    // INPUT HANDLERS
    // =========================================

    void Move(const FInputActionValue& Value);

    void Look(const FInputActionValue& Value);

    void SprintStart(const FInputActionValue& Value);

    void SprintEnd(const FInputActionValue& Value);

    void Interact(const FInputActionValue& Value);

    // =========================================
    // SERVER RPCs
    // =========================================

    UFUNCTION(Server, Reliable)
    void SprintStart_Server();

    virtual void SprintStart_Server_Implementation();

    UFUNCTION(Server, Reliable)
    void SprintEnd_Server();

    virtual void SprintEnd_Server_Implementation();

    // Lab 10: multicast sprint-speed changes to all connected players.
    UFUNCTION(NetMulticast, Reliable)
    void SprintStart_Client();

    virtual void SprintStart_Client_Implementation();

    UFUNCTION(NetMulticast, Reliable)
    void SprintEnd_Client();

    virtual void SprintEnd_Client_Implementation();

    UFUNCTION(Server, Reliable)
    void Interact_Server();

    virtual void Interact_Server_Implementation();

private:
    // =========================================
    // INTERACTION
    // =========================================

    void UpdateInteractableTarget();

    UPROPERTY(Transient)
    TObjectPtr<AActor> InteractableActor = nullptr;

    // =========================================
    // CHARACTER DATA
    // =========================================

    // Non-owning pointer to a DataTable row.
    FS1DungeonCharacterStats* CharacterStats = nullptr;

    // Server-authoritative sprint state.
    bool bIsSprinting = false;
};
