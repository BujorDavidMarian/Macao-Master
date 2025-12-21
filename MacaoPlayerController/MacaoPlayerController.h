// MacaoPlayerController.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "MacaoPlayerController.generated.h"


class UInputAction;

UCLASS()
class MACAOMASTER_API AMacaoPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual void SetupInputComponent() override; 

    UFUNCTION(Server, Reliable, WithValidation)
    void Server_RequestToggleSelection(int32 CardIndex);

    bool IsMyTurn() const;

    UPROPERTY(BlueprintReadWrite, Category = "Selection")
    TArray<int32> LocalSelectedIndices;


protected:

    virtual void BeginPlay() override;

    virtual void OnPossess(APawn* aPawn) override;

    virtual void PlayerTick(float DeltaTime) override;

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
};