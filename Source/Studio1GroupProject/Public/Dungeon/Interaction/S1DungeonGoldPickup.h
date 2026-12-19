#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S1DungeonGoldPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UStaticMesh;

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonGoldPickup : public AActor
{
    GENERATED_BODY()

public:
    AS1DungeonGoldPickup();

protected:
    virtual void BeginPlay() override;
    bool IsHealthPickup() const;
    UPROPERTY() TObjectPtr<UStaticMesh> DefaultPotionMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> CoinMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USphereComponent> CollisionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
    int32 XpValue = 10;

    // Existing BP_HealthPickup is detected by its class name; this flag also allows custom potion subclasses.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup|Health") bool bHealInsteadOfXp = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup|Health", meta=(ClampMin="0.0")) float HealAmount = 35.f;
    bool bCollected = false;

    UFUNCTION()
    void OnOverlapBegin(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult
    );
};