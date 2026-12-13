#include "S1DungeonGameState.h"
#include "Net/UnrealNetwork.h"

AS1DungeonGameState::AS1DungeonGameState()
{
	bReplicates = true;
}

void AS1DungeonGameState::AddTeamScore(int32 PointsToAdd)
{
	if (HasAuthority())
	{
		TeamScore += PointsToAdd;
	}
}

void AS1DungeonGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AS1DungeonGameState, TeamScore);
}