// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MacaoMaster/MacaoTypes/MacaoTypes.h"
#include "MacaoCardActor.generated.h"

UCLASS()
class MACAOMASTER_API AMacaoCardActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMacaoCardActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Card Visuals")
	UStaticMeshComponent* CardMesh;

	UPROPERTY()
	UMaterialInstanceDynamic* FrontDynamicMaterial;

	UFUNCTION(BlueprintCallable, Category = "Card Logic")
	void InitCard3D(FMacaoCardData NewData, UTexture2D* FrontTexture);

	UFUNCTION(BlueprintCallable, Category = "Card Visuals")
	void SetHighlightState(bool bIsHighlighted);

	bool IsSelected() const { return bIsSelectedTarget; }

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Card Visuals")
	UMaterialInterface* HighlightOverlayMaterial;

	bool bIsSelectedTarget = false;

	// Place in the fan, relative to the hand the card is attached to. Offset is in world units.
	FVector FanOffset = FVector::ZeroVector;
	FRotator FanRotation = FRotator::ZeroRotator;

	// False for cards that aren't in a hand, such as the table pile.
	bool bHasFanTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card Animation")
	float SelectionLiftHeight = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card Animation")
	float AnimationSpeed = 25.0f;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	void SetSelectedState(bool bIsSelected);

	void SetFanTarget(const FVector& NewOffset, const FRotator& NewRotation);

};
