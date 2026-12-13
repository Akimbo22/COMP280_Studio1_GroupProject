#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "S1DungeonGameState.generated.h"

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonGameState : public AGameState
{
	GENERATED_BODY()

public:
	AS1DungeonGameState();

	UPROPERTY(Replicated, BlueprintReadWrite, Category = "Score")
	int32 TeamScore = 0;

	UFUNCTION(BlueprintCallable, Category = "Score")
	void AddTeamScore(int32 PointsToAdd);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};