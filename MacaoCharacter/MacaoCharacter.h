// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/WidgetInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "MacaoCharacter.generated.h"

class UMacaoDeckTheme;
class AMacaoCardActor;
class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;

UCLASS(config = Game)
class MACAOMASTER_API AMacaoCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AMacaoCharacter();

protected:

	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	UWidgetInteractionComponent* InteractionComp;

public:

	void ClickInteract_Pressed();
	void ClickInteract_Released();

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void PredictCardLift(int32 CardIndex, bool bLiftUp);

	bool IsCardVisuallyUp(int32 CardIndex);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_Die();

	void ClearVisualHand();

	void ResetAllCardsDown();

protected:

	UPROPERTY(EditAnywhere)
	class UCameraComponent* Camera;

	void TurnCamera(float Input);

	void LookUp(float Input);

protected:

	float CurrentHeadYaw;
	float CurrentHeadPitch;

	float MaxYawDegrees = 60.0f;   
	float MaxPitchDegrees = 60.0f; 
	float MinPitchDegrees = -60.0f;

	void UpdateCameraRotation();

public: 

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card Position")
	USceneComponent* HandSpawnPoint;

	void UpdateVisualHand();

	void UpdateLocalHighlight(int32 HoverIndex);

protected:

	UPROPERTY(EditDefaultsOnly, Category = "Macao Visuals")
	UMacaoDeckTheme* DeckTheme;

	UPROPERTY(EditDefaultsOnly, Category = "Macao Visuals")
	TSubclassOf<AMacaoCardActor> CardActorClass;

	UPROPERTY()
	TArray<AMacaoCardActor*> SpawnedCards;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float FanRadius = 400.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float AngleStep = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float DepthStep = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float RotationStep = 0.1f;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

};
