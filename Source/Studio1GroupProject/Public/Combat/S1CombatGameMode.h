// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "S1CombatGameMode.generated.h"

/**
 *  Simple GameMode for a third person combat game
 */
UCLASS(abstract)
class AS1CombatGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:

	AS1CombatGameMode();
};
