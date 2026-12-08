#pragma once

#include "CoreMinimal.h"
#include "S1DungeonCharacter.h"
#include "S1DungeonDuoCharacter.generated.h"

class UAnimSequence;
class UAnimationAsset;
class UBlendSpace;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class USkeletalMesh;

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

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    void ConfigureVisuals(USkeletalMesh* Model, UAnimSequence* Idle, UAnimSequence* Walk,
        UAnimSequence* Run, UAnimSequence* Throw);

    // Optional manually assigned override (in a child Blueprint). Otherwise discover a compatible BS.
    UPROPERTY(EditDefaultsOnly, Category="Duo|Animation")
    TObjectPtr<UBlendSpace> LocomotionBlendSpace;

private:
    UPROPERTY() TObjectPtr<UAnimSequence> IdleClip;
    UPROPERTY() TObjectPtr<UAnimSequence> WalkClip;
    UPROPERTY() TObjectPtr<UAnimSequence> RunClip;
    UPROPERTY() TObjectPtr<UAnimSequence> ThrowClip;
    UPROPERTY() TObjectPtr<UInputMappingContext> DuoWeaponContext;
    UPROPERTY(Transient) TObjectPtr<UInputMappingContext> NativeDuoContext;
    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> DuoInputSubsystem;
    UPROPERTY() TObjectPtr<UInputAction> DuoThrowAction;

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
