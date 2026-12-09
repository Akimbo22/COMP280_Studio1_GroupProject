// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EnvironmentQuery/EnvQueryContext.h"
#include "S1EnvQueryContext_Danger.generated.h"

/**
 *  US1EnvQueryContext_Danger
 *  Returns the enemy character's last known danger location
 */
UCLASS()
class STUDIO1GROUPPROJECT_API US1EnvQueryContext_Danger : public UEnvQueryContext
{
	GENERATED_BODY()
	
public:

	/** Provides the context locations or actors for this EnvQuery */
	virtual void ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;

};
