#include "CryptWinTriggerComponent.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/AudioComponent.h"
#include "Components/Image.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"
#include "Sound/SoundBase.h"
#include "UObject/UObjectIterator.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"

namespace
{
    const FLinearColor Gold(0.86f, 0.64f, 0.25f, 1.f);
    const FLinearColor Ivory(0.94f, 0.89f, 0.78f, 1.f);
    const FLinearColor DarkPanel(0.045f, 0.037f, 0.031f, 1.f);

    void FillOverlay(UOverlay* Parent, UWidget* Child)
    {
        UOverlaySlot* Slot = Parent->AddChildToOverlay(Child);
        Slot->SetHorizontalAlignment(HAlign_Fill);
        Slot->SetVerticalAlignment(VAlign_Fill);
    }

    // Convenient editor-import defaults. Assign assets directly on the trigger
    // for reliable packaged cooking (runtime string paths are only a fallback).
    template <typename T>
    T* ResolveAsset(T* Assigned, const TCHAR* DefaultPath)
    {
        return Assigned ? Assigned : LoadObject<T>(nullptr, DefaultPath, nullptr, LOAD_NoWarn);
    }

    UTextBlock* MakeText(
        UWidgetTree* Tree, const FName Name, const FText& Value,
        const int32 FontSize, const FLinearColor& Color)
    {
        UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(
            UTextBlock::StaticClass(), Name);
        Text->SetText(Value);
        FSlateFontInfo Font = Text->GetFont();
        Font.Size = FontSize;
        Text->SetFont(Font);
        Text->SetColorAndOpacity(FSlateColor(Color));
        Text->SetJustification(ETextJustify::Center);
        Text->SetAutoWrapText(true);
        return Text;
    }

    UButton* MakeButton(
        UWidgetTree* Tree, const FName Name, const FText& Label,
        const FLinearColor& Background, const FLinearColor& TextColor,
        UHorizontalBox* Row, float Width, float Height, int32 FontSize)
    {
        UButton* Button = Tree->ConstructWidget<UButton>(
            UButton::StaticClass(), Name);
        Button->SetBackgroundColor(Background);

        UTextBlock* LabelText = MakeText(
            Tree, FName(*FString::Printf(TEXT("%sLabel"), *Name.ToString())),
            Label, FontSize, TextColor);

        // Keep the button label on one line and shrink only if necessary.
        LabelText->SetAutoWrapText(false);
        UScaleBox* LabelFit = Tree->ConstructWidget<UScaleBox>(
            UScaleBox::StaticClass(),
            FName(*FString::Printf(TEXT("%sLabelFit"), *Name.ToString())));
        LabelFit->SetStretch(EStretch::ScaleToFit);
        LabelFit->SetStretchDirection(EStretchDirection::DownOnly);
        if (UScaleBoxSlot* LabelSlot = Cast<UScaleBoxSlot>(LabelFit->AddChild(LabelText)))
        {
            LabelSlot->SetHorizontalAlignment(HAlign_Center);
            LabelSlot->SetVerticalAlignment(VAlign_Center);
        }

        if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(Button->AddChild(LabelFit)))
        {
            ButtonSlot->SetPadding(FMargin(12.f, 6.f));
            ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
            ButtonSlot->SetVerticalAlignment(VAlign_Fill);
        }

        USizeBox* Size = Tree->ConstructWidget<USizeBox>(
            USizeBox::StaticClass(),
            FName(*FString::Printf(TEXT("%sSize"), *Name.ToString())));
        Size->SetWidthOverride(Width);
        Size->SetHeightOverride(Height);
        Size->AddChild(Button);

        UHorizontalBoxSlot* Slot = Row->AddChildToHorizontalBox(Size);
        Slot->SetPadding(FMargin(8.f, 0.f));
        Slot->SetVerticalAlignment(VAlign_Center);
        return Button;
    }
}

// ---------------------------------------------------------------------------
// Native game-won widget
// ---------------------------------------------------------------------------

void UCryptVictoryWidget::Configure(
    const FText& InTitle, const FText& InStory, FName InRestartMap,
    float InButtonWidth, float InButtonHeight, int32 InButtonFontSize,
    UTexture2D* InBackground, USoundBase* InVictoryMusic,
    USoundBase* InGameWinMusic, float InVictoryVolume,
    float InGameWinVolume, bool bInLoopMusic)
{
    VictoryTitle = InTitle;
    VictoryStory = InStory;
    RestartMap = InRestartMap;
    MenuButtonWidth = FMath::Clamp(InButtonWidth, 120.f, 320.f);
    MenuButtonHeight = FMath::Clamp(InButtonHeight, 44.f, 120.f);
    MenuButtonFontSize = FMath::Clamp(InButtonFontSize, 12, 40);
    VictoryBackground = InBackground;
    IntroSound = InVictoryMusic;
    EndingSound = InGameWinMusic;
    IntroVolume = FMath::Clamp(InVictoryVolume, 0.f, 2.f);
    EndingVolume = FMath::Clamp(InGameWinVolume, 0.f, 2.f);
    bLoopEndingMusic = bInLoopMusic;
}

TSharedRef<SWidget> UCryptVictoryWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(this, TEXT("VictoryWidgetTree"));
    }

    if (!WidgetTree->RootWidget)
    {
        UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(
            UOverlay::StaticClass(), TEXT("VictoryRoot"));
        WidgetTree->RootWidget = Root;

        // Stage one: a gold victory title over the darkened gameplay view.
        IntroLayer = WidgetTree->ConstructWidget<UOverlay>(
            UOverlay::StaticClass(), TEXT("VictoryIntro"));
        FillOverlay(Root, IntroLayer);
        UBorder* IntroShade = WidgetTree->ConstructWidget<UBorder>(
            UBorder::StaticClass(), TEXT("IntroShade"));
        IntroShade->SetBrushColor(FLinearColor(0.008f, 0.006f, 0.005f, 0.83f));
        FillOverlay(IntroLayer, IntroShade);
        IntroTitle = MakeText(WidgetTree, TEXT("IntroTitle"), VictoryTitle, 72, Gold);
        IntroTitle->SetAutoWrapText(false);
        UScaleBox* IntroFit = WidgetTree->ConstructWidget<UScaleBox>(
            UScaleBox::StaticClass(), TEXT("IntroTitleFit"));
        IntroFit->SetStretch(EStretch::ScaleToFit);
        IntroFit->SetStretchDirection(EStretchDirection::DownOnly);
        if (UScaleBoxSlot* IntroAlignment = Cast<UScaleBoxSlot>(IntroFit->AddChild(IntroTitle)))
        {
            IntroAlignment->SetHorizontalAlignment(HAlign_Center);
            IntroAlignment->SetVerticalAlignment(VAlign_Center);
        }
        UOverlaySlot* IntroTitleSlot = IntroLayer->AddChildToOverlay(IntroFit);
        IntroTitleSlot->SetHorizontalAlignment(HAlign_Fill);
        IntroTitleSlot->SetVerticalAlignment(VAlign_Fill);
        IntroTitleSlot->SetPadding(FMargin(40.f));

        // Stage two: full-bleed sunrise art behind the existing victory menu.
        FinalLayer = WidgetTree->ConstructWidget<UOverlay>(
            UOverlay::StaticClass(), TEXT("GameWin"));
        FillOverlay(Root, FinalLayer);
        FinalLayer->SetVisibility(ESlateVisibility::Collapsed);

        UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(
            UBorder::StaticClass(), TEXT("Backdrop"));
        Backdrop->SetBrushColor(FLinearColor(0.008f, 0.006f, 0.005f, 1.f));
        FillOverlay(FinalLayer, Backdrop);

        if (VictoryBackground)
        {
            UImage* Art = WidgetTree->ConstructWidget<UImage>(
                UImage::StaticClass(), TEXT("DesertVictoryBackground"));
            Art->SetBrushFromTexture(VictoryBackground.Get(), true);
            UScaleBox* ArtFill = WidgetTree->ConstructWidget<UScaleBox>(
                UScaleBox::StaticClass(), TEXT("BackgroundCover"));
            ArtFill->SetStretch(EStretch::ScaleToFill);
            ArtFill->SetClipping(EWidgetClipping::ClipToBounds);
            ArtFill->AddChild(Art);
            FillOverlay(FinalLayer, ArtFill);

            UBorder* Shade = WidgetTree->ConstructWidget<UBorder>(
                UBorder::StaticClass(), TEXT("BackgroundShade"));
            Shade->SetBrushColor(FLinearColor(0.015f, 0.01f, 0.006f, 0.14f));
            FillOverlay(FinalLayer, Shade);
        }

        UBorder* Frame = WidgetTree->ConstructWidget<UBorder>(
            UBorder::StaticClass(), TEXT("GoldFrame"));
        Frame->SetBrushColor(Gold);
        Frame->SetPadding(FMargin(2.f));

        // Fit the entire panel in smaller game windows without clipping.
        UScaleBox* ScreenFit = WidgetTree->ConstructWidget<UScaleBox>(
            UScaleBox::StaticClass(), TEXT("VictoryScreenFit"));
        ScreenFit->SetStretch(EStretch::ScaleToFit);
        ScreenFit->SetStretchDirection(EStretchDirection::DownOnly);
        if (UScaleBoxSlot* FrameAlignment = Cast<UScaleBoxSlot>(ScreenFit->AddChild(Frame)))
        {
            FrameAlignment->SetHorizontalAlignment(VictoryBackground ? HAlign_Left : HAlign_Center);
            FrameAlignment->SetVerticalAlignment(VAlign_Center);
        }
        UOverlaySlot* FrameSlot = FinalLayer->AddChildToOverlay(ScreenFit);
        FrameSlot->SetHorizontalAlignment(HAlign_Fill);
        FrameSlot->SetVerticalAlignment(VAlign_Fill);
        FrameSlot->SetPadding(FMargin(30.f));

        USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(
            USizeBox::StaticClass(), TEXT("CardSize"));
        // Account for both button widths, row margins, panel padding and border.
        const float CardWidth = FMath::Max(620.f, 2.f * MenuButtonWidth + 124.f);
        CardSize->SetWidthOverride(CardWidth);
        Frame->AddChild(CardSize);

        UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(
            UBorder::StaticClass(), TEXT("VictoryPanel"));
        Panel->SetBrushColor(DarkPanel);
        Panel->SetPadding(FMargin(38.f, 36.f, 38.f, 32.f));
        CardSize->AddChild(Panel);

        UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(
            UVerticalBox::StaticClass(), TEXT("VictoryContent"));
        Panel->AddChild(Content);

        UTextBlock* Title = MakeText(
            WidgetTree, TEXT("VictoryTitle"), VictoryTitle, 48, Gold);
        Title->SetWrapTextAt(CardWidth - 80.f);
        UVerticalBoxSlot* TitleSlot = Content->AddChildToVerticalBox(Title);
        TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 20.f));

        UTextBlock* Story = MakeText(
            WidgetTree, TEXT("VictoryStory"), VictoryStory, 24, Ivory);
        Story->SetWrapTextAt(CardWidth - 80.f);
        UVerticalBoxSlot* StorySlot = Content->AddChildToVerticalBox(Story);
        StorySlot->SetPadding(FMargin(0.f, 0.f, 0.f, 32.f));

        UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(
            UHorizontalBox::StaticClass(), TEXT("VictoryButtons"));
        UVerticalBoxSlot* ButtonRow = Content->AddChildToVerticalBox(Buttons);
        ButtonRow->SetHorizontalAlignment(HAlign_Center);

        RestartButton = MakeButton(
            WidgetTree, TEXT("RestartButton"), FText::FromString(TEXT("Restart")),
            Gold, FLinearColor(0.07f, 0.045f, 0.024f, 1.f), Buttons,
            MenuButtonWidth, MenuButtonHeight, MenuButtonFontSize);

        QuitButton = MakeButton(
            WidgetTree, TEXT("QuitButton"), FText::FromString(TEXT("Quit Game")),
            FLinearColor(0.28f, 0.23f, 0.17f, 1.f), Ivory, Buttons,
            MenuButtonWidth, MenuButtonHeight, FMath::Min(MenuButtonFontSize, 18));

        const bool bCanRestart =
            GetWorld() && GetWorld()->GetNetMode() != NM_Client;

        RestartButton->SetIsEnabled(bCanRestart);

        if (!bCanRestart)
        {
            UTextBlock* HostNote = MakeText(
                WidgetTree, TEXT("HostNote"),
                FText::FromString(TEXT("The host can restart the game.")),
                18, Ivory);
            Content->AddChildToVerticalBox(HostNote)->SetPadding(
                FMargin(0.f, 16.f, 0.f, 0.f));
        }
    }

    return Super::RebuildWidget();
}

void UCryptVictoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (RestartButton)
        RestartButton->OnClicked.AddUniqueDynamic(
            this, &UCryptVictoryWidget::RestartClicked);
    if (QuitButton)
        QuitButton->OnClicked.AddUniqueDynamic(
            this, &UCryptVictoryWidget::QuitClicked);

    PresentedWorld = GetWorld();
    if (!TearDownHandle.IsValid())
    {
        TearDownHandle = FWorldDelegates::OnWorldBeginTearDown.AddUObject(
            this, &UCryptVictoryWidget::OnWorldTearDown);
    }
}

void UCryptVictoryWidget::Present()
{
    APlayerController* PC = GetOwningPlayer();
    UWorld* World = GetWorld();
    if (!PC || !PC->IsLocalController() || !World || bInputLocked)
        return;

    AddToViewport(9999);

    // Lock gameplay immediately; no menu actions until the fanfare finishes.
    FInputModeUIOnly Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);
    PC->bShowMouseCursor = false;
    PC->SetIgnoreMoveInput(true);
    PC->SetIgnoreLookInput(true);
    bInputLocked = true;

    // UI-designated audio and the core ticker keep working while game time is paused.
    // Network worlds cannot pause, because replication and server travel must continue.
    if (World->GetNetMode() == NM_Standalone && !UGameplayStatics::IsGamePaused(World))
        bPausedByVictory = UGameplayStatics::SetGamePaused(World, true);

    StartIntro();
    SequenceTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
        FTickerDelegate::CreateUObject(this, &UCryptVictoryWidget::UpdateSequence), 0.f);
}

UAudioComponent* UCryptVictoryWidget::CreateMenuAudio(USoundBase* Sound, float Volume)
{
    if (!Sound || !GetWorld())
        return nullptr;
    UAudioComponent* Audio = UGameplayStatics::CreateSound2D(
        GetWorld(), Sound, Volume, 1.f, 0.f, nullptr, false, false);
    if (Audio)
    {
        // Keep this local, non-spatial audio playing through standalone pause.
        Audio->SetUISound(true);
    }
    return Audio;
}

void UCryptVictoryWidget::StartIntro()
{
    const double Now = FPlatformTime::Seconds();
    bIntroFinished = false;
    // Fallback keeps the screen usable if audio is missing, muted/unavailable,
    // or a looping asset was accidentally assigned to the one-shot slot.
    const float Duration = IntroSound ? IntroSound->GetDuration() : 0.f;
    const bool bFiniteDuration = FMath::IsFinite(Duration) && Duration > 0.f && Duration < 3600.f;
    IntroDeadline = Now + (bFiniteDuration ? Duration + 1.5f : 8.5f);

    IntroAudio = CreateMenuAudio(IntroSound.Get(), IntroVolume);
    if (IntroAudio)
    {
        IntroAudio->OnAudioFinished.AddUniqueDynamic(this, &UCryptVictoryWidget::IntroAudioFinished);
        IntroAudio->Play();
    }
    else
    {
        IntroDeadline = Now + 0.75;
        UE_LOG(LogTemp, Warning, TEXT("CryptWin: no playable Victory Music; using a short visual intro."));
    }
}

void UCryptVictoryWidget::IntroAudioFinished()
{
    bIntroFinished = true;
}

void UCryptVictoryWidget::EndingAudioFinished()
{
    if (bLoopEndingMusic && !bActionInProgress && bInputLocked)
    {
        // Avoid reentrant playback from the audio-finished delegate.
        bReplayEndingRequested = true;
        NextEndingReplay = FPlatformTime::Seconds() + 0.10;
    }
}

bool UCryptVictoryWidget::UpdateSequence(float DeltaSeconds)
{
    if (!bInputLocked || bActionInProgress || !IsInViewport())
        return false;

    const double Now = FPlatformTime::Seconds();
    if (!bMenuRevealed && (bIntroFinished || Now >= IntroDeadline))
        RevealFinalMenu();

    if (bMenuRevealed && !bMenuReady)
    {
        const float Alpha = FMath::Clamp(static_cast<float>((Now - RevealStart) / 0.65), 0.f, 1.f);
        if (FinalLayer)
            FinalLayer->SetRenderOpacity(Alpha);
        if (Alpha >= 1.f)
            EnableMenuInput();
    }

    if (bReplayEndingRequested && Now >= NextEndingReplay)
    {
        bReplayEndingRequested = false;
        if (EndingAudio && !EndingAudio->IsPlaying())
            EndingAudio->Play();
    }
    return true;
}

void UCryptVictoryWidget::RevealFinalMenu()
{
    if (bMenuRevealed)
        return;
    bMenuRevealed = true;
    RevealStart = FPlatformTime::Seconds();

    // Even if the fallback timer fired, the fanfare cannot overlap the ending.
    if (IntroAudio)
    {
        IntroAudio->OnAudioFinished.RemoveDynamic(this, &UCryptVictoryWidget::IntroAudioFinished);
        IntroAudio->Stop();
        IntroAudio->DestroyComponent();
        IntroAudio = nullptr;
    }

    if (IntroTitle)
        IntroTitle->SetVisibility(ESlateVisibility::Collapsed);
    if (FinalLayer)
    {
        FinalLayer->SetRenderOpacity(0.f);
        FinalLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
    }

    EndingAudio = CreateMenuAudio(EndingSound.Get(), EndingVolume);
    if (EndingAudio)
    {
        if (bLoopEndingMusic)
            EndingAudio->OnAudioFinished.AddUniqueDynamic(this, &UCryptVictoryWidget::EndingAudioFinished);
        EndingAudio->Play();
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("CryptWin: no playable Game Win Music assigned."));
    }
}

void UCryptVictoryWidget::EnableMenuInput()
{
    bMenuReady = true;
    if (IntroLayer)
        IntroLayer->SetVisibility(ESlateVisibility::Collapsed);
    if (FinalLayer)
        FinalLayer->SetVisibility(ESlateVisibility::Visible);

    APlayerController* PC = GetOwningPlayer();
    UWorld* World = GetWorld();
    if (!PC || !World)
        return;
    FInputModeUIOnly Mode;
    UButton* FocusButton = World->GetNetMode() == NM_Client ? QuitButton.Get() : RestartButton.Get();
    if (FocusButton)
        Mode.SetWidgetToFocus(FocusButton->TakeWidget());
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);
    PC->bShowMouseCursor = true;
}

void UCryptVictoryWidget::StopSequence()
{
    if (SequenceTickerHandle.IsValid())
    {
        FTSTicker::GetCoreTicker().RemoveTicker(SequenceTickerHandle);
        SequenceTickerHandle.Reset();
    }
    bReplayEndingRequested = false;

    if (IntroAudio)
    {
        IntroAudio->OnAudioFinished.RemoveDynamic(this, &UCryptVictoryWidget::IntroAudioFinished);
        IntroAudio->Stop();
        IntroAudio->DestroyComponent();
        IntroAudio = nullptr;
    }
    if (EndingAudio)
    {
        EndingAudio->OnAudioFinished.RemoveDynamic(this, &UCryptVictoryWidget::EndingAudioFinished);
        EndingAudio->Stop();
        EndingAudio->DestroyComponent();
        EndingAudio = nullptr;
    }
}

void UCryptVictoryWidget::RestoreInput()
{
    if (!bInputLocked)
        return;

    bInputLocked = false;
    if (bPausedByVictory)
    {
        if (UWorld* World = GetWorld())
            UGameplayStatics::SetGamePaused(World, false);
        bPausedByVictory = false;
    }

    if (APlayerController* PC = GetOwningPlayer())
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor = false;
    }
}

void UCryptVictoryWidget::NativeDestruct()
{
    StopSequence();
    if (RestartButton)
        RestartButton->OnClicked.RemoveDynamic(
            this, &UCryptVictoryWidget::RestartClicked);
    if (QuitButton)
        QuitButton->OnClicked.RemoveDynamic(
            this, &UCryptVictoryWidget::QuitClicked);

    if (TearDownHandle.IsValid())
    {
        FWorldDelegates::OnWorldBeginTearDown.Remove(TearDownHandle);
        TearDownHandle.Reset();
    }

    RestoreInput();
    Super::NativeDestruct();
}

void UCryptVictoryWidget::OnWorldTearDown(UWorld* World)
{
    if (PresentedWorld.Get() == World)
        RemoveFromParent();
}

void UCryptVictoryWidget::RestartClicked()
{
    UWorld* World = GetWorld();
    if (!bMenuReady || bActionInProgress || !World || World->GetNetMode() == NM_Client)
        return;

    bActionInProgress = true;

    if (World->GetNetMode() == NM_Standalone)
    {
        const FName Destination = RestartMap.IsNone()
            ? FName(*UGameplayStatics::GetCurrentLevelName(World, true))
            : RestartMap;

        StopSequence();
        UGameplayStatics::SetGamePaused(World, false);
        RestoreInput();
        RemoveFromParent();
        UGameplayStatics::OpenLevel(World, Destination);
    }
    else
    {
        // The server restarts the game for all connected clients.
        const FString Destination = RestartMap.IsNone()
            ? TEXT("?Restart") : RestartMap.ToString();

        if (!World->ServerTravel(Destination))
        {
            bActionInProgress = false;
            UE_LOG(LogTemp, Warning, TEXT("Crypt victory: ServerTravel failed."));
            return;
        }

        StopSequence();
        RestoreInput();
        RemoveFromParent();
    }
}

void UCryptVictoryWidget::QuitClicked()
{
    if (!bMenuReady || bActionInProgress)
        return;

    bActionInProgress = true;
    StopSequence();

    UKismetSystemLibrary::QuitGame(
        this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

// ---------------------------------------------------------------------------
// Collectible win trigger
// ---------------------------------------------------------------------------

UCryptWinTriggerComponent::UCryptWinTriggerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);

    InitSphereRadius(85.f);
    SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    SetCollisionObjectType(ECC_WorldDynamic);
    SetCollisionResponseToAllChannels(ECR_Ignore);
    SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    SetGenerateOverlapEvents(true);

    VictoryTitle = FText::FromString(TEXT("Victory!"));
    VictoryStory = FText::FromString(
        TEXT("After making your way through the crypt, you discovered a magical golden goblet filled with an elixir of youth, worth more than any gold could buy."));
}

void UCryptWinTriggerComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!bTriggerOnOverlap)
    {
        SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    else if (GetOwner() && GetOwner()->HasAuthority())
    {
        OnComponentBeginOverlap.AddUniqueDynamic(
            this, &UCryptWinTriggerComponent::HandlePickupOverlap);

        TArray<AActor*> AlreadyOverlapping;
        GetOverlappingActors(AlreadyOverlapping, APawn::StaticClass());
        for (AActor* Actor : AlreadyOverlapping)
        {
            if (TriggerGameWin(Cast<APawn>(Actor)))
                break;
        }
    }

    if (bGameWon)
        ApplyVictoryState();
}

void UCryptWinTriggerComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    OnComponentBeginOverlap.RemoveDynamic(
        this, &UCryptWinTriggerComponent::HandlePickupOverlap);

    if (UWorld* World = GetWorld())
        World->GetTimerManager().ClearTimer(ShowScreenRetry);

    Super::EndPlay(EndPlayReason);
}

void UCryptWinTriggerComponent::HandlePickupOverlap(
    UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    if (bTriggerOnOverlap)
        TriggerGameWin(Cast<APawn>(OtherActor));
}

bool UCryptWinTriggerComponent::TriggerGameWin(APawn* CollectingPawn)
{
    AActor* Owner = GetOwner();

    // Enemy AI, physics objects, and repeat overlaps cannot win the game.
    if (!Owner || !Owner->HasAuthority() || bGameWon ||
        !IsValid(CollectingPawn) || !CollectingPawn->IsPlayerControlled())
    {
        return false;
    }

    Owner->FlushNetDormancy();
    bGameWon = true;
    ApplyVictoryState();
    Owner->ForceNetUpdate();

    UE_LOG(LogTemp, Log, TEXT("Crypt victory triggered by %s."),
        *CollectingPawn->GetName());
    return true;
}

void UCryptWinTriggerComponent::OnRep_GameWon()
{
    if (bGameWon)
        ApplyVictoryState();
}

void UCryptWinTriggerComponent::ApplyVictoryState()
{
    SetGenerateOverlapEvents(false);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Keep the actor alive for replication. Hide only the collectible.
    if (AActor* Owner = GetOwner())
    {
        if (bHideItemOnWin)
        {
            Owner->SetActorHiddenInGame(true);
            Owner->SetActorEnableCollision(false);
        }
    }

    TryShowVictoryScreen();
}

void UCryptWinTriggerComponent::TryShowVictoryScreen()
{
    UWorld* World = GetWorld();

    if (!bGameWon || !World || World->GetNetMode() == NM_DedicatedServer ||
        IsValid(VictoryWidget))
    {
        return;
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);

    if (!PC || !PC->IsLocalController())
    {
        World->GetTimerManager().SetTimer(
            ShowScreenRetry, this,
            &UCryptWinTriggerComponent::TryShowVictoryScreen, 0.25f, false);
        return;
    }

    VictoryWidget = CreateWidget<UCryptVictoryWidget>(
        PC, UCryptVictoryWidget::StaticClass());

    if (!VictoryWidget)
    {
        UE_LOG(LogTemp, Error, TEXT("Crypt victory: Could not create victory UI."));
        return;
    }

    World->GetTimerManager().ClearTimer(ShowScreenRetry);
    // Optional hook for projects that manage music through their own Blueprint.
    OnLocalVictoryStarted.Broadcast();

    if (!StopLevelMusicTag.IsNone())
    {
        // Only stop explicitly tagged components in this world (never other PIE worlds).
        TArray<TWeakObjectPtr<UAudioComponent>> TaggedMusic;
        for (TObjectIterator<UAudioComponent> It; It; ++It)
        {
            UAudioComponent* Audio = *It;
            if (!IsValid(Audio) || Audio->IsTemplate() || Audio->GetWorld() != World)
                continue;
            const AActor* AudioOwner = Audio->GetOwner();
            if (Audio->ComponentHasTag(StopLevelMusicTag) ||
                (AudioOwner && AudioOwner->ActorHasTag(StopLevelMusicTag)))
            {
                TaggedMusic.Add(TWeakObjectPtr<UAudioComponent>(Audio));
            }
        }
        for (const TWeakObjectPtr<UAudioComponent>& Audio : TaggedMusic)
            if (Audio.IsValid())
                Audio->Stop();
    }

    UTexture2D* Background = ResolveAsset(GameWinBackground.Get(),
        TEXT("/Game/CryptWin/Backgrounds/DesertVictoryDay.DesertVictoryDay"));
    USoundBase* Fanfare = ResolveAsset(VictoryMusic.Get(),
        TEXT("/Game/CryptWin/GameVictoryMusic/Victory1.Victory1"));
    USoundBase* Ending = ResolveAsset(GameWinMusic.Get(),
        TEXT("/Game/CryptWin/GameWinMusic/SeasonOfDreams.SeasonOfDreams"));

    VictoryWidget->Configure(VictoryTitle, VictoryStory, RestartMap,
        VictoryButtonWidth, VictoryButtonHeight, VictoryButtonFontSize,
        Background, Fanfare, Ending, VictoryMusicVolume, GameWinMusicVolume,
        bLoopGameWinMusic);
    VictoryWidget->Present();
}

void UCryptWinTriggerComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UCryptWinTriggerComponent, bGameWon);
}
