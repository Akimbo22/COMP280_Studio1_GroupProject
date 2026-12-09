
#include "S1DungeonPlayerState.h"

#include "S1DungeonCharacter.h"
#include "S1DungeonCharacterStats.h"

#include "Engine/Engine.h"
#include "Net/UnrealNetwork.h"


AS1DungeonPlayerState::AS1DungeonPlayerState()
{
    // Ensure PlayerState replicates across the network.
    bReplicates = true;
}


void AS1DungeonPlayerState::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // Replicate XP and character level to clients.
    DOREPLIFETIME(AS1DungeonPlayerState, Xp);
    DOREPLIFETIME(AS1DungeonPlayerState, CharacterLevel);
}


void AS1DungeonPlayerState::AddXp(int32 Value)
{
    // Only the server may modify authoritative XP.
    if (!HasAuthority())
    {
        return;
    }

    // Ignore invalid XP awards.
    if (Value <= 0)
    {
        return;
    }

    // Award XP.
    Xp += Value;

    // Notify listeners on the server.
    OnXpChanged.Broadcast(Xp);

    // Display debugging information.
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            5.0f,
            FColor::Yellow,
            FString::Printf(
                TEXT("XP Awarded: %d | Total XP: %d"),
                Value,
                Xp
            )
        );
    }

    // Find the character associated with this PlayerState.
    AS1DungeonCharacter* Character = Cast<AS1DungeonCharacter>(GetPawn());

    // XP is retained even if the character is temporarily unavailable.
    if (!IsValid(Character))
    {
        return;
    }

    // Retrieve the character's statistics.
    FS1DungeonCharacterStats* Stats = Character->GetCharacterStats();

    if (Stats == nullptr)
    {
        return;
    }

    // Process level-ups while the current XP meets the threshold.
    // This allows one XP award to advance multiple levels if needed.
    while (Stats->NextLevelXp > 0 && Xp >= Stats->NextLevelXp)
    {
        // Increase the character's level.
        CharacterLevel++;

        // Load the statistics associated with the new level.
        Character->UpdateCharacterStats(CharacterLevel);

        // Retrieve the updated statistics.
        Stats = Character->GetCharacterStats();

        // Notify listeners about the new level.
        OnCharacterLevelUp.Broadcast(CharacterLevel);

        // Display debugging information.
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(
                -1,
                5.0f,
                FColor::Green,
                FString::Printf(
                    TEXT("LEVEL UP! Character Level: %d"),
                    CharacterLevel
                )
            );
        }

        // Stop if no statistics are available for further progression.
        if (Stats == nullptr)
        {
            break;
        }
    }
}


void AS1DungeonPlayerState::OnRep_Xp(int32 OldValue)
{
    // Confirm that the replicated XP value arrived on this machine.
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            5.0f,
            FColor::Cyan,
            FString::Printf(
                TEXT("XP REPLICATED: %d | Local: %s"),
                Xp,
                *GetNameSafe(GetPawn())
            )
        );
    }

    // Notify the HUD and Blueprint listeners on the client.
    OnXpChanged.Broadcast(Xp);
}


void AS1DungeonPlayerState::OnRep_CharacterLevelUp(int32 OldValue)
{
    // Notify the HUD and Blueprint listeners on the client.
    OnCharacterLevelUp.Broadcast(CharacterLevel);
}