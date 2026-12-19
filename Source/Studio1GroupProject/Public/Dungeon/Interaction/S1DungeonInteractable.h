#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "S1DungeonInteractable.generated.h"

class AS1DungeonCharacter;

UINTERFACE(MinimalAPI, Blueprintable)
class US1DungeonInteractable : public UInterface
{
    GENERATED_BODY()
};

class STUDIO1GROUPPROJECT_API IS1DungeonInteractable
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Interaction",
        meta = (DisplayName = "Interact"))
    void Interact(AS1DungeonCharacter* CharacterInstigator);

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Interaction",
        meta = (DisplayName = "Can Interact"))
    bool CanInteract(AS1DungeonCharacter* CharacterInstigator) const;
};