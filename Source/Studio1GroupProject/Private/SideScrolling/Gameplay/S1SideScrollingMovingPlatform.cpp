// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1SideScrollingMovingPlatform.h"
#include "Components/SceneComponent.h"

AS1SideScrollingMovingPlatform::AS1SideScrollingMovingPlatform()
{
	PrimaryActorTick.bCanEverTick = false;

	// create the root comp
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AS1SideScrollingMovingPlatform::Interaction(AActor* Interactor)
{
	// ignore interactions if we're already moving
	if (bMoving)
	{
		return;
	}

	// raise the movement flag
	bMoving = true;

	// pass control to BP for the actual movement
	BP_MoveToTarget();
}

void AS1SideScrollingMovingPlatform::ResetInteraction()
{
	// ignore if this is a one-shot platform
	if (bOneShot)
	{
		return;
	}

	// reset the movement flag
	bMoving = false;
}
