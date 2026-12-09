#pragma once
#include "CoreMinimal.h"
#include "S1DungeonPlayerController.h"
#include "S1DungeonDuoPlayerController.generated.h"

UCLASS(Blueprintable)
class STUDIO1GROUPPROJECT_API AS1DungeonDuoPlayerController : public AS1DungeonPlayerController
{
    GENERATED_BODY()
public:
    UFUNCTION(Server, Reliable) void ServerChooseHero(int32 HeroIndex);
};
