#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "S1DungeonCharacterStats.generated.h"

USTRUCT(BlueprintType)
struct STUDIO1GROUPPROJECT_API FS1DungeonCharacterStats : public FTableRowBase
{
    GENERATED_BODY()

public:

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character Stats")
    float WalkSpeed = 250.0f;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character Stats")
    float SprintSpeed = 800.0f;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character Stats")
    float DamageMultiplier = 1.0f;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character Stats")
    int32 NextLevelXp = 10;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Character Stats")
    float StealthMultiplier = 1.0f;
};