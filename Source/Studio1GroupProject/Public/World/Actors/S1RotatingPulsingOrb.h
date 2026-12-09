// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "S1RotatingPulsingOrb.generated.h"

UCLASS()
class STUDIO1GROUPPROJECT_API AS1RotatingPulsingOrb : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AS1RotatingPulsingOrb();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UStaticMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	UPointLightComponent* Light;

	// Rotation Speed & Light Pulse Speed
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	FRotator RotationSpeed;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	float PulseSpeed;

	//Material
	//UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	//UMaterial* Material;

	// Functions
	UFUNCTION(BlueprintCallable)
	void ToggleLight(bool bEnable);

	UFUNCTION(BlueprintCallable)
	void SetRotationSpeed(FRotator NewSpeed);

	UFUNCTION(BlueprintCallable)
	void SetLightColor(FLinearColor NewColor);

};
