// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "S1Collectible.h"
#include "S1StaminaCollectible.generated.h"

/**
 * 
 */
UCLASS()
class STUDIO1GROUPPROJECT_API AS1StaminaCollectible : public AS1Collectible
{
	GENERATED_BODY()
	
public:
	AS1StaminaCollectible();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina")
	float StaminaAmount;
};
