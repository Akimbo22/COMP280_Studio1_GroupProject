// Fill out your copyright notice in the Description page of Project Settings.


#include "S1AdventureCharacter.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/DamageType.h"
#include "InputAction.h"
#include "Components/CapsuleComponent.h"
#include "S1Collectible.h"
#include "S1StaminaCollectible.h"
#include "S1AdventureEnemy.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

// Sets default values
AS1AdventureCharacter::AS1AdventureCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	Health = 50.0f;
	MaxHealth = 100.0f;

	Stamina = 100.0f;
	MaxStamina = 500.0f;

	// Camera Setup:
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true; // You may need to comment this out if the camera doesn't work

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;


	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

}

void AS1AdventureCharacter::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController && DefaultMappingContext)
	{
		UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());
		if (Subsystem)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

	// Bind overlap event
	GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &AS1AdventureCharacter::OnOverlap);
}

// Called to bind functionality to input
void AS1AdventureCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInputComponent)
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AS1AdventureCharacter::Move);
		}
		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AS1AdventureCharacter::Look);
		}
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Triggered, this, &AS1AdventureCharacter::HandleJump);
		}
	}

}

void AS1AdventureCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	AddMovementInput(GetActorForwardVector(), MovementVector.Y);
	AddMovementInput(GetActorRightVector(), MovementVector.X);
}
void AS1AdventureCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	AddControllerYawInput(LookAxisVector.X);
	AddControllerPitchInput(LookAxisVector.Y);
}
void AS1AdventureCharacter::HandleJump(const FInputActionValue& Value)
{
	if (Value.Get<bool>())
	{
		Jump();
	}
	else
	{
		StopJumping();
	}
}
void AS1AdventureCharacter::Attack()
{
	FVector Start;
	FRotator Rotation;
	GetController()->GetPlayerViewPoint(Start, Rotation);

	FVector ForwardVector = Rotation.Vector();
	FVector End = Start + (ForwardVector * 1000.0f);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params);

	// Draw debug line
	DrawDebugLine(GetWorld(), Start, End, bHit ? FColor::Green : FColor::Red, false, 1.0f, 0, 1.0f);

	if (bHit)
	{
		AS1AdventureEnemy* Enemy = Cast<AS1AdventureEnemy>(HitResult.GetActor());
		if (Enemy)
		{
			UGameplayStatics::ApplyDamage(Enemy, 20.0f, GetController(), this, UDamageType::StaticClass());
		}
	}
}

void AS1AdventureCharacter::AddHealth(float Amount)
{
	Health = FMath::Clamp(Health + Amount, 0.0f, MaxHealth);

	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("Health: %f"), Health));
}

void AS1AdventureCharacter::AddStamina(float Amount)
{
	Stamina = FMath::Clamp(Stamina + Amount, 0.0f, MaxStamina);

	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, FString::Printf(TEXT("Stamina: %f"), Stamina));
}

void AS1AdventureCharacter::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		AS1Collectible* Collectible = Cast<AS1Collectible>(OtherActor);
		if (Collectible)
		{
			AddHealth(20.0f);
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Collected!"));
			Collectible->Destroy();
		}

		AS1StaminaCollectible* StaminaCollectible = Cast<AS1StaminaCollectible>(OtherActor);
		if (StaminaCollectible)
		{
			AddStamina(-StaminaCollectible->StaminaAmount);
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Collected!"));
			StaminaCollectible->Destroy();
		}
	}
}
float AS1AdventureCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// Reduce Health
	Health -= DamageAmount;

	// Clamp
	Health = FMath::Clamp(Health, 0.f, MaxHealth);

	// Message
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			1.5f,
			FColor::Red,
			FString::Printf(
				TEXT("Player Hit! Damage: %.0f | Remaining Health: %.0f"),
				DamageAmount,
				Health
			)
		);
	}

	// Health <= 0 (Player died)
	if (Health <= 0.f)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				2.0f,
				FColor::Red,
				TEXT("Player is Defeated")
			);
		}

		DisableInput(nullptr);
	}
	return DamageAmount;
}
