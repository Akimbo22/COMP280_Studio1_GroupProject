// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1AnimNotify_CheckCombo.h"
#include "S1CombatAttacker.h"
#include "Components/SkeletalMeshComponent.h"

void US1AnimNotify_CheckCombo::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	// cast the owner to the attacker interface
	if (IS1CombatAttacker* AttackerInterface = Cast<IS1CombatAttacker>(MeshComp->GetOwner()))
	{
		// tell the actor to check for combo string
		AttackerInterface->CheckCombo();
	}
}

FString US1AnimNotify_CheckCombo::GetNotifyName_Implementation() const
{
	return FString("Check Combo String");
}
