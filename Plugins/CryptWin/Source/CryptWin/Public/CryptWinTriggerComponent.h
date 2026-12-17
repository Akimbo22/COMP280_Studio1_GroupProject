#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/SphereComponent.h"
#include "TimerManager.h"
#include "Containers/Ticker.h"
#include "CryptWinTriggerComponent.generated.h"

class APawn;
class UButton;
class UTextBlock;
class UOverlay;
class UAudioComponent;
class USoundBase;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCryptLocalVictoryStarted);

/** Native two-stage victory presentation; no Widget Blueprint or separate map required. */
UCLASS()
class CRYPTWIN_API UCryptVictoryWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(const FText& InTitle, const FText& InStory, FName InRestartMap,
        float InButtonWidth, float InButtonHeight, int32 InButtonFontSize,
        UTexture2D* InBackground, USoundBase* InVictoryMusic,
        USoundBase* InGameWinMusic, float InVictoryVolume,
        float InGameWinVolume, bool bInLoopMusic);
    void Present();

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

private:
    FText VictoryTitle;
    FText VictoryStory;
    FName RestartMap = NAME_None;
    float MenuButtonWidth = 280.f;
    float MenuButtonHeight = 72.f;
    int32 MenuButtonFontSize = 22;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> VictoryBackground;

    UPROPERTY(Transient)
    TObjectPtr<USoundBase> IntroSound;

    UPROPERTY(Transient)
    TObjectPtr<USoundBase> EndingSound;

    UPROPERTY(Transient)
    TObjectPtr<UOverlay> IntroLayer;

    UPROPERTY(Transient)
    TObjectPtr<UOverlay> FinalLayer;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> IntroTitle;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> IntroAudio;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> EndingAudio;

    float IntroVolume = 1.f;
    float EndingVolume = 0.75f;
    bool bLoopEndingMusic = true;
    bool bIntroFinished = false;
    bool bMenuRevealed = false;
    bool bMenuReady = false;
    bool bReplayEndingRequested = false;
    bool bPausedByVictory = false;
    double IntroDeadline = 0.0;
    double RevealStart = 0.0;
    double NextEndingReplay = 0.0;
    FTSTicker::FDelegateHandle SequenceTickerHandle;

    bool UpdateSequence(float DeltaSeconds);
    void StartIntro();
    void RevealFinalMenu();
    void EnableMenuInput();
    void StopSequence();
    UAudioComponent* CreateMenuAudio(USoundBase* Sound, float Volume);

    UFUNCTION()
    void IntroAudioFinished();

    UFUNCTION()
    void EndingAudioFinished();

    UPROPERTY(Transient)
    TObjectPtr<UButton> RestartButton;

    UPROPERTY(Transient)
    TObjectPtr<UButton> QuitButton;

    TWeakObjectPtr<UWorld> PresentedWorld;
    FDelegateHandle TearDownHandle;
    bool bInputLocked = false;
    bool bActionInProgress = false;

    void RestoreInput();
    void OnWorldTearDown(UWorld* World);

    UFUNCTION()
    void RestartClicked();

    UFUNCTION()
    void QuitClicked();
};

/**
 * Attach to the golden goblet (or any collectible actor).
 * The sphere triggers on player overlap, or can be activated by an existing
 * pickup/interaction system through Trigger Game Win.
 */
UCLASS(ClassGroup=(Gameplay), BlueprintType, meta=(BlueprintSpawnableComponent, DisplayName="Crypt Win Trigger"))
class CRYPTWIN_API UCryptWinTriggerComponent : public USphereComponent
{
    GENERATED_BODY()

public:
    UCryptWinTriggerComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win")
    bool bTriggerOnOverlap = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win")
    bool bHideItemOnWin = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win")
    FText VictoryTitle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win", meta=(MultiLine=true))
    FText VictoryStory;

    // None reloads the current map. Otherwise enter a cooked map name or
    // long package path, e.g. /Game/Maps/CryptEntrance.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win")
    FName RestartMap = NAME_None;

    // Change these in the trigger's Details panel without editing the widget.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Appearance",
        meta=(ClampMin="120.0", ClampMax="320.0", UIMin="120.0", UIMax="320.0"))
    float VictoryButtonWidth = 280.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Appearance",
        meta=(ClampMin="44.0", ClampMax="120.0", UIMin="44.0", UIMax="120.0"))
    float VictoryButtonHeight = 72.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Appearance",
        meta=(ClampMin="12", ClampMax="40", UIMin="12", UIMax="40"))
    int32 VictoryButtonFontSize = 22;

    // Import a PNG into the Content Browser and assign the resulting Texture2D.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Appearance")
    TObjectPtr<UTexture2D> GameWinBackground;

    // A short, NON-LOOPING victory fanfare. The final menu waits for completion.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Music")
    TObjectPtr<USoundBase> VictoryMusic;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Music")
    TObjectPtr<USoundBase> GameWinMusic;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Music", meta=(ClampMin="0.0", ClampMax="2.0"))
    float VictoryMusicVolume = 1.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Music", meta=(ClampMin="0.0", ClampMax="2.0"))
    float GameWinMusicVolume = 0.75f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Music")
    bool bLoopGameWinMusic = true;

    // Tag only the existing level music AudioComponent (or its owning actor).
    // The tagged audio is stopped locally before the fanfare starts.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Game Win|Music")
    FName StopLevelMusicTag = FName(TEXT("CryptWinStopMusic"));

    // Optional alternative: bind this event to your own music manager's Stop.
    // Runs once on each machine that displays the victory UI.
    UPROPERTY(BlueprintAssignable, Category="Game Win")
    FCryptLocalVictoryStarted OnLocalVictoryStarted;

    // Call this on the server from your existing pickup graph, before
    // removing the item. In a standalone game the local world is authoritative.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Game Win")
    bool TriggerGameWin(APawn* CollectingPawn);

    UFUNCTION(BlueprintPure, Category="Game Win")
    bool HasGameBeenWon() const { return bGameWon; }

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(ReplicatedUsing=OnRep_GameWon)
    bool bGameWon = false;

    UPROPERTY(Transient)
    TObjectPtr<UCryptVictoryWidget> VictoryWidget;

    FTimerHandle ShowScreenRetry;

    UFUNCTION()
    void OnRep_GameWon();

    UFUNCTION()
    void HandlePickupOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);

    void ApplyVictoryState();
    void TryShowVictoryScreen();
};
