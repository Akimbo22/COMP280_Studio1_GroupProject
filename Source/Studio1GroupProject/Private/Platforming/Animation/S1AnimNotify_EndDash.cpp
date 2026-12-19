// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1AnimNotify_EndDash.h"
#include "S1PlatformingCharacter.h"
#include "Components/SkeletalMeshComponent.h"

void US1AnimNotify_EndDash::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	// cast the owner to the attacker interface
	if (AS1PlatformingCharacter* PlatformingCharacter = Cast<AS1PlatformingCharacter>(MeshComp->GetOwner()))
	{
		// tell the actor to end the dash
		PlatformingCharacter->EndDash();
	}
}

FString US1AnimNotify_EndDash::GetNotifyName_Implementation() const
{
	return FString("End Dash");
}
