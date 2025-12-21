// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MacaoMaster/MacaoTypes/MacaoTypes.h"
#include "MacaoCardWidget.generated.h"

/**
 * 
 */
UCLASS()
class MACAOMASTER_API UMacaoCardWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, Category = "Macao Data")
    FMacaoCardData MyCardData;

    UFUNCTION(BlueprintCallable, Category = "Macao Setup")
    void InitCardData(FMacaoCardData InData);

    UFUNCTION(BlueprintImplementableEvent, Category = "Macao Visuals")
    void OnUpdateVisuals();
};
