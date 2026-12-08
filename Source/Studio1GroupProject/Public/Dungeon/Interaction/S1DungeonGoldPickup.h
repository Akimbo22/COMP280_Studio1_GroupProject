#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S1DungeonGoldPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonGoldPickup : public AActor
{
    GENERATED_BODY()

public:
    AS1DungeonGoldPickup();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> CoinMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USphereComponent> CollisionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
    int32 XpValue = 10;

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