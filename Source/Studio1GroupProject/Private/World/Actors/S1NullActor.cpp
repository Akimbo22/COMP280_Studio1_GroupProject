// Fill out your copyright notice in the Description page of Project Settings.


#include "S1NullActor.h"

// Sets default values
AS1NullActor::AS1NullActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AS1NullActor::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AS1NullActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

