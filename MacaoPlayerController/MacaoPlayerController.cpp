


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
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AMacaoPlayerController::AMacaoPlayerController()
{
    static ConstructorHelpers::FClassFinder<UUserWidget> DefaultSpectatorHUD(TEXT("/Game/GameStuff/Widgets/Spectator/WBP_SpectatorHUD"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultSpectatorFilter(TEXT("/Game/GameStuff/Assets/SpectatorCam/M_SpectatorCCTV.M_SpectatorCCTV"));
    static ConstructorHelpers::FObjectFinder<USoundBase> DefaultSwitchSound(TEXT("/Game/GameStuff/Assets/SpectatorCam/S_Spectator_CamSwitch.S_Spectator_CamSwitch"));

    SpectatorHUDClass = DefaultSpectatorHUD.Class;
    SpectatorFilter = DefaultSpectatorFilter.Object;
    SpectatorSwitchSound = DefaultSwitchSound.Object;
}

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

    if (bIsLookingAtError)
    {
        FRotator CurrentRot = GetControlRotation();

        FRotator NewRot = FMath::RInterpTo(CurrentRot, TargetLookRotation, DeltaTime, 15.0f);
        SetControlRotation(NewRot);

        BaseYaw = NewRot.Yaw;
    }
}

void AMacaoPlayerController::Client_NotifyTurnStart_Implementation()
{
    CurrentHoverIndex = 0;

    LocalSelectedIndices.Empty();

    bIsInputLocked = false;

    if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn()))
    {
        MyChar->ResetAllCardsDown();

        MyChar->UpdateLocalHighlight(CurrentHoverIndex);
    }

    UE_LOG(LogTemp, Warning, TEXT("NotifyTurnStart"));
}

void AMacaoPlayerController::Client_PunishInvalidMove_Implementation()
{
    // The move was rejected and the server cleared the selection, so match it before any early return.
    LocalSelectedIndices.Empty();

    if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn()))
    {
        MyChar->ClearCardsBeingPlayed();
        MyChar->ResetAllCardsDown();
    }

    if (bIsChoosingSuit || bIsRotatingToDealer || bIsLookingAtError) return;

    TArray<AActor*> FoundMonitors;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Screen"), FoundMonitors);

    if (FoundMonitors.Num() > 0)
    {
        AActor* MonitorActor = FoundMonitors[0];

        OriginalRotation = GetControlRotation();

        FVector CameraPos = PlayerCameraManager->GetCameraLocation();
        FVector MonitorPos = MonitorActor->GetActorLocation();

        TargetLookRotation = UKismetMathLibrary::FindLookAtRotation(CameraPos, MonitorPos);

        bIsLookingAtError = true;
        bIsRotatingBack = false;

        SetIgnoreLookInput(true);
        SetIgnoreMoveInput(true);

        FTimerHandle TimerHandle_Punish;
        GetWorld()->GetTimerManager().SetTimer(TimerHandle_Punish, this, &AMacaoPlayerController::StopPunishment, 1.5f, false);

        Client_NotifyTurnStart_Implementation();

        UE_LOG(LogTemp, Warning, TEXT("Pedeapsa! Te uiti la monitor!"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Nu am gasit niciun actor cu tag-ul 'ErrorScreen' in nivel!"));
    }
}

void AMacaoPlayerController::StopPunishment()
{
    bIsLookingAtError = false;

    bIsRotatingBack = true;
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
    AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>();
    if (PS && PS->IsEliminated()) return;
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

    // The server clears the selection on a draw. After a quick select and draw that never replicates, so clear it here too.
    LocalSelectedIndices.Empty();

    if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn()))
    {
        MyChar->ResetAllCardsDown();
    }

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

    float Direction = Value.Get<float>();

    AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>();

    if (PS && PS->IsEliminated())
    {
        if (FMath::IsNearlyZero(Direction)) return;

        double CurrentTime = GetWorld()->GetTimeSeconds();

        if (CurrentTime - LastSpectatorSwitchTime > 0.3)
        {
            if (Direction > 0) Input_SpectateNext(); 
            else Input_SpectatePrev();           

            LastSpectatorSwitchTime = CurrentTime;
        }
        return; 
    }

    if (!IsMyTurn()) return;

    double CurrentTime = GetWorld()->GetTimeSeconds();
    if (CurrentTime - LastNavigationTime < NavigationCooldown) return;

    LastNavigationTime = CurrentTime;

    if (FMath::IsNearlyZero(Direction)) return;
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
    AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>();
    if (PS && PS->IsEliminated()) return;

    if (bIsInputLocked) return;
    if (!IsMyTurn()) return;

    AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn());
    if (!PS || !MyChar) return;

    if (PS->Hand.Num() > 0)
    {
        CurrentHoverIndex = FMath::Clamp(CurrentHoverIndex, 0, PS->Hand.Num() - 1);
    }
    else
    {
        CurrentHoverIndex = 0;
        return;
    }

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
    GetWorld()->GetTimerManager().SetTimer(UnlockTimer, [this]() { bIsInputLocked = false; }, 0.15f, false);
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

    if (LocalSelectedIndices.Num() > 0)
    {
        // Must come before the RPC, which runs immediately on a listen server host.
        if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(GetPawn()))
        {
            MyChar->SetCardsBeingPlayed(LocalSelectedIndices);
        }

        Server_RequestPlayCards(LocalSelectedIndices);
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


void AMacaoPlayerController::InitSpectatorCameras()
{
    SpectatorCameras.Empty();

    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActor::StaticClass(), AllActors);

    for (AActor* Actor : AllActors)
    {

        if (Actor->Tags.Num() > 0)
        {
            FString TagList = "";
            for (const FName& Tag : Actor->Tags)
            {
                TagList += Tag.ToString() + " ";
            }

            UE_LOG(LogTemp, Warning, TEXT("Actor Gasit: %s | Tags: %s"), *Actor->GetName(), *TagList);
        }

        if (Actor->ActorHasTag(FName("SpectatorCam")))
        {
            SpectatorCameras.Add(Actor);
        }
    }

    SpectatorCameras.Sort([](const AActor& A, const AActor& B) {
        return A.GetName() < B.GetName();
        });

    if (SpectatorCameras.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Spectator Mode Init: Found no cameras! Verifica Output Log mai sus sa vezi ce tag-uri ai de fapt."));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Spectator Mode Init: Found %d cameras."), SpectatorCameras.Num());
    }
}

void AMacaoPlayerController::Client_StartSpectating_Implementation()
{
    InitSpectatorCameras();
    ApplySpectatorFilter();
    ShowSpectatorHUD();

    SetIgnoreLookInput(true);
    bShowMouseCursor = false;
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);

    // Cut straight from the death camera. The timer below repeats it, because losing the pawn can reset the view.
    if (SpectatorCameras.Num() > 0) SetViewTarget(SpectatorCameras[0]);

    FTimerHandle TimerHandle_ForceCam;
    GetWorld()->GetTimerManager().SetTimer(TimerHandle_ForceCam, [this]()
        {
            if (SpectatorCameras.Num() > 0)
            {
                CurrentSpectatorIndex = 0;

                SetViewTargetWithBlend(SpectatorCameras[0], 0.0f, VTBlend_Linear, 0.0f);

                UE_LOG(LogTemp, Warning, TEXT("Spectator Camera Forced to Index 0"));
            }
        }, 0.2f, false);
}

void AMacaoPlayerController::Input_SpectateNext()
{
    SwitchSpectatorCamera(1);
}

void AMacaoPlayerController::Input_SpectatePrev()
{
    SwitchSpectatorCamera(-1);
}

void AMacaoPlayerController::SwitchSpectatorCamera(int32 Step)
{
    const int32 Count = SpectatorCameras.Num();
    if (Count < 2) return;

    CurrentSpectatorIndex = (CurrentSpectatorIndex + Step + Count) % Count;
    SetViewTargetWithBlend(SpectatorCameras[CurrentSpectatorIndex], 0.0f, VTBlend_Linear, 0.0f);

    if (SpectatorFilterInstance) SpectatorFilterInstance->SetScalarParameterValue(TEXT("SwitchTime"), GetWorld()->GetTimeSeconds());
    if (SpectatorSwitchSound) UGameplayStatics::PlaySound2D(this, SpectatorSwitchSound);
}

void AMacaoPlayerController::ApplySpectatorFilter()
{
    if (!SpectatorFilter || SpectatorFilterInstance) return;

    SpectatorFilterInstance = UMaterialInstanceDynamic::Create(SpectatorFilter, this);

    // These are this machine's own copies of the cameras, so nobody who is still playing sees the filter.
    for (AActor* Actor : SpectatorCameras)
    {
        if (UCameraComponent* Camera = Actor->FindComponentByClass<UCameraComponent>())
        {
            Camera->PostProcessSettings.AddBlendable(SpectatorFilterInstance, 1.0f);
        }
    }
}

void AMacaoPlayerController::ShowSpectatorHUD()
{
    if (!SpectatorHUDClass || SpectatorHUD) return;

    // The card hints and lives are for people who are still playing.
    TArray<UUserWidget*> Widgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UUserWidget::StaticClass(), true);
    for (UUserWidget* Widget : Widgets)
    {
        if (Widget->GetOwningPlayer() == this) Widget->SetVisibility(ESlateVisibility::Collapsed);
    }

    SpectatorHUD = CreateWidget<UUserWidget>(this, SpectatorHUDClass);
    if (SpectatorHUD) SpectatorHUD->AddToViewport();
}

// -------------------------------------------------------------------
// CHEAT SYSTEM
// -------------------------------------------------------------------

void AMacaoPlayerController::Cheat_Lose()
{
    Server_Cheat_Lose();
}

void AMacaoPlayerController::Server_Cheat_Lose_Implementation()
{
    if (AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>())
    {
        // 1. Salvam cate vieti aveam inainte (pentru debug)
        int32 OldLives = PS->CurrentLives;

        // 2. Executam scaderea
        PS->DeductLife();

        // 3. Verificam cat a ramas
        int32 NewLives = PS->CurrentLives;

        // 4. LOG CLAR IN CONSOLA
        if (OldLives != NewLives)
        {
            UE_LOG(LogTemp, Error, TEXT(">>> CHEAT SUCCESS: Life deducted! [ %d -> %d ] Lives Remaining. <<<"), OldLives, NewLives);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT(">>> CHEAT IGNORED: Player already has 0 lives (or logic failed). Lives: %d <<<"), NewLives);
        }

        // Fortam si verificarea de Game Over (optional, ca sa testezi eliminarea)
        if (AMacaoMasterGameModeBase* GM = GetWorld()->GetAuthGameMode<AMacaoMasterGameModeBase>())
        {
            if (PS->IsEliminated()) GM->EliminatePlayer(PS);

            // Daca vrei sa testezi eliminarea completa, poti decomenta linia de mai jos:
            GM->CheckGameEndCondition(); 
        }
    }
}
bool AMacaoPlayerController::Server_Cheat_Lose_Validate() { return true; }

void AMacaoPlayerController::Cheat_Die()
{
    Server_Cheat_Die();
}

void AMacaoPlayerController::Server_Cheat_Die_Implementation()
{
#if !UE_BUILD_SHIPPING
    AMacaoMasterGameModeBase* GM = GetWorld()->GetAuthGameMode<AMacaoMasterGameModeBase>();
    if (GM) GM->KillPlayer(GetPlayerState<AMacaoPlayerState>());
#endif
}
bool AMacaoPlayerController::Server_Cheat_Die_Validate() { return true; }


void AMacaoPlayerController::Cheat_Give(int32 Rank, int32 Suit)
{
    Server_Cheat_Give(Rank, Suit);
}

void AMacaoPlayerController::Server_Cheat_Give_Implementation(int32 Rank, int32 Suit)
{
    if (AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>())
    {
        // Convertim int la Enum
        ECardRank TargetRank = (ECardRank)Rank;
        ECardSuit TargetSuit = (ECardSuit)Suit;

        // Cream cartea (ID -999 ca sa stim ca e cheat)
        FMacaoCardData NewCard(TargetSuit, TargetRank, -999);

        PS->AddCardToHand(NewCard);

        UE_LOG(LogTemp, Warning, TEXT("CHEAT ACTIVATED: Generated Card %d of %d"), Rank, Suit);
    }
}
bool AMacaoPlayerController::Server_Cheat_Give_Validate(int32 Rank, int32 Suit) { return true; }


void AMacaoPlayerController::Cheat_Draw(int32 Count)
{
    Server_Cheat_Draw(Count);
}

void AMacaoPlayerController::Server_Cheat_Draw_Implementation(int32 Count)
{
    if (AMacaoMasterGameModeBase* GM = GetWorld()->GetAuthGameMode<AMacaoMasterGameModeBase>())
    {
        // Putem folosi logica existenta de Draw din GameMode, dar fortat de X ori
        AMacaoPlayerState* PS = GetPlayerState<AMacaoPlayerState>();
        if (!PS) return;

        // Accesam pachetul direct (trebuie sa fie public sau sa avem functie)
        // Daca DrawPile e protected in GameMode, e mai greu.
        // Dar putem apela ProcessDrawCard de X ori (desi aia avanseaza tura).

        // Varianta "Bruta" - generam carti random
        for (int i = 0; i < Count; i++)
        {
            // Generam o carte random
            int32 RRank = FMath::RandRange(2, 14);
            int32 RSuit = FMath::RandRange(1, 4);

            FMacaoCardData RandomCard((ECardSuit)RSuit, (ECardRank)RRank, -888);
            PS->AddCardToHand(RandomCard);
        }

        UE_LOG(LogTemp, Warning, TEXT("CHEAT ACTIVATED: Drew %d random cards"), Count);
    }
}
bool AMacaoPlayerController::Server_Cheat_Draw_Validate(int32 Count) { return true; }


// -------------------------------------------------------------------
// CHEAT SYSTEM
// -------------------------------------------------------------------

