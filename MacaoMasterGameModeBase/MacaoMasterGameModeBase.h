// MacaoMasterGameModeBase.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MacaoTypes/MacaoTypes.h" 
#include "MacaoMasterGameModeBase.generated.h"


UCLASS()
class MACAOMASTER_API AMacaoMasterGameModeBase : public AGameModeBase
{
    GENERATED_BODY()

public:

    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

    int32 NextSeatIndex = 0;

    AMacaoMasterGameModeBase();

    virtual void BeginPlay() override;

    virtual void PostLogin(APlayerController* NewPlayer) override;

    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

    virtual void HandleSeamlessTravelPlayer(AController*& C) override;

    UFUNCTION(BlueprintCallable, Category = "Macao | GameFlow")
    void DealInitialCards();

    void ProcessCardPlay(APlayerController* RequestingPlayer, const TArray<int32>& CardIndices);

    void ProcessDrawCard(APlayerController* RequestingPlayer);

    void FinalizeSevenTurn(ECardSuit ChosenSuit);

    void CheckGameEndCondition();

    // Blows up the player's collar, then moves them to the spectator cameras. The body stays at the table.
    void EliminatePlayer(AMacaoPlayerState* EliminatedPS);

    // Takes all remaining lives from one player and nobody else, then starts a new round.
    void KillPlayer(AMacaoPlayerState* VictimPS);

    // Shared, so two reasons to restart never deal two rounds.
    FTimerHandle RoundRestartHandle;

    UFUNCTION(BlueprintImplementableEvent, Category = "Macao Events")
    void BP_OnGameOver();

protected:

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Rules")
    int32 PlayersToWaitFor = 2;

    UPROPERTY(BlueprintReadOnly, Category = "Macao | Deck")
    TArray<FMacaoCardData> DrawPile;

    UPROPERTY(BlueprintReadOnly, Category = "Macao | Deck")
    TArray<FMacaoCardData> DiscardPile;

    void InitializeDeck();
    void ShuffleDeck();

    void DebugPrintDeck();

    bool bGameHasStarted;

    FTimerHandle TimerHandle_StartGame;

    void StartGameDelayed();

    void AdvanceTurn();

    bool bRoundInProgress = false;

    void RestartGame();

    UFUNCTION()
    void OnPlayerFinishedCards(AMacaoPlayerState* WinnerPS);

    UPROPERTY(EditDefaultsOnly, Category = "Macao Setup")
    TSubclassOf<AActor> MonitorBlueprintClass;

    bool isTraveling = false;

};