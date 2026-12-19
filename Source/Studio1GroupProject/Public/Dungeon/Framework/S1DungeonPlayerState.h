#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "S1DungeonPlayerState.generated.h"

// Event broadcast when the player's XP changes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FOnXpChanged,
    int32,
    NewXp
);

// Event broadcast when the player's level changes.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FOnCharacterLevelUp,
    int32,
    NewLevel
);

UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonPlayerState : public APlayerState
{
    GENERATED_BODY()

public:

    AS1DungeonPlayerState();

    // Adds experience to the player on the server.
    UFUNCTION(BlueprintCallable, Category = "Experience")
    void AddXp(int32 Value);

    // Registers replicated properties.
    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps
    ) const override;

    // Blueprint events for XP and level changes.
    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnXpChanged OnXpChanged;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnCharacterLevelUp OnCharacterLevelUp;

    // Returns the player's current XP.
    UFUNCTION(BlueprintPure, Category = "Experience")
    int32 GetXp() const
    {
        return Xp;
    }

    // Returns the player's current level.
    UFUNCTION(BlueprintPure, Category = "Experience")
    int32 GetCharacterLevel() const
    {
        return CharacterLevel;
    }

protected:

    // Current XP, replicated to clients.
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        ReplicatedUsing = OnRep_Xp,
        Category = "Experience"
    )
    int32 Xp = 0;

    // Current character level, replicated to clients.
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        ReplicatedUsing = OnRep_CharacterLevelUp,
        Category = "Experience"
    )
    int32 CharacterLevel = 1;

    // Called when XP changes on a client.
    UFUNCTION()
    void OnRep_Xp(int32 OldValue);

    // Called when the character level changes on a client.
    UFUNCTION()
    void OnRep_CharacterLevelUp(int32 OldValue);
};