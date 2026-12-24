// MacaoPlayerController.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "MacaoPlayerController.generated.h"


class UInputAction;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USoundBase;
class UUserWidget;

UCLASS()
class MACAOMASTER_API AMacaoPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AMacaoPlayerController();

    virtual void SetupInputComponent() override; 

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_RequestToggleSelection(int32 CardIndex);

    bool IsMyTurn() const;

    UFUNCTION(Client, Reliable)
    void Client_PunishInvalidMove();

    UFUNCTION(Client, Reliable)
    void Client_NotifyTurnStart();


protected:

    virtual void BeginPlay() override;

    virtual void OnPossess(APawn* aPawn) override;

    virtual void PlayerTick(float DeltaTime) override;

    bool bIsLookingAtError = false;

    void StopPunishment();

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    class UInputMappingContext* DefaultMappingContext;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* NavigateHandAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* SelectCardAction;   

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* PlayCardAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* DrawCardAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    UInputAction* InteractUIAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    class UInputAction* LookAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    class UInputAction* PeekAction;

    bool bIsPeekingAtCards = false;

    void Input_Peek_Pressed();
    void Input_Peek_Released();

    void Input_Interact_Pressed();

    void Input_Interact_Released();

    void Input_DrawCard();

    void Input_NavigateHand(const FInputActionValue& Value);

    void Input_SelectCard();

    void Input_PlayCard();

    void Input_Look(const FInputActionValue& Value);

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_RequestPlayCards(const TArray<int32>& IndicesToPlay);

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_RequestDrawCard();


    int32 CurrentHoverIndex = 0;

    double LastNavigationTime = 0.0;

    float NavigationCooldown = 0.2f;

    bool bIsInputLocked = false;

public:

    bool bIsChoosingSuit = false;

    UFUNCTION(Client, Reliable)
    void Client_StartSuitSelection();

    UFUNCTION(BlueprintCallable, Category = "Macao Input")
    void Input_ChooseSpecificSuit(int32 SuitIndex);

    TArray<int32> LocalSelectedIndices;

    UFUNCTION(BlueprintImplementableEvent, Category = "Macao UI")
    void BP_ShowSuitSelector();

    UFUNCTION(BlueprintImplementableEvent, Category = "Macao UI")
    void BP_HideSuitSelector();

    UFUNCTION(BlueprintImplementableEvent, Category = "Macao UI")
    void BP_SSelector();

    UFUNCTION(BlueprintImplementableEvent, Category = "Macao UI")
    void BP_HSelector();

protected:

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_SendSuitChoice(ECardSuit ChosenSuit);

public:
    // --- CAMERA MOVEMENT ---

    FRotator OriginalRotation;

    FRotator TargetLookRotation;

    bool bIsRotatingToDealer = false;
    bool bIsRotatingBack = false;

    virtual void Tick(float DeltaTime) override;

    bool bCameraInitialized = false;

    float BaseYaw = 0.0f;

    float CurrentYawOffset = 0.0f;
    float CurrentPitchOffset = 0.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera Limits")
    float MaxYawDegrees = 60.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera Limits")
    float MaxPitchDegrees = 40.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera Limits")
    float MinPitchDegrees = -40.0f;

protected:

    UPROPERTY()
    TArray<AActor*> SpectatorCameras;

    int32 CurrentSpectatorIndex = 0;

    void InitSpectatorCameras();

    double LastSpectatorSwitchTime = -1.0;

    // Shown instead of the game HUD while spectating.
    UPROPERTY(EditDefaultsOnly, Category = "Spectator")
    TSubclassOf<UUserWidget> SpectatorHUDClass;

    // Post process material for the spectator cameras. The scalar parameter "SwitchTime" starts its burst of static.
    UPROPERTY(EditDefaultsOnly, Category = "Spectator")
    TObjectPtr<UMaterialInterface> SpectatorFilter;

    UPROPERTY(EditDefaultsOnly, Category = "Spectator")
    TObjectPtr<USoundBase> SpectatorSwitchSound;

    UPROPERTY()
    TObjectPtr<UUserWidget> SpectatorHUD;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> SpectatorFilterInstance;

    void ApplySpectatorFilter();
    void ShowSpectatorHUD();
    void SwitchSpectatorCamera(int32 Step);

public:

    UFUNCTION(Client, Reliable)
    void Client_StartSpectating();

    void Input_SpectateNext();
    void Input_SpectatePrev();

public:
    // --- CHEAT COMMANDS (Console) ---

    // Comanda: "lose" -> Scade o viata instant
    UFUNCTION(Exec)
    void Cheat_Lose();

    // Command: Cheat_Die -> kills only you, right away, with the full collar sequence
    UFUNCTION(Exec)
    void Cheat_Die();

    // Comanda: "give <Rank> <Suit>" -> Iti da o carte anume (ex: 7 de Inima)
    // Rank: 2-14 (11=Valet, 12=Dama, 13=Popa, 14=As)
    // Suit: 1=Hearts, 2=Diamonds, 3=Clubs, 4=Spades
    UFUNCTION(Exec)
    void Cheat_Give(int32 Rank, int32 Suit);

    // Comanda: "draw <Count>" -> Trage X carti din pachet
    UFUNCTION(Exec)
    void Cheat_Draw(int32 Count);

protected:
    // --- SERVER IMPLEMENTATION (RPCs) ---

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_Cheat_Lose();

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_Cheat_Die();

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_Cheat_Give(int32 Rank, int32 Suit);

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_Cheat_Draw(int32 Count);


};