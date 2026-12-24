// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoPlayerState/MacaoPlayerState.h"
#include "MacaoMaster/MacaoPlayerController/MacaoPlayerController.h"
#include "MacaoMaster/MacaoCharacter/MacaoCharacter.h"
#include "Net/UnrealNetwork.h" 

AMacaoPlayerState::AMacaoPlayerState()
{
    bReplicates = true;

}

void AMacaoPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AMacaoPlayerState, Hand);

    DOREPLIFETIME(AMacaoPlayerState, SelectedIndices);

    DOREPLIFETIME(AMacaoPlayerState, SeatIndex);

    DOREPLIFETIME(AMacaoPlayerState, CurrentLives);

}

void AMacaoPlayerState::AddCardToHand(const FMacaoCardData& NewCard)
{
    if (HasAuthority())
    {
        Hand.Add(NewCard);

        if (APawn* MyPawn = GetPawn())
        {
            if (AMacaoCharacter* MacaoChar = Cast<AMacaoCharacter>(MyPawn))
            {
                MacaoChar->UpdateVisualHand();
            }
        }
    }
}

bool AMacaoPlayerState::RemoveCardFromHand(const FMacaoCardData& CardToRemove)
{
    if (HasAuthority())
    {
        int32 Index = Hand.Find(CardToRemove);
        if (Index != INDEX_NONE)
        {
            Hand.RemoveAt(Index);
            return true;
        }
    }
    return false;
}

void AMacaoPlayerState::OnRep_Hand()
{
    if (APawn* MyPawn = GetPawn())
    {
        if (AMacaoCharacter* MacaoChar = Cast<AMacaoCharacter>(MyPawn))
        {
            MacaoChar->UpdateVisualHand();
        }
    }
}

bool AMacaoPlayerState::IsCardSelected(int32 Index) const
{
    return SelectedIndices.Contains(Index);
}

void AMacaoPlayerState::ToggleSelection(int32 Index)
{
    if (HasAuthority())
    {
        if (SelectedIndices.Contains(Index))
        {
            SelectedIndices.Remove(Index); 
        }
        else
        {
            SelectedIndices.Add(Index); 
        }

        OnRep_SelectedIndices();
    }
}

void AMacaoPlayerState::OnRep_SelectedIndices()
{

    if (APawn* MyPawn = GetPawn())
    {
        if (AMacaoCharacter* Char = Cast<AMacaoCharacter>(MyPawn))
        {
            Char->UpdateVisualHand();
        }
    }

    if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
    {
        if (AMacaoPlayerController* MacaoPC = Cast<AMacaoPlayerController>(PC))
        {
            MacaoPC->LocalSelectedIndices = SelectedIndices;
        }
    }
}

void AMacaoPlayerState::ResetState()
{
    if (HasAuthority())
    {
        Hand.Empty();
        SelectedIndices.Empty();

        OnRep_Hand();
        OnRep_SelectedIndices();
    }
}

void AMacaoPlayerState::RemoveCardsByIndices(const TArray<int32>& Indices)
{
    if (!HasAuthority()) return;

    for (int32 Index : Indices)
    {
        if (Hand.IsValidIndex(Index)) Hand.RemoveAt(Index);
    }

    if (Hand.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("PLAYER %s A TERMINAT CARTILE!"), *GetPlayerName());

        if (OnPlayerFinishedHandDelegate.IsBound())
        {
            OnPlayerFinishedHandDelegate.Broadcast(this);
        }
    }
}

void AMacaoPlayerState::OnRep_Lives()
{
    if (OnLivesChanged.IsBound())
    {
        OnLivesChanged.Broadcast(CurrentLives);
    }
}

void AMacaoPlayerState::DeductLife()
{
    if (HasAuthority())
    {
        CurrentLives--;
        if (CurrentLives < 0) CurrentLives = 0;

        OnRep_Lives(); 

        // Player states only replicate about once per second; the collar lights must react at once.
        ForceNetUpdate();
    }
}

