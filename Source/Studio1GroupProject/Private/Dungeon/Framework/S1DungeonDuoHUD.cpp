#include "S1DungeonDuoHUD.h"
#include "S1DungeonDuoCharacter.h"
#include "S1DungeonDuoPlayerController.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "S1DungeonPlayerState.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Input/Reply.h"
#include "Styling/CoreStyle.h"
#include "S1DungeonGameState.h"

void AS1DungeonDuoHUD::DrawHUD()
{
    Super::DrawHUD();
    const AS1DungeonDuoCharacter* Pawn = PlayerOwner ? Cast<AS1DungeonDuoCharacter>(PlayerOwner->GetPawn()) : nullptr;
    if (!Canvas || !GEngine || !PlayerOwner || !PlayerOwner->IsLocalController()) return;
    if (!Pawn)
    {
        if (PlayerOwner->IsA<AS1DungeonDuoPlayerController>()) ShowHeroMenu();
        return;
    }
    HideHeroMenu();
    // Only hide the known legacy XP widget in this local world, not unrelated widgets.
    if (GetWorld() && GetWorld()->GetTimeSeconds() >= NextLegacyCheck)
    {
        NextLegacyCheck = GetWorld()->GetTimeSeconds() + 1.0;
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UUserWidget::StaticClass(), true);
        for (UUserWidget* Widget : Widgets)
            if (IsValid(Widget) && Widget->GetClass()->GetName() == TEXT("WB_HUD_C")) Widget->SetVisibility(ESlateVisibility::Collapsed);
    }
    const float Scale = FMath::Clamp(Canvas->ClipX / 1280.f, 0.65f, 1.4f);
    const float X = 24.f * Scale, Y = 24.f * Scale;
    const float W = 270.f * Scale, H = 23.f * Scale;
    const float Ratio = FMath::Clamp(Pawn->GetCurrentHealth() / FMath::Max(1.f, Pawn->GetMaxHealth()), 0.f, 1.f);
    const FString Name = Pawn->GetHeroName();
    DrawRect(FLinearColor(0.025f,0.025f,0.035f,0.88f), X-8*Scale, Y-8*Scale, W+16*Scale, 88*Scale);
    DrawText(Name + TEXT("   HEALTH"), FLinearColor(0.93f,0.82f,0.58f), X, Y, GEngine->GetSmallFont(), Scale*1.2f);
    DrawRect(FLinearColor(0.19f,0.075f,0.075f,1.f), X, Y+23*Scale, W, H);
    if (Ratio > 0.f) DrawRect(FLinearColor(0.74f,0.10f,0.12f,1.f), X, Y+23*Scale, W*Ratio, H);
    DrawText(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Pawn->GetCurrentHealth()), FMath::RoundToInt(Pawn->GetMaxHealth())), FLinearColor::White, X+9*Scale,Y+25*Scale,GEngine->GetSmallFont(),Scale);
    if (const AS1DungeonPlayerState* State = PlayerOwner->GetPlayerState<AS1DungeonPlayerState>())
        DrawText(FString::Printf(TEXT("XP: %d     LEVEL: %d"), State->GetXp(), State->GetCharacterLevel()), FLinearColor(0.5f,0.82f,1.f), X,Y+53*Scale,GEngine->GetSmallFont(),Scale*1.1f);
    if (const AS1DungeonGameState* GS = GetWorld() ? GetWorld()->GetGameState<AS1DungeonGameState>() : nullptr)
        DrawText(FString::Printf(TEXT("TEAM SCORE: %d"), GS->TeamScore), FLinearColor(0.93f, 0.82f, 0.58f, 1.f), X + 145 * Scale, Y + 53 * Scale, GEngine->GetSmallFont(), Scale * 1.1f);
    if (Pawn->IsDuoGameOver()) ShowGameOver();
    else if (Pawn->IsDuoDead()) DrawText(TEXT("DOWNED - Teammate can revive you with R"), FLinearColor(1.f,.45f,.25f), X,Y+87*Scale,GEngine->GetSmallFont(),Scale*1.2f);
    else if (Pawn->HasNearbyDownedAlly()) DrawText(TEXT("R - Revive teammate (50% HP)"), FLinearColor(.45f,1.f,.55f), X,Y+87*Scale,GEngine->GetSmallFont(),Scale*1.2f);
}
void AS1DungeonDuoHUD::ShowGameOver()
{
    if (GameOverMenu.IsValid() || !PlayerOwner) return;
    ULocalPlayer* LP = PlayerOwner->GetLocalPlayer();
    UGameViewportClient* Viewport = LP ? LP->ViewportClient : nullptr;
    if (!Viewport) return;
    TSharedPtr<SButton> RestartButton;
    GameOverMenu = SNew(SOverlay)
      + SOverlay::Slot()[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(FLinearColor(0.015f,0.015f,0.02f,0.93f)) ]
      + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
      [ SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(20)
          [ SNew(STextBlock).Text(FText::FromString(TEXT("GAME OVER"))).Font(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Bold")), 36)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(8)
          [ SAssignNew(RestartButton, SButton).Text(FText::FromString(TEXT("Restart"))).HAlign(HAlign_Center).OnClicked(FOnClicked::CreateUObject(this, &AS1DungeonDuoHUD::RestartClicked)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(8)
          [ SNew(SButton).Text(FText::FromString(TEXT("Quit"))).HAlign(HAlign_Center).OnClicked(FOnClicked::CreateUObject(this, &AS1DungeonDuoHUD::QuitClicked)) ]
      ];
    Viewport->AddViewportWidgetForPlayer(LP, GameOverMenu.ToSharedRef(), 1000);
    PlayerOwner->bShowMouseCursor = true;
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(RestartButton);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PlayerOwner->SetInputMode(Mode);
}
void AS1DungeonDuoHUD::HideGameOver()
{
    if (!GameOverMenu.IsValid()) return;
    if (PlayerOwner)
    {
        if (ULocalPlayer* LP = PlayerOwner->GetLocalPlayer())
            if (LP->ViewportClient) LP->ViewportClient->RemoveViewportWidgetForPlayer(LP, GameOverMenu.ToSharedRef());
        PlayerOwner->bShowMouseCursor = false;
        PlayerOwner->SetInputMode(FInputModeGameOnly());
    }
    GameOverMenu.Reset();
}
FReply AS1DungeonDuoHUD::RestartClicked()
{
    if (PlayerOwner)
        if (AS1DungeonDuoCharacter* Duo = Cast<AS1DungeonDuoCharacter>(PlayerOwner->GetPawn())) Duo->ServerRequestRestart();
    return FReply::Handled();
}
FReply AS1DungeonDuoHUD::QuitClicked()
{
    if (PlayerOwner) UKismetSystemLibrary::QuitGame(this, PlayerOwner, EQuitPreference::Quit, false);
    return FReply::Handled();
}
void AS1DungeonDuoHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    HideHeroMenu();
    HideGameOver();
    Super::EndPlay(EndPlayReason);
}

void AS1DungeonDuoHUD::ShowHeroMenu()
{
    if (HeroMenu.IsValid() || !PlayerOwner) return;
    ULocalPlayer* LP = PlayerOwner->GetLocalPlayer();
    UGameViewportClient* Viewport = LP ? LP->ViewportClient : nullptr;
    if (!Viewport) return;
    const TCHAR* Names[] = {TEXT("Wizard"), TEXT("Rogue"), TEXT("Knight"), TEXT("Barbarian")};
    const TCHAR* Descriptions[] = {TEXT("Staff / Arcane burst"), TEXT("Dagger / Spin attack"), TEXT("Sword / Heavy strike"), TEXT("Axe / Heavy cleave")};
    const FLinearColor Colors[] = {FLinearColor(.29f,.12f,.48f), FLinearColor(.58f,.21f,.055f), FLinearColor(.11f,.37f,.22f), FLinearColor(.09f,.25f,.55f)};
    HeroPortraits.SetNum(4);
    HeroBrushes.SetNum(4);
    TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
    for (int32 I=0; I<4; ++I)
    {
        HeroPortraits[I] = FImageUtils::ImportFileAsTexture2D(FPaths::Combine(FPaths::ProjectContentDir(), TEXT("DuoMedia/Portraits"), FString(Names[I])+TEXT(".png")));
        HeroBrushes[I].SetResourceObject(HeroPortraits[I].Get());
        HeroBrushes[I].ImageSize = FVector2D(176.f, 220.f);
        HeroBrushes[I].DrawAs = ESlateBrushDrawType::Image;
        TSharedRef<SVerticalBox> Card = SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(5)
              [ SNew(STextBlock).Text(FText::FromString(Names[I])).Font(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Bold")), 19)) ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(5)
              [ SNew(SBox).WidthOverride(176.f).HeightOverride(220.f)
                [ SNew(SImage).Image(&HeroBrushes[I]).Visibility(HeroPortraits[I] ? EVisibility::Visible : EVisibility::Hidden) ] ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(4)
              [ SNew(STextBlock).Text(FText::FromString(Descriptions[I])).Font(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Regular")), 11)) ]
            + SVerticalBox::Slot().AutoHeight().Padding(7)
              [ SNew(SButton).HAlign(HAlign_Center).Text(FText::FromString(TEXT("Choose"))).OnClicked(FOnClicked::CreateUObject(this, &AS1DungeonDuoHUD::HeroClicked, I)) ];
        Cards->AddSlot().AutoWidth().Padding(6)
        [ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(Colors[I]).Padding(8)[ Card ] ];
    }
    HeroMenu = SNew(SOverlay)
        + SOverlay::Slot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(FLinearColor(.025f,.025f,.035f,.97f))]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)
          [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [ SNew(SVerticalBox)
              + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(12)
                [ SNew(STextBlock).Text(FText::FromString(TEXT("CHOOSE YOUR HERO"))).Font(FCoreStyle::GetDefaultFontStyle(FName(TEXT("Bold")), 30)) ]
              + SVerticalBox::Slot().AutoHeight()[Cards]
              + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(12)
                [SNew(STextBlock).Text(FText::FromString(TEXT("Select a character to enter the dungeon."))) ] ] ];
    Viewport->AddViewportWidgetForPlayer(LP, HeroMenu.ToSharedRef(), 1000);
    PlayerOwner->bShowMouseCursor = true;
    FInputModeUIOnly Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PlayerOwner->SetInputMode(Mode);
}
FReply AS1DungeonDuoHUD::HeroClicked(int32 HeroIndex)
{
    if (AS1DungeonDuoPlayerController* PC = Cast<AS1DungeonDuoPlayerController>(PlayerOwner)) PC->ServerChooseHero(HeroIndex);
    return FReply::Handled();
}
void AS1DungeonDuoHUD::HideHeroMenu()
{
    if (!HeroMenu.IsValid()) return;
    if (PlayerOwner)
    {
        if (ULocalPlayer* LP = PlayerOwner->GetLocalPlayer())
            if (LP->ViewportClient) LP->ViewportClient->RemoveViewportWidgetForPlayer(LP, HeroMenu.ToSharedRef());
        PlayerOwner->bShowMouseCursor = false;
        PlayerOwner->SetInputMode(FInputModeGameOnly());
    }
    HeroMenu.Reset();
    // Keep brush storage/texture references alive for the HUD lifetime.
}
