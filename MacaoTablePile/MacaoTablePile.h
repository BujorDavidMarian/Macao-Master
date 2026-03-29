// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MacaoMaster/MacaoTypes/MacaoTypes.h" 
#include "MacaoMaster/MacaoDeckTheme/MacaoDeckTheme.h" 
#include "Components/BoxComponent.h"
#include "MacaoTablePile.generated.h"

class AMacaoCardActor;

UCLASS()
class MACAOMASTER_API AMacaoTablePile : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMacaoTablePile();

    UFUNCTION()
    void ClearTable();

    UFUNCTION(NetMulticast, Reliable)
    void MultiCast_ClearTable();

protected:

    virtual void BeginPlay() override;

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pile Visuals")
    float MaxRandomYawRotation = 40.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pile Visuals")
    float MaxRandomTiltRotation = 3.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    USceneComponent* PileSpawnPoint;

    UPROPERTY(EditDefaultsOnly, Category = "Macao Config")
    UMacaoDeckTheme* DeckTheme;

    UPROPERTY(EditDefaultsOnly, Category = "Macao Config")
    TSubclassOf<AMacaoCardActor> CardActorClass;

    UPROPERTY()
    TArray<AMacaoCardActor*> StackedCards;

    float StackZOffset = 0.2f;


public:
    UFUNCTION()
    void UpdatePileVisuals(FMacaoCardData NewCardData);

};
