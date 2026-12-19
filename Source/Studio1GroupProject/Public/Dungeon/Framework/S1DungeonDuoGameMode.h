#pragma once

#include "CoreMinimal.h"
#include "S1DungeonGameMode.h"
#include "S1DungeonDuoGameMode.generated.h"

class AS1DungeonDuoCharacter;

UCLASS(Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoGameMode : public AS1DungeonGameMode
{
    GENERATED_BODY()
public:
    AS1DungeonDuoGameMode();
    virtual void Tick(float DeltaSeconds) override;
    void RestartDuoSession();
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    void ChooseHero(APlayerController* Player, int32 HeroIndex);
private:
    bool bDuoGameOverLatched = false;
    bool bRestartRequested = false;
    float AllDownSeconds = 0.f;
    TMap<TWeakObjectPtr<AController>, int32> HeroSelections;
public:
    UPROPERTY(EditDefaultsOnly, Category="Duo|Players") TSubclassOf<AS1DungeonDuoCharacter> MagePawnClass;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Players") TSubclassOf<AS1DungeonDuoCharacter> BarbarianPawnClass;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Players") TSubclassOf<AS1DungeonDuoCharacter> RoguePawnClass;
    UPROPERTY(EditDefaultsOnly, Category="Duo|Players") TSubclassOf<AS1DungeonDuoCharacter> KnightPawnClass;
    virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};
