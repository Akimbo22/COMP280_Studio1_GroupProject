// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1AnimNotify_CheckChargedAttack.h"
#include "S1CombatAttacker.h"
#include "Components/SkeletalMeshComponent.h"

void US1AnimNotify_CheckChargedAttack::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	// cast the owner to the attacker interface
	if (IS1CombatAttacker* AttackerInterface = Cast<IS1CombatAttacker>(MeshComp->GetOwner()))
	{
		// tell the actor to check for a charged attack loop
		AttackerInterface->CheckChargedAttack();
	}
}

FString US1AnimNotify_CheckChargedAttack::GetNotifyName_Implementation() const
{
	return FString("Check Charged Attack");
}
