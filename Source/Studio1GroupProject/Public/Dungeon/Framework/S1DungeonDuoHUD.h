#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Styling/SlateBrush.h"
#include "S1DungeonDuoHUD.generated.h"
class SWidget;
class UTexture2D;
class FReply;
UCLASS()
class STUDIO1GROUPPROJECT_API AS1DungeonDuoHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    TSharedPtr<SWidget> GameOverMenu;
    TSharedPtr<SWidget> HeroMenu;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> HeroPortraits;
    TArray<FSlateBrush> HeroBrushes;
    void ShowHeroMenu();
    void HideHeroMenu();
    FReply HeroClicked(int32 HeroIndex);
    void ShowGameOver();
    void HideGameOver();
    FReply RestartClicked();
    FReply QuitClicked();
    double NextLegacyCheck = 0.0;
};
