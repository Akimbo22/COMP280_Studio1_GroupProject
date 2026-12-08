#include "S1DungeonDuoGameMode.h"
#include "S1DungeonDuoCharacter.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"

AS1DungeonDuoGameMode::AS1DungeonDuoGameMode()
{
    DefaultPawnClass = AS1DungeonDuoMage::StaticClass();
    bStartPlayersAsSpectators = false;
}

UClass* AS1DungeonDuoGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
    return (!InController || InController->IsLocalController())
        ? AS1DungeonDuoMage::StaticClass() : AS1DungeonDuoBarbarian::StaticClass();
}

AActor* AS1DungeonDuoGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    const bool bMage = !Player || Player->IsLocalController();
    const FName Preferred = bMage ? FName(TEXT("MageSpawn")) : FName(TEXT("BarbarianSpawn"));
    const auto Available = [this, Player](APlayerStart* Start)
    {
        if (!IsValid(Start)) return false;
        for (TActorIterator<APawn> It(GetWorld()); It; ++It)
        {
            if (It->GetController() == Player && Player) continue;
            if (FVector::DistSquared(It->GetActorLocation(), Start->GetActorLocation()) < FMath::Square(150.0)) return false;
        }
        return true;
    };
    const auto FindTagged = [this, &Available](FName Tag) -> APlayerStart*
    {
        for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
        {
            if ((It->ActorHasTag(Tag) || It->PlayerStartTag == Tag) && Available(*It)) return *It;
        }
        return nullptr;
    };
    if (APlayerStart* Start = FindTagged(Preferred)) return Start;
    if (!bMage)
    {
        // Reuse the old Rogue spawn point if it was not renamed.
        if (APlayerStart* Start = FindTagged(FName(TEXT("RogueSpawn")))) return Start;
    }
    return Super::ChoosePlayerStart_Implementation(Player);
}
