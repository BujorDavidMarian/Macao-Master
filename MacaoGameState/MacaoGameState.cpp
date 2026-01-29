// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoGameState/MacaoGameState.h"
#include "Net/UnrealNetwork.h"

AMacaoGameState::AMacaoGameState()
{
    CurrentAttackStack = 0;
}

void AMacaoGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AMacaoGameState, TopPileCard);
    DOREPLIFETIME(AMacaoGameState, CurrentPlayerTurnIndex);
    DOREPLIFETIME(AMacaoGameState, ActivePlayerState); 

    DOREPLIFETIME(AMacaoGameState, CurrentGameMode);
    DOREPLIFETIME(AMacaoGameState, ForcedSuit);
    DOREPLIFETIME(AMacaoGameState, CurrentAttackStack);

    DOREPLIFETIME(AMacaoGameState, SelectedLobbyMode);
}

void AMacaoGameState::SetTopCard(FMacaoCardData NewCard)
{
    TopPileCard = NewCard;

    if (OnTopCardChangedDelegate.IsBound())
    {
        OnTopCardChangedDelegate.Broadcast(TopPileCard);
    }
}

void AMacaoGameState::OnRep_TopCard()
{
    if (OnTopCardChangedDelegate.IsBound())
    {
        OnTopCardChangedDelegate.Broadcast(TopPileCard);
    }
}

void AMacaoGameState::Multicast_AddLog_Implementation(const FString& LogMessage)
{
    if (OnGameLogReceived.IsBound())
    {
        OnGameLogReceived.Broadcast(LogMessage);
    }
}

void AMacaoGameState::OnRep_ForcedSuit()
{
    if (OnGameStateUpdated.IsBound())
    {
        OnGameStateUpdated.Broadcast();
    }
}

void AMacaoGameState::OnRep_AttackStack()
{
    if (OnGameStateUpdated.IsBound())
    {
        OnGameStateUpdated.Broadcast();
    }
}

void AMacaoGameState::ForceUpdateUI()
{
    if (OnGameStateUpdated.IsBound())
    {
        OnGameStateUpdated.Broadcast();
    }
}

