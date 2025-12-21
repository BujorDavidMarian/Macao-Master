


#include "MacaoMaster/MacaoPlayerController/MacaoPlayerController.h"
#include "MacaoMaster/MacaoMasterGameModeBase/MacaoMasterGameModeBase.h"
#include "MacaoMaster/MacaoDealer/MacaoDealer.h"
#include "MacaoMaster/MacaoGameState/MacaoGameState.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/Character.h"
#include "MacaoMaster/MacaoCharacter/MacaoCharacter.h" 
#include "MacaoMaster/MacaoPlayerState/MacaoPlayerState.h"

void AMacaoPlayerController::BeginPlay()
{
    Super::BeginPlay();

    bShowMouseCursor = false;

    FRotator InitRot = GetControlRotation();

    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);

    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
    {
        if (DefaultMappingContext)
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
            UE_LOG(LogTemp, Warning, TEXT("Mapping Context ACTIVAT in Controller!"));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("CRITIC: Nu ai selectat DefaultMappingContext in BP_MacaoController!"));
        }
    }
}

void AMacaoPlayerController::OnPossess(APawn* aPawn)
{
    Super::OnPossess(aPawn);

    bCameraInitialized = false;
}

void AMacaoPlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bIsChoosingSuit || bIsRotatingToDealer)
    {
        FRotator CurrentRot = GetControlRotation();
        FRotator DesiredRot;

        if (bIsPeekingAtCards)
        {
            DesiredRot = OriginalRotation;
        }
        else
        {
            DesiredRot = TargetLookRotation;
        }

        if (!CurrentRot.Equals(DesiredRot, 1.0f))
        {
            FRotator NewRot = FMath::RInterpTo(CurrentRot, DesiredRot, DeltaTime, 10.0f);
            SetControlRotation(NewRot);

            BaseYaw = NewRot.Yaw;
        }
    }

    if (bIsRotatingBack) 
    {
        FRotator CurrentRot = GetControlRotation();

        FRotator TargetReturnRot;

        if (GetPawn())
        {
            float SeatYaw = GetPawn()->GetActorRotation().Yaw;

            TargetReturnRot = FRotator(-30.0f, SeatYaw, 0.0f);
        }
        else
        {
            TargetReturnRot = OriginalRotation;
        }

        FRotator NewRot = FMath::RInterpTo(CurrentRot, TargetReturnRot, DeltaTime, 5.0f);
        SetControlRotation(NewRot);

        if (NewRot.Equals(TargetReturnRot, 1.0f)) 
        {
            SetControlRotation(TargetReturnRot);

            bIsRotatingBack = false;

            BaseYaw = TargetReturnRot.Yaw;
            CurrentYawOffset = 0.0f; 
            CurrentPitchOffset = TargetReturnRot.Pitch;

            SetIgnoreLookInput(false);
            SetIgnoreMoveInput(false);
        }
    }
}

bool AMacaoPlayerController::IsMyTurn() const
{
    AMacaoGameState* GS = GetWorld()->GetGameState<AMacaoGameState>();
    AMacaoPlayerState* MyPS = GetPlayerState<AMacaoPlayerState>();

    if (GS && MyPS)
    {
        return (GS->ActivePlayerState == MyPS);
    }
    return false;
}

void AMacaoPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);

    if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn()))
    {
        if (IsMyTurn())
        {
            MyChar->UpdateLocalHighlight(CurrentHoverIndex);
        }
        else
        {
            MyChar->UpdateLocalHighlight(-1);
        }
    }
}

void AMacaoPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
    {
        if (LookAction)
            EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMacaoPlayerController::Input_Look);

        if (NavigateHandAction)
            EnhancedInputComponent->BindAction(NavigateHandAction, ETriggerEvent::Triggered, this, &AMacaoPlayerController::Input_NavigateHand);

        if (SelectCardAction)
            EnhancedInputComponent->BindAction(SelectCardAction, ETriggerEvent::Started, this, &AMacaoPlayerController::Input_SelectCard);

        if (PlayCardAction)
            EnhancedInputComponent->BindAction(PlayCardAction, ETriggerEvent::Started, this, &AMacaoPlayerController::Input_PlayCard);

        if (DrawCardAction)
            EnhancedInputComponent->BindAction(DrawCardAction, ETriggerEvent::Started, this, &AMacaoPlayerController::Input_DrawCard);

        if (InteractUIAction)
        {
            EnhancedInputComponent->BindAction(InteractUIAction, ETriggerEvent::Started, this, &AMacaoPlayerController::Input_Interact_Pressed);
            EnhancedInputComponent->BindAction(InteractUIAction, ETriggerEvent::Completed, this, &AMacaoPlayerController::Input_Interact_Released);
        }

        if (PeekAction)
        {
            EnhancedInputComponent->BindAction(PeekAction, ETriggerEvent::Started, this, &AMacaoPlayerController::Input_Peek_Pressed);
            EnhancedInputComponent->BindAction(PeekAction, ETriggerEvent::Completed, this, &AMacaoPlayerController::Input_Peek_Released);
        }
    }
}

void AMacaoPlayerController::Input_Peek_Pressed()
{
    if (bIsChoosingSuit)
    {
        bIsPeekingAtCards = true;
        BP_SSelector();
    }
}

void AMacaoPlayerController::Input_Peek_Released()
{
    if (bIsChoosingSuit)
    {
        bIsPeekingAtCards = false;
        BP_HSelector();
    }
}

void AMacaoPlayerController::Input_Look(const FInputActionValue& Value)
{
    if (bIsRotatingToDealer || bIsRotatingBack) return;
    if (IsLookInputIgnored()) return;

    if (!bCameraInitialized)
    {
        if (GetPawn())
        {
            BaseYaw = GetPawn()->GetActorRotation().Yaw;

            CurrentYawOffset = 0.0f;
            CurrentPitchOffset = 0.0f;

            bCameraInitialized = true;

            UE_LOG(LogTemp, Warning, TEXT("Camera Initializata! BaseYaw: %f"), BaseYaw);
        }
        else
        {
            return; 
        }
    }

    FVector2D LookInput = Value.Get<FVector2D>();

    CurrentYawOffset += LookInput.X;
    CurrentYawOffset = FMath::Clamp(CurrentYawOffset, -MaxYawDegrees, MaxYawDegrees);

    CurrentPitchOffset += -LookInput.Y;
    CurrentPitchOffset = FMath::Clamp(CurrentPitchOffset, MinPitchDegrees, MaxPitchDegrees);

    FRotator NewViewRotation;
    NewViewRotation.Yaw = BaseYaw + CurrentYawOffset;
    NewViewRotation.Pitch = CurrentPitchOffset;
    NewViewRotation.Roll = 0.0f;

    SetControlRotation(NewViewRotation);
}

void AMacaoPlayerController::Input_Interact_Pressed()
{
    if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn()))
    {
        MyChar->ClickInteract_Pressed();
    }
}

void AMacaoPlayerController::Input_Interact_Released()
{
    if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn()))
    {
        MyChar->ClickInteract_Released();
    }
}

void AMacaoPlayerController::Input_DrawCard()
{
    if (!IsMyTurn()) return;

    Server_RequestDrawCard();
}

void AMacaoPlayerController::Server_RequestDrawCard_Implementation()
{
    AMacaoMasterGameModeBase* GM = GetWorld()->GetAuthGameMode<AMacaoMasterGameModeBase>();
    if (GM)
    {
        GM->ProcessDrawCard(this);
    }
}
bool AMacaoPlayerController::Server_RequestDrawCard_Validate() { return true; }

void AMacaoPlayerController::Input_NavigateHand(const FInputActionValue& Value)
{
    if (!IsMyTurn()) return;

    double CurrentTime = GetWorld()->GetTimeSeconds();

    if (CurrentTime - LastNavigationTime < NavigationCooldown)
    {
        return;
    }

    LastNavigationTime = CurrentTime;

    float Direction = Value.Get<float>();

    //UE_LOG(LogTemp, Error, TEXT("INPUT PRIMIT: Directia este %f"), Direction);

    if (FMath::IsNearlyZero(Direction)) return;

    AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>();
    if (!PS || PS->Hand.Num() == 0) return;

    if (Direction > 0) CurrentHoverIndex++;
    else CurrentHoverIndex--;

    CurrentHoverIndex = FMath::Clamp(CurrentHoverIndex, 0, PS->Hand.Num() - 1);

    AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn());
    if (MyChar)
    {
        MyChar->UpdateLocalHighlight(CurrentHoverIndex);
    }
}


void AMacaoPlayerController::Input_SelectCard()
{
    if (bIsInputLocked) return;

    if (!IsMyTurn()) return;

    AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>();
    AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn());

    if (!PS || !MyChar) return;

    bool bIsVisuallyUp = MyChar->IsCardVisuallyUp(CurrentHoverIndex);

    bool bNewState = !bIsVisuallyUp;

    MyChar->PredictCardLift(CurrentHoverIndex, bNewState);

    if (bNewState)
    {
        if (!LocalSelectedIndices.Contains(CurrentHoverIndex))
            LocalSelectedIndices.Add(CurrentHoverIndex);
    }
    else
    {
        LocalSelectedIndices.Remove(CurrentHoverIndex);
    }

    Server_RequestToggleSelection(CurrentHoverIndex);

    bIsInputLocked = true;
    FTimerHandle UnlockTimer;

    GetWorld()->GetTimerManager().SetTimer(UnlockTimer, [this]()
        {
            bIsInputLocked = false;
        }, 0.15f, false);
}

bool AMacaoPlayerController::Server_RequestToggleSelection_Validate(int32 CardIndex)
{
    return true; 
}

void AMacaoPlayerController::Server_RequestToggleSelection_Implementation(int32 CardIndex)
{

    if (AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>())
    {
        PS->ToggleSelection(CardIndex);
    }
}

void AMacaoPlayerController::Input_PlayCard()
{
    if (!IsMyTurn()) return;

    AMacaoGameState* GS = GetWorld()->GetGameState<AMacaoGameState>();
    if (GS && GS->CurrentGameMode == EMacaoGameState::BlindFate)
    {
        UE_LOG(LogTemp, Warning, TEXT("BLIND FATE ACTIV!"));
        return; 
    }

    AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>();
    if (!PS) return;

    if (PS->SelectedIndices.Num() > 0)
    {
        Server_RequestPlayCards(PS->SelectedIndices);

    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Nicio carte selectata. Ar trebui sa trag o carte acum."));
    }
}

void AMacaoPlayerController::Server_RequestPlayCards_Implementation(const TArray<int32>& IndicesToPlay)
{
    AMacaoMasterGameModeBase* GM = GetWorld()->GetAuthGameMode<AMacaoMasterGameModeBase>();
    if (GM)
    {
        GM->ProcessCardPlay(this, IndicesToPlay);
    }
}

bool AMacaoPlayerController::Server_RequestPlayCards_Validate(const TArray<int32>& IndicesToPlay)
{
    return true;
}

void AMacaoPlayerController::Client_StartSuitSelection_Implementation()
{
    bIsChoosingSuit = true;
    bIsPeekingAtCards = false;

    bShowMouseCursor = true;
    SetInputMode(FInputModeGameAndUI());

    BP_ShowSuitSelector();

    AActor* FoundActor = UGameplayStatics::GetActorOfClass(GetWorld(), AMacaoDealer::StaticClass());

    if (FoundActor) 
    {
        SetIgnoreMoveInput(true);

        OriginalRotation = GetControlRotation();

        FVector CameraPos = PlayerCameraManager->GetCameraLocation();

        FVector DealerPos = FoundActor->GetActorLocation() + FVector(0, 0, 120);

        TargetLookRotation = UKismetMathLibrary::FindLookAtRotation(CameraPos, DealerPos);

        bIsRotatingToDealer = true;
        bIsRotatingBack = false;
    }
}

void AMacaoPlayerController::Input_ChooseSpecificSuit(int32 SuitIndex)
{
    if (!bIsChoosingSuit) return;

    ECardSuit Selected = ECardSuit::None;

    switch (SuitIndex)
    {
    case 1: Selected = ECardSuit::Hearts; break;
    case 2: Selected = ECardSuit::Diamonds; break;
    case 3: Selected = ECardSuit::Clubs; break;
    case 4: Selected = ECardSuit::Spades; break;
    default: return;
    }

    BP_HideSuitSelector(); 

    bShowMouseCursor = false;
    SetInputMode(FInputModeGameOnly());

    bIsChoosingSuit = false;
    bIsRotatingToDealer = false;
    bIsRotatingBack = true;

    Server_SendSuitChoice(Selected);
}

void AMacaoPlayerController::Server_SendSuitChoice_Implementation(ECardSuit ChosenSuit)
{
    AMacaoMasterGameModeBase* GM = GetWorld()->GetAuthGameMode<AMacaoMasterGameModeBase>();
    if (GM)
    {
        GM->FinalizeSevenTurn(ChosenSuit);
    }
}
bool AMacaoPlayerController::Server_SendSuitChoice_Validate(ECardSuit ChosenSuit) { return true; }

