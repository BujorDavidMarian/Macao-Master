// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/ArrowComponent.h" 
#include "MacaoMonitorSpawnPoint.generated.h"

UCLASS()
class MACAOMASTER_API AMacaoMonitorSpawnPoint : public AActor
{
    GENERATED_BODY()

public:
    AMacaoMonitorSpawnPoint();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Macao Setup")
    int32 SeatIndex = 0;

protected:

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UArrowComponent* ArrowComp;
};