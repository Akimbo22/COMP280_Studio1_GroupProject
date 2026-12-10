#include "S1DungeonDuoGameMode.h"
#include "S1DungeonDuoHUD.h"
#include "S1DungeonDuoPlayerController.h"
#include "S1DungeonDuoCharacter.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AS1DungeonDuoGameMode::AS1DungeonDuoGameMode()
{
    MagePawnClass = AS1DungeonDuoMage::StaticClass();
    BarbarianPawnClass = AS1DungeonDuoBarbarian::StaticClass();
    RoguePawnClass = AS1DungeonDuoRogue::StaticClass();
    KnightPawnClass = AS1DungeonDuoKnight::StaticClass();
    PlayerControllerClass = AS1DungeonDuoPlayerController::StaticClass();
    DefaultPawnClass = MagePawnClass.Get();
    HUDClass = AS1DungeonDuoHUD::StaticClass();
    bStartPlayersAsSpectators = false;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
}

UClass* AS1DungeonDuoGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
    const int32* Choice = HeroSelections.Find(TWeakObjectPtr<AController>(InController));
    switch (Choice ? *Choice : 0)
    {
        case 1: return RoguePawnClass ? RoguePawnClass.Get() : AS1DungeonDuoRogue::StaticClass();
        case 2: return KnightPawnClass ? KnightPawnClass.Get() : AS1DungeonDuoKnight::StaticClass();
        case 3: return BarbarianPawnClass ? BarbarianPawnClass.Get() : AS1DungeonDuoBarbarian::StaticClass();
        default: return MagePawnClass ? MagePawnClass.Get() : AS1DungeonDuoMage::StaticClass();
    }
}

void AS1DungeonDuoGameMode::RestartPlayer(AController* NewPlayer)
{
    if (!IsValid(NewPlayer) || !HeroSelections.Contains(TWeakObjectPtr<AController>(NewPlayer))) return;
    Super::RestartPlayer(NewPlayer);
}
void AS1DungeonDuoGameMode::ChooseHero(APlayerController* Player, int32 HeroIndex)
{
    if (!IsValid(Player) || HeroIndex < 0 || HeroIndex > 3 || bDuoGameOverLatched || bRestartRequested ||
        Player->GetPawn()) return;
    const TWeakObjectPtr<AController> Key(Player);
    HeroSelections.Add(Key, HeroIndex);
    RestartPlayer(Player);
    if (!Player->GetPawn()) HeroSelections.Remove(Key); // allow a retry if the spawn point was blocked
}
void AS1DungeonDuoGameMode::Logout(AController* Exiting)
{
    HeroSelections.Remove(TWeakObjectPtr<AController>(Exiting));
    Super::Logout(Exiting);
}

AActor* AS1DungeonDuoGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    const bool bHost = !Player || Player->IsLocalController();
    const FName Preferred = bHost ? FName(TEXT("MageSpawn")) : FName(TEXT("BarbarianSpawn"));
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
    if (!bHost)
    {
        // Reuse the old Rogue spawn point if it was not renamed.
        if (APlayerStart* Start = FindTagged(FName(TEXT("RogueSpawn")))) return Start;
    }
    return Super::ChoosePlayerStart_Implementation(Player);
}

void AS1DungeonDuoGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!GetWorld() || bRestartRequested) return;
    TArray<AS1DungeonDuoCharacter*> Players;
    bool bAllDown = true;
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* PC = It->Get();
        if (!IsValid(PC)) continue;
        AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(PC->GetPawn());
        if (!Duo) { bAllDown = false; continue; }
        Players.Add(Duo);
        if (!Duo->IsDuoDead()) bAllDown = false;
    }
    if (!bDuoGameOverLatched)
    {
        AllDownSeconds = bAllDown && !Players.IsEmpty() ? AllDownSeconds + DeltaSeconds : 0.f;
        if (AllDownSeconds >= 1.f) bDuoGameOverLatched = true;
    }
    if (bDuoGameOverLatched)
        for (AS1DungeonDuoCharacter* Duo : Players)
            if (!Duo->IsDuoGameOver()) Duo->SetDuoGameOver();
}
void AS1DungeonDuoGameMode::RestartDuoSession()
{
    if (!bDuoGameOverLatched || bRestartRequested || !GetWorld()) return;
    bRestartRequested = true;
    if (GetNetMode() == NM_Standalone)
        UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
    else if (!GetWorld()->ServerTravel(TEXT("?Restart"), false))
    {
        bRestartRequested = false;
        UE_LOG(LogTemp, Warning, TEXT("[Duo] Restart travel rejected. Restart the PIE session or test Standalone."));
    }
}
