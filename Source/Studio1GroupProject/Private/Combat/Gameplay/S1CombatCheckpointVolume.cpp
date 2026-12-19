// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1CombatCheckpointVolume.h"
#include "S1CombatCharacter.h"
#include "S1CombatPlayerController.h"

AS1CombatCheckpointVolume::AS1CombatCheckpointVolume()
{
	// create the box volume
	RootComponent = Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	check(Box);

	// set the box's extent
	Box->SetBoxExtent(FVector(500.0f, 500.0f, 500.0f));

	// set the default collision profile to overlap all dynamic
	Box->SetCollisionProfileName(FName("OverlapAllDynamic"));

	// bind the begin overlap 
	Box->OnComponentBeginOverlap.AddDynamic(this, &AS1CombatCheckpointVolume::OnOverlap);
}

void AS1CombatCheckpointVolume::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// ensure we use this only once
	if (bCheckpointUsed)
	{
		return;
	}
		
	// has the player entered this volume?
	AS1CombatCharacter* PlayerCharacter = Cast<AS1CombatCharacter>(OtherActor);

	if (PlayerCharacter)
	{
		if (AS1CombatPlayerController* PC = Cast<AS1CombatPlayerController>(PlayerCharacter->GetController()))
		{
			// raise the checkpoint used flag
			bCheckpointUsed = true;

			// update the player's respawn checkpoint
			PC->SetRespawnTransform(PlayerCharacter->GetActorTransform());
		}

	}
}
