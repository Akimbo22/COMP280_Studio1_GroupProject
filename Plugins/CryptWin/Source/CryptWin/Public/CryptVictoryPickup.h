#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CryptVictoryPickup.generated.h"

class UStaticMeshComponent;
class UCryptWinTriggerComponent;

/** Ready-to-place victory item. Choose a Static Mesh in the Details panel. */
UCLASS(Blueprintable, meta=(DisplayName="Crypt Victory Pickup"))
class CRYPTWIN_API ACryptVictoryPickup : public AActor
{
    GENERATED_BODY()

public:
    ACryptVictoryPickup();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Game Win")
    TObjectPtr<UStaticMeshComponent> GobletMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Game Win")
    TObjectPtr<UCryptWinTriggerComponent> WinTrigger;
};
