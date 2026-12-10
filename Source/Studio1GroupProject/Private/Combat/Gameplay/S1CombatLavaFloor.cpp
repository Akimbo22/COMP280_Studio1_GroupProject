// Copyright Epic Games, Inc. All Rights Reserved.


#include "S1CombatLavaFloor.h"
#include "S1CombatDamageable.h"
#include "Components/StaticMeshComponent.h"

AS1CombatLavaFloor::AS1CombatLavaFloor()
{
	PrimaryActorTick.bCanEverTick = false;

	// create the mesh
	RootComponent = Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));

	// bind the hit handler
	Mesh->OnComponentHit.AddDynamic(this, &AS1CombatLavaFloor::OnFloorHit);
}

void AS1CombatLavaFloor::OnFloorHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// check if the hit actor is damageable by casting to the interface
	if (IS1CombatDamageable* Damageable = Cast<IS1CombatDamageable>(OtherActor))
	{
		// damage the actor
		Damageable->ApplyDamage(Damage, this, Hit.ImpactPoint, FVector::ZeroVector);
	}
}
