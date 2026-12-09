
#include "S1DungeonBaseWeaponProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "S1DungeonCharacter.h"
#include "S1DungeonCharacterStats.h"
#include "S1DungeonMinion.h"
#include "S1DungeonDuoCharacter.h"


AS1DungeonBaseWeaponProjectile::AS1DungeonBaseWeaponProjectile()
{
    PrimaryActorTick.bCanEverTick = false;

    // Collision (root)
    SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    SphereCollision->SetGenerateOverlapEvents(true);
    SphereCollision->SetSphereRadius(10.0f);
    SphereCollision->BodyInstance.SetCollisionProfileName("BlockAll");
    SphereCollision->SetNotifyRigidBodyCollision(true);   // needed for OnComponentHit
    SphereCollision->OnComponentHit.AddDynamic(this, &AS1DungeonBaseWeaponProjectile::OnHit);
    RootComponent = SphereCollision;

    // Visual
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetRelativeLocation(FVector(-40.f, 0.f, 0.f));
    Mesh->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh>
        StaticMesh(TEXT("/Game/KayKit/DungeonElements/dagger_common"));

    if (StaticMesh.Succeeded())
    {
        Mesh->SetStaticMesh(StaticMesh.Object);
    }

    // Movement
    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->UpdatedComponent = SphereCollision;
    ProjectileMovement->ProjectileGravityScale = 0.f;
    ProjectileMovement->InitialSpeed = 3000.f;
    ProjectileMovement->MaxSpeed = 3000.f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->bShouldBounce = false;

    // Actors do not replicate by default
    bReplicates = true;
    SetReplicateMovement(true);

    // Safety net: remove the dagger if it never hits anything
    InitialLifeSpan = 5.f;
}

void AS1DungeonBaseWeaponProjectile::BeginPlay()
{
    Super::BeginPlay();

    // Don't collide with the character that threw it
    if (GetInstigator())
    {
        SphereCollision->IgnoreActorWhenMoving(GetInstigator(), true);
    }
}

void AS1DungeonBaseWeaponProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
    // Only the server applies damage and removes the projectile
    if (!HasAuthority()) return;

    if (OtherActor == this || OtherActor == GetInstigator()) return;

    // Enemy bolts only damage players; Duo projectiles cannot damage fellow players.
    if ((GetInstigator() && GetInstigator()->IsA<AS1DungeonMinion>() && (!OtherActor || !OtherActor->IsA<AS1DungeonDuoCharacter>())) ||
        (GetInstigator() && GetInstigator()->IsA<AS1DungeonDuoCharacter>() && OtherActor && OtherActor->IsA<AS1DungeonCharacter>()))
    { Destroy(); return; }
    // 1) Compute damage (scaled by the thrower's level stats)
    float ComputedDamage = Damage;

    if (const AS1DungeonCharacter* Character = Cast<AS1DungeonCharacter>(GetInstigator()))
    {
        if (const FS1DungeonCharacterStats* Stats = Character->GetCharacterStats())
        {
            ComputedDamage *= Stats->DamageMultiplier;
        }
    }

    // 2) Apply damage to whatever we hit
    if (OtherActor)
    {
        const FDamageEvent Event(UDamageType::StaticClass());
        OtherActor->TakeDamage(ComputedDamage, Event, GetInstigatorController(), this);
    }

    // 3) Done
    Destroy();
}

AS1DungeonMageBolt::AS1DungeonMageBolt()
{
    SetDamageAmount(1.5f);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> OrbAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (OrbAsset.Succeeded()) GetMesh()->SetStaticMesh(OrbAsset.Object);
    GetMesh()->SetRelativeLocation(FVector::ZeroVector);
    GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
    GetMesh()->SetRelativeScale3D(FVector(0.22f));
    GetProjectileMovement()->InitialSpeed = 1800.f;
    GetProjectileMovement()->MaxSpeed = 1800.f;
}

AS1DungeonBarbarianAxe::AS1DungeonBarbarianAxe()
{
    SetDamageAmount(1.5f);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> AxeAsset(TEXT("/Game/KayKit/DungeonElements/axe_common"));
    if (AxeAsset.Succeeded()) GetMesh()->SetStaticMesh(AxeAsset.Object);
    GetMesh()->SetRelativeScale3D(FVector(0.65f));
}

AS1DungeonRogueDagger::AS1DungeonRogueDagger()
{
    SetDamageAmount(1.8f);
    if (const UStaticMesh* Asset = GetMesh()->GetStaticMesh())
    {
        const double Length = Asset->GetBoundingBox().GetSize().GetMax();
        if (Length > KINDA_SMALL_NUMBER) GetMesh()->SetRelativeScale3D(FVector(35.0 / Length));
    }
    GetMesh()->SetRelativeLocation(FVector::ZeroVector);
}
