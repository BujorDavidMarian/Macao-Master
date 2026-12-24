// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoCharacter/MacaoCharacter.h"
#include "MacaoMaster/MacaoBombCollar/MacaoCollarBlast.h"
#include "Camera/CameraActor.h"
#include "MacaoMaster/MacaoDeckTheme/MacaoDeckTheme.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MacaoMaster/MacaoPlayerState/MacaoPlayerState.h"
#include "MacaoMaster/MacaoPlayerController/MacaoPlayerController.h"
#include "MacaoMaster/MacaoCardActor/MacaoCardActor.h"
#include "Kismet/GameplayStatics.h"           
#include "MacaoMaster/MacaoTablePile/MacaoTablePile.h" 
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/GameStateBase.h"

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


    BombCollar = CreateDefaultSubobject<UMacaoBombCollarComponent>(TEXT("BombCollar"));
    BombCollar->SetupAttachment(GetMesh());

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

    CameraRestLocation = Camera->GetRelativeLocation();

    BombCollar->FitToMesh(GetMesh());

    // The death can arrive together with the character, for example when somebody joins late.
    OnRep_Death();
}

void AMacaoCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AMacaoCharacter, LookAtLocation_Replicated);
    DOREPLIFETIME(AMacaoCharacter, Death);

}

// Called every frame
void AMacaoCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Checked here because the player state and the pawn can replicate in any order.
    if (const AMacaoPlayerState* MyPS = GetPlayerState<AMacaoPlayerState>())
    {
        BombCollar->SetLives(MyPS->CurrentLives);
    }

    if (IsDying())
    {
        // Shake the dying player's own view while they fight the collar.
        const FVector Shake = BombCollar->HasExploded() ? FVector::ZeroVector : FMath::VRand() * 0.9f;
        Camera->SetRelativeLocation(CameraRestLocation + Shake);

        if (!bDeathCameraShown && IsLocallyControlled() && BombCollar->IsDeathCameraDue()) ShowDeathCamera();
        return;
    }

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
    if (IsDying()) return;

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

void AMacaoCharacter::BeginDeath()
{
    if (!HasAuthority() || IsDying()) return;

    const AGameStateBase* GS = GetWorld()->GetGameState();

    Death.Style = FMath::RandBool() ? EMacaoDeathStyle::LeanBack : EMacaoDeathStyle::FallOnTable;
    Death.Seed = FMath::Rand();
    Death.ServerStartTime = GS ? GS->GetServerWorldTimeSeconds() : 0.0;

    // The corpse stays at the table for the rest of the match, for every player.
    bAlwaysRelevant = true;

    OnRep_Death();
    ForceNetUpdate();
}

void AMacaoCharacter::OnRep_Death()
{
    // Before BeginPlay the collar isn't on the neck yet. BeginPlay calls this again.
    if (!IsDying() || bDeathShown || !HasActorBegunPlay()) return;
    bDeathShown = true;

    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ClearVisualHand();

    const AGameStateBase* GS = GetWorld()->GetGameState();
    const float Elapsed = GS ? (float)(GS->GetServerWorldTimeSeconds() - Death.ServerStartTime) : 0.f;

    BombCollar->PlayDeath(Death.Style, Death.Seed, Elapsed);
}

void AMacaoCharacter::ShowDeathCamera()
{
    bDeathCameraShown = true;

    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;

    // In front of the character, over the table. Use the other side when something is in the way.
    const FVector Target = BombCollar->GetComponentLocation() - FVector(0.f, 0.f, 8.f);
    FVector Best = Target;
    for (const float Side : { 1.f, -1.f })
    {
        const FVector Wanted = Target + GetActorForwardVector() * 150.f + GetActorRightVector() * 70.f * Side + FVector(0.f, 0.f, 63.f);

        FHitResult Hit;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(MacaoDeathCamera), true, this);
        const bool bBlocked = AMacaoCollarBlast::TraceScenery(GetWorld(), Hit, Target, Wanted, Params);
        const FVector Reached = bBlocked ? FMath::Lerp(Target, Hit.Location, 0.9f) : Wanted;

        if (FVector::DistSquared(Target, Reached) > FVector::DistSquared(Target, Best)) Best = Reached;
        if (!bBlocked) break;
    }

    // Only exists on this player's machine.
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (ACameraActor* DeathCamera = GetWorld()->SpawnActor<ACameraActor>(Best, (Target - Best).Rotation(), SpawnParams))
    {
        DeathCamera->GetCameraComponent()->SetFieldOfView(70.f);
        DeathCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
        DeathCamera->SetLifeSpan(20.f);
        PC->SetViewTarget(DeathCamera);
    }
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
    if (PlayCardAnimation && !IsDying())
    {
        PlayAnimMontage(PlayCardAnimation);
    }
}

void AMacaoCharacter::Multicast_PlayTakeCardAnimation_Implementation()
{
    if (TakeCardAnimation && !IsDying())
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