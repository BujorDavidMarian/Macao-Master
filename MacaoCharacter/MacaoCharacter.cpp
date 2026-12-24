// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoCharacter/MacaoCharacter.h"
#include "MacaoMaster/MacaoDeckTheme/MacaoDeckTheme.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MacaoMaster/MacaoPlayerState/MacaoPlayerState.h"
#include "MacaoMaster/MacaoPlayerController/MacaoPlayerController.h"
#include "MacaoMaster/MacaoCardActor/MacaoCardActor.h"
#include "Kismet/GameplayStatics.h"           
#include "MacaoMaster/MacaoTablePile/MacaoTablePile.h" 
#include "Kismet/KismetMathLibrary.h"

// Sets default values
AMacaoCharacter::AMacaoCharacter()
{
    bReplicates = true;

    //Camera

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("PLayer Camera"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->bUsePawnControlRotation = true;

    GetMesh()->SetOwnerNoSee(false);

    HandSpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("HandSpawnPoint"));
    HandSpawnPoint->SetupAttachment(GetMesh(), TEXT("CardsSocket"));


    InteractionComp = CreateDefaultSubobject<UWidgetInteractionComponent>(TEXT("InteractionComp"));
    InteractionComp->SetupAttachment(Camera);

    InteractionComp->InteractionDistance = 100.0f;
    InteractionComp->InteractionSource = EWidgetInteractionSource::CenterScreen;
    InteractionComp->bShowDebug = false;

    bUseControllerRotationYaw = false;
    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;
}

// Called when the game starts or when spawned
void AMacaoCharacter::BeginPlay()
{
    Super::BeginPlay();

}

void AMacaoCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AMacaoCharacter, LookAtLocation_Replicated);

}

// Called every frame
void AMacaoCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (IsLocallyControlled())
    {
        FVector TraceStart = Camera->GetComponentLocation();
        // The control rotation is what the player actually sees. The camera component only copies it later in the frame.
        FVector TraceEnd = TraceStart + (GetControlRotation().Vector() * 1000.0f);

        FHitResult HitResult;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(this);

        // Our own cards are right in front of the camera, so hitting one would bend the head towards it.
        for (AMacaoCardActor* Card : SpawnedCards)
        {
            if (Card) Params.AddIgnoredActor(Card);
        }

        FVector TargetLocation;

        if (GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, Params))
        {
            TargetLocation = HitResult.ImpactPoint;
        }
        else
        {
            TargetLocation = TraceEnd;
        }

        Server_SetLookAtLocation(TargetLocation);
    }
}

void AMacaoCharacter::Server_SetLookAtLocation_Implementation(FVector NewLocation)
{
    LookAtLocation_Replicated = NewLocation;
}


void AMacaoCharacter::ClickInteract_Pressed()
{
    InteractionComp->PressPointerKey(EKeys::LeftMouseButton);
}

void AMacaoCharacter::ClickInteract_Released()
{
    InteractionComp->ReleasePointerKey(EKeys::LeftMouseButton);
}

void AMacaoCharacter::UpdateVisualHand()
{
    AMacaoPlayerState* MyPS = GetPlayerState<AMacaoPlayerState>();

    if (!MyPS || !DeckTheme || !CardActorClass || !HandSpawnPoint) return;

    int32 NumCards = MyPS->Hand.Num();

    // Compare the cards too: playing one and drawing one can arrive as a single update with the same count.
    bool bNeedFullRespawn = (SpawnedCards.Num() != NumCards) || (SpawnedHand != MyPS->Hand);

    if (bNeedFullRespawn)
    {
        for (AMacaoCardActor* Card : SpawnedCards)
        {
            if (Card) Card->Destroy();
        }
        SpawnedCards.Empty();
        SpawnedHand = MyPS->Hand;

        // The old indices point into the old hand. OnRep_SelectedIndices can't be relied on to clear them:
        // if select and play reach the server between two net updates, the client never sees a change.
        if (IsLocallyControlled())
        {
            if (AMacaoPlayerController* PC = Cast<AMacaoPlayerController>(GetController()))
            {
                PC->LocalSelectedIndices = MyPS->SelectedIndices;
            }
        }
    }

    for (int32 i = 0; i < NumCards; i++)
    {

        float CenterIndex = (float)i - ((float)(NumCards - 1) / 2.0f);

        // Relative to HandSpawnPoint. The hand moves with the animation, so a world position would go stale.
        const FRotator FanRotation(0.0f, 0.0f, CenterIndex * RotationStep);
        const FVector FanOffset(i * DepthStep, 0.0f, 0.0f);

        AMacaoCardActor* CardActor = nullptr;

        if (bNeedFullRespawn)
        {
            FActorSpawnParameters SpawnParams;
            SpawnParams.Owner = this;

            const FQuat HandQuat = HandSpawnPoint->GetComponentQuat();
            const FVector SpawnLocation = HandSpawnPoint->GetComponentLocation() + HandQuat.RotateVector(FanOffset);
            const FRotator SpawnRotation = (HandQuat * FanRotation.Quaternion()).Rotator();

            CardActor = GetWorld()->SpawnActor<AMacaoCardActor>(CardActorClass, SpawnLocation, SpawnRotation, SpawnParams);

            if (CardActor)
            {

                UTexture2D* TexToUse = nullptr;
                if (IsLocallyControlled())
                {
                    TexToUse = DeckTheme->GetTextureForCard(MyPS->Hand[i]);
                }
                else
                {
                    FMacaoCardData HiddenCardData;
                    HiddenCardData.Suit = ECardSuit::NoSee;
                    HiddenCardData.Rank = ECardRank::Joker;
                    TexToUse = DeckTheme->GetTextureForCard(HiddenCardData);
                }

                CardActor->InitCard3D(MyPS->Hand[i], TexToUse);
                CardActor->AttachToComponent(HandSpawnPoint, FAttachmentTransformRules::KeepWorldTransform);
                SpawnedCards.Add(CardActor);
            }
        }
        else
        {
            if (SpawnedCards.IsValidIndex(i))
            {
                CardActor = SpawnedCards[i];
            }
        }

        if (CardActor)
        {
            CardActor->SetFanTarget(FanOffset, FanRotation);

            bool bSelected = MyPS->IsCardSelected(i);
            CardActor->SetSelectedState(bSelected);
        }
    }
}

void AMacaoCharacter::UpdateLocalHighlight(int32 HoverIndex)
{
    for (int32 i = 0; i < SpawnedCards.Num(); i++)
    {
        AMacaoCardActor* Card = SpawnedCards[i];

        if (Card)
        {
            bool bShouldHighlight = (i == HoverIndex);

            Card->SetHighlightState(bShouldHighlight);
        }
    }
}

void AMacaoCharacter::PredictCardLift(int32 CardIndex, bool bLiftUp)
{
    if (SpawnedCards.IsValidIndex(CardIndex))
    {
        AMacaoCardActor* TargetCard = SpawnedCards[CardIndex];
        if (TargetCard)
        {
            TargetCard->SetSelectedState(bLiftUp);
        }
    }
}

bool AMacaoCharacter::IsCardVisuallyUp(int32 CardIndex)
{
    if (SpawnedCards.IsValidIndex(CardIndex))
    {
        AMacaoCardActor* Card = SpawnedCards[CardIndex];
        if (Card)
        {
            return Card->IsSelected();
        }
    }
    return false;
}

void AMacaoCharacter::Multicast_Die_Implementation()
{
    GetCharacterMovement()->DisableMovement();
    GetCharacterMovement()->StopMovementImmediately();

    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    if (GetMesh())
    {
        GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
        GetMesh()->SetSimulatePhysics(true);

        GetMesh()->AddImpulse(GetActorForwardVector() * -500.0f, NAME_None, true);
    }

    DetachFromControllerPendingDestroy();
}

void AMacaoCharacter::ClearVisualHand()
{
    for (AMacaoCardActor* CardActor : SpawnedCards)
    {
        if (CardActor && IsValid(CardActor))
        {
            CardActor->Destroy();
        }
    }
    SpawnedCards.Empty();
}

void AMacaoCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);

    if (EndPlayReason == EEndPlayReason::Destroyed || EndPlayReason == EEndPlayReason::LevelTransition)
    {
        for (AMacaoCardActor* Card : SpawnedCards)
        {
            if (Card && IsValid(Card) && !Card->IsActorBeingDestroyed())
            {
                Card->Destroy();
            }
        }
    }
    SpawnedCards.Empty();
}

void AMacaoCharacter::Multicast_PlayPlayCardAnimation_Implementation()
{
    if (PlayCardAnimation)
    {
        PlayAnimMontage(PlayCardAnimation);
    }
}

void AMacaoCharacter::Multicast_PlayTakeCardAnimation_Implementation()
{
    if (TakeCardAnimation)
    {
        PlayAnimMontage(TakeCardAnimation);
    }
}

void AMacaoCharacter::HandleGrabNotify()
{
    // If the hand was already rebuilt, the played actors are gone and there is nothing to hide.
    for (const TWeakObjectPtr<AMacaoCardActor>& Card : CardsBeingPlayed)
    {
        if (Card.IsValid())
        {
            Card->SetActorHiddenInGame(true);
        }
    }

    ClearCardsBeingPlayed();
}

void AMacaoCharacter::HandleReleaseNotify()
{
    // LocalSelectedIndices is left alone: the player may already have selected their next card.
    ClearCardsBeingPlayed();
}

void AMacaoCharacter::SetCardsBeingPlayed(const TArray<int32>& CardIndices)
{
    CardsBeingPlayed.Reset();

    for (int32 Index : CardIndices)
    {
        if (SpawnedCards.IsValidIndex(Index) && SpawnedCards[Index])
        {
            CardsBeingPlayed.Add(SpawnedCards[Index]);
        }
    }
}

void AMacaoCharacter::ClearCardsBeingPlayed()
{
    CardsBeingPlayed.Reset();
}


void AMacaoCharacter::ResetAllCardsDown()
{
    for (int32 i = 0; i < SpawnedCards.Num(); i++)
    {
        PredictCardLift(i, false);
    }
}