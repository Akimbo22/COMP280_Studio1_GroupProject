// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1EnvQueryContext_Danger.h"
#include "S1CombatEnemy.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
#include "EnvironmentQuery/Items/EnvQueryItemType_Point.h"

void US1EnvQueryContext_Danger::ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	// get the querying enemy
	if (AS1CombatEnemy* QuerierActor = Cast<AS1CombatEnemy>(QueryInstance.Owner.Get()))
	{
		// add the last recorded danger location to the context
		UEnvQueryItemType_Point::SetContextHelper(ContextData, QuerierActor->GetLastDangerLocation());
	}
}