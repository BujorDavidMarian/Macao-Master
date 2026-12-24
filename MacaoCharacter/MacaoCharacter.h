// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/WidgetInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"
#include "MacaoMaster/MacaoTypes/MacaoTypes.h"
#include "MacaoMaster/MacaoBombCollar/MacaoBombCollarComponent.h"
#include "MacaoCharacter.generated.h"

class UMacaoDeckTheme;
class AMacaoCardActor;
class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;

// Replicated once, when the character runs out of lives. Everything the players see is built from this.
USTRUCT()
struct FMacaoDeathInfo
{
	GENERATED_BODY()

	UPROPERTY()
	EMacaoDeathStyle Style = EMacaoDeathStyle::None;

	// Same seed on every machine, so everyone sees the same blood.
	UPROPERTY()
	int32 Seed = 0;

	UPROPERTY()
	double ServerStartTime = 0.0;
};

UCLASS(config = Game)
class MACAOMASTER_API AMacaoCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AMacaoCharacter();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Animation")
	FVector GetLookAtLocation() const { return LookAtLocation_Replicated; }

protected:

	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	UWidgetInteractionComponent* InteractionComp; 

	UPROPERTY(Replicated)
	FVector LookAtLocation_Replicated;

	UFUNCTION(Server, Reliable)
	void Server_SetLookAtLocation(FVector NewLocation);

public:

	void ClickInteract_Pressed();
	void ClickInteract_Released();

	void PredictCardLift(int32 CardIndex, bool bLiftUp);

	bool IsCardVisuallyUp(int32 CardIndex);

	// Remembers the card actors that were just played, so the grab notify hides exactly those.
	void SetCardsBeingPlayed(const TArray<int32>& CardIndices);

	void ClearCardsBeingPlayed();

	// Server only. Starts the struggle; the collar explodes GetStruggleDuration() seconds later.
	void BeginDeath();

	UFUNCTION(BlueprintPure, Category = "Bomb Collar")
	bool IsDying() const { return Death.Style != EMacaoDeathStyle::None; }

	float GetStruggleDuration() const { return BombCollar ? BombCollar->GetStruggleDuration() : 0.f; }

	// Seconds from the start of the struggle until the player moves on to the spectator cameras.
	float GetDeathDuration() const { return BombCollar ? BombCollar->GetDeathDuration() : 0.f; }

	void ClearVisualHand();

	void ResetAllCardsDown();

protected:

	UPROPERTY(ReplicatedUsing = OnRep_Death)
	FMacaoDeathInfo Death;

	UFUNCTION()
	void OnRep_Death();

	bool bDeathShown = false;

	// Cuts the dying player's own view to their character, just before the blast.
	void ShowDeathCamera();

	bool bDeathCameraShown = false;

	FVector CameraRestLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bomb Collar")
	UMacaoBombCollarComponent* BombCollar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UCameraComponent* Camera;

public: 

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card Position")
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

	// The hand that SpawnedCards was built from.
	TArray<FMacaoCardData> SpawnedHand;

	// Weak, because a hand update can destroy these actors before the grab notify fires.
	TArray<TWeakObjectPtr<AMacaoCardActor>> CardsBeingPlayed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float FanRadius = 400.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float AngleStep = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float DepthStep = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Visuals | Fan Layout")
	float RotationStep = 0.1f;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;


protected:

	UPROPERTY(EditDefaultsOnly, Category = "Macao | Animation")
	UAnimMontage* PlayCardAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Macao | Animation")
	UAnimMontage* TakeCardAnimation;

public:

	UFUNCTION(BlueprintCallable)
	void HandleGrabNotify();

	UFUNCTION(BlueprintCallable)
	void HandleReleaseNotify();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayPlayCardAnimation();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayTakeCardAnimation();

};
