
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "S1DungeonGameMode.generated.h"

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonGameMode : public AGameMode
{
    GENERATED_BODY()

public:
    AS1DungeonGameMode();
    UFUNCTION(BlueprintCallable, Category = "Minions")
    void AlertMinions(class AActor* AlertInstigator, const FVector& Location, float Radius);
};