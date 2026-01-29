// MacaoPlayerState.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MacaoMaster/MacaoTypes/MacaoTypes.h" 
#include "MacaoPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerFinishedHand, AMacaoPlayerState*, WinnerPS);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerLivesChanged, int32, NewLivesCount);

UCLASS()
class MACAOMASTER_API AMacaoPlayerState : public APlayerState
{
    GENERATED_BODY()

public:

    AMacaoPlayerState();

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Macao Setup")
    int32 SeatIndex = -1;

    UPROPERTY(BlueprintAssignable)
    FOnPlayerFinishedHand OnPlayerFinishedHandDelegate;

    void RemoveCardsByIndices(const TArray<int32>& Indices);

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // --- DATA ---

    // Mana jucatorului. 
    UPROPERTY(ReplicatedUsing = OnRep_Hand, BlueprintReadOnly, Category = "Macao | Hand")
    TArray<FMacaoCardData> Hand;

    UFUNCTION()
    void OnRep_Hand();

    // --- ACTIUNI (Server Only) ---

    void AddCardToHand(const FMacaoCardData& NewCard);

    bool RemoveCardFromHand(const FMacaoCardData& CardToRemove);


    UFUNCTION(BlueprintCallable, Category = "Macao | Hand")
    int32 GetHandSize() const { return Hand.Num(); }

    UPROPERTY(ReplicatedUsing = OnRep_SelectedIndices, BlueprintReadOnly, Category = "Macao | Hand")
    TArray<int32> SelectedIndices;

    UPROPERTY(BlueprintAssignable, Category = "Macao Events")
    FOnPlayerLivesChanged OnLivesChanged;

    UPROPERTY(ReplicatedUsing = OnRep_Lives, BlueprintReadOnly, Category = "Macao Status")
    int32 CurrentLives = 3;

    UFUNCTION()
    void OnRep_Lives();

    void DeductLife();

    bool IsEliminated() const { return CurrentLives <= 0; }

    UFUNCTION()
    void OnRep_SelectedIndices();

    bool IsCardSelected(int32 Index) const;

    void ToggleSelection(int32 Index);

    void ResetState();
};