// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1AnimNotify_DoAttackTrace.h"
#include "S1CombatAttacker.h"
#include "Components/SkeletalMeshComponent.h"

void US1AnimNotify_DoAttackTrace::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	// cast the owner to the attacker interface
	if (IS1CombatAttacker* AttackerInterface = Cast<IS1CombatAttacker>(MeshComp->GetOwner()))
	{
		AttackerInterface->DoAttackTrace(AttackBoneName);
	}
}

FString US1AnimNotify_DoAttackTrace::GetNotifyName_Implementation() const
{
	return FString("Do Attack Trace");
}