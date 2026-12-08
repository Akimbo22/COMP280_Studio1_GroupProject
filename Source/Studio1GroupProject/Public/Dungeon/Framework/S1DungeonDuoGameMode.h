#pragma once

#include "CoreMinimal.h"
#include "S1DungeonGameMode.h"
#include "S1DungeonDuoGameMode.generated.h"

UCLASS(Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoGameMode : public AS1DungeonGameMode
{
    GENERATED_BODY()
public:
    AS1DungeonDuoGameMode();
    virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};
