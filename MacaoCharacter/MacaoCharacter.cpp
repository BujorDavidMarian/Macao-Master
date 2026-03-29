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

	CurrentHeadYaw = 0.0f;
	CurrentHeadPitch = 0.0f;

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
        FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * 1000.0f); 

        FHitResult HitResult;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(this); 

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


// Called to bind functionality to input
void AMacaoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis("TurnCamera", this, &AMacaoCharacter::TurnCamera);
	PlayerInputComponent->BindAxis("LookUp", this, &AMacaoCharacter::LookUp);

}

void AMacaoCharacter::ClickInteract_Pressed()
{
    InteractionComp->PressPointerKey(EKeys::LeftMouseButton);
}

void AMacaoCharacter::ClickInteract_Released()
{
    InteractionComp->ReleasePointerKey(EKeys::LeftMouseButton);
}

void AMacaoCharacter::TurnCamera(float Input)
{
    CurrentHeadYaw += Input;

    CurrentHeadYaw = FMath::Clamp(CurrentHeadYaw, -MaxYawDegrees, MaxYawDegrees);

    UpdateCameraRotation();
}

void AMacaoCharacter::LookUp(float Input)
{
    CurrentHeadPitch += -Input;

    CurrentHeadPitch = FMath::Clamp(CurrentHeadPitch, MinPitchDegrees, MaxPitchDegrees);

    UpdateCameraRotation();
}

void AMacaoCharacter::UpdateCameraRotation()
{
    FRotator NewRotation = FRotator(CurrentHeadPitch, CurrentHeadYaw, 0.0f);

    Camera->SetRelativeRotation(NewRotation);
}

void AMacaoCharacter::UpdateVisualHand()
{
    AMacaoPlayerState* MyPS = GetPlayerState<AMacaoPlayerState>();

    if (!MyPS || !DeckTheme || !CardActorClass || !HandSpawnPoint) return;

    int32 NumCards = MyPS->Hand.Num();

    bool bNeedFullRespawn = (SpawnedCards.Num() != NumCards);

    if (bNeedFullRespawn)
    {
        for (AMacaoCardActor* Card : SpawnedCards)
        {
            if (Card) Card->Destroy();
        }
        SpawnedCards.Empty();
    }

    FVector HandOrigin = HandSpawnPoint->GetComponentLocation();
    FRotator HandRotation = HandSpawnPoint->GetComponentRotation();

    for (int32 i = 0; i < NumCards; i++)
    {

        float CenterIndex = (float)i - ((float)(NumCards - 1) / 2.0f);

        FRotator TargetRot = HandRotation;
        TargetRot.Roll += CenterIndex * RotationStep;

        FVector TargetPos = HandOrigin;
        TargetPos += HandSpawnPoint->GetForwardVector() * (i * DepthStep);

        AMacaoCardActor* CardActor = nullptr;

        if (bNeedFullRespawn)
        {
            FActorSpawnParameters SpawnParams;
            SpawnParams.Owner = this;

            CardActor = GetWorld()->SpawnActor<AMacaoCardActor>(CardActorClass, TargetPos, TargetRot, SpawnParams);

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
                if (CardActor) CardActor->SetActorRotation(TargetRot);
            }
        }

        if (CardActor)
        {
            CardActor->SetTargetFanLocation(TargetPos);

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
    if(TakeCardAnimation)
    {
        PlayAnimMontage(TakeCardAnimation);
	}   
}

void AMacaoCharacter::HandleGrabNotify()
{
    AMacaoPlayerController* PC = Cast<AMacaoPlayerController>(GetController());
    if (!PC || PC->LocalSelectedIndices.Num() == 0) return;

    int32 LastSelectedIndex = PC->LocalSelectedIndices.Last();

    for (int32 Index : PC->LocalSelectedIndices)
    {
        if (SpawnedCards.IsValidIndex(Index) && SpawnedCards[Index])
        {
                SpawnedCards[Index]->SetActorHiddenInGame(true);
        }
    }
}

void AMacaoCharacter::HandleReleaseNotify()
{
    TArray<AActor*> FoundPiles;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMacaoTablePile::StaticClass(), FoundPiles);

    if (FoundPiles.Num() > 0)
    {
        if (AMacaoPlayerController* PC = Cast<AMacaoPlayerController>(GetController()))
        {
            PC->LocalSelectedIndices.Empty();
        }
    }

}


void AMacaoCharacter::ResetAllCardsDown()
{
    for (int32 i = 0; i < SpawnedCards.Num(); i++)
    {
        PredictCardLift(i, false);
    }
}