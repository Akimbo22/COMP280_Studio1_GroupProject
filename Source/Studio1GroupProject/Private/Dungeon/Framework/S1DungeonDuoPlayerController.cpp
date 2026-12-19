#include "S1DungeonDuoPlayerController.h"
#include "S1DungeonDuoGameMode.h"
#include "Engine/World.h"

void AS1DungeonDuoPlayerController::ServerChooseHero_Implementation(int32 HeroIndex)
{
    if (GetWorld())
        if (AS1DungeonDuoGameMode* Mode = GetWorld()->GetAuthGameMode<AS1DungeonDuoGameMode>())
            Mode->ChooseHero(this, HeroIndex);
}
