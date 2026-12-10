#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "S1DungeonDuoFeedback.generated.h"
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
namespace S1DuoFeedback
{
    void Play(AActor* Source, USoundBase* Override, uint8 Kind, const FString& Folder = FString());
}
// Cosmetic client-local particles. No physics, shadows or replicated actors.
UCLASS(NotBlueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoBurstFX : public AActor
{
    GENERATED_BODY()
public:
    AS1DungeonDuoBurstFX();
    void StartBurst(bool bMage, float Range);
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<UStaticMesh> ParticleMesh;
    UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Particles;
    TArray<FVector> Directions;
    float Age = 0.f;
    float Radius = 0.f;
    bool bMagic = false;
    bool bStarted = false;
};
