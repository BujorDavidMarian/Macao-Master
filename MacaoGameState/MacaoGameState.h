// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MacaoMaster/MacaoTypes/MacaoTypes.h"
#include "MacaoGameState.generated.h"

/**
 * 
 */

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardUpdateSignature, FMacaoCardData, NewCard);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameLogReceived, FString, Message);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMacaoStateChanged);


UCLASS()
class MACAOMASTER_API AMacaoGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    AMacaoGameState();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UPROPERTY(BlueprintAssignable, Category = "Macao Events")
    FOnMacaoStateChanged OnGameStateUpdated;

    UPROPERTY(ReplicatedUsing = OnRep_TopCard, BlueprintReadOnly, Category = "Macao Game")
    FMacaoCardData TopPileCard;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Macao Game")
    int32 CurrentPlayerTurnIndex;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Macao Game")
    APlayerState* ActivePlayerState;

    UPROPERTY(ReplicatedUsing = OnRep_ForcedSuit, BlueprintReadOnly, Category = "Macao Game")
    ECardSuit ForcedSuit = ECardSuit::None;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Macao Game")
    EMacaoGameState CurrentGameMode = EMacaoGameState::Normal;
    
    UPROPERTY(ReplicatedUsing = OnRep_AttackStack, BlueprintReadOnly, Category = "Macao Game")
    int32 CurrentAttackStack;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Macao Game")
    FMacaoCardData CardUnderMonk;

    UFUNCTION()
    void OnRep_ForcedSuit();

    UFUNCTION()
    void OnRep_AttackStack();

    UFUNCTION(BlueprintCallable)
    void ForceUpdateUI();

    UFUNCTION(BlueprintImplementableEvent, Category = "Macao Events")
    void OnTableCardChanged(FMacaoCardData NewCard);

    UPROPERTY(BlueprintAssignable, Category = "Macao Events")
    FOnCardUpdateSignature OnTopCardChangedDelegate;

    void SetTopCard(FMacaoCardData NewCard);

    UFUNCTION()
    void OnRep_TopCard();

    UFUNCTION(NetMulticast, Reliable)
    void Multicast_AddLog(const FString& LogMessage);

    UPROPERTY(BlueprintAssignable)
    FOnGameLogReceived OnGameLogReceived;

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Macao Setup")
    EMacaoLobbyMode SelectedLobbyMode = EMacaoLobbyMode::Classic;

};
