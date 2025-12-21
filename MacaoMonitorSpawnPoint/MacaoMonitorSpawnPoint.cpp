// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoMonitorSpawnPoint/MacaoMonitorSpawnPoint.h"

AMacaoMonitorSpawnPoint::AMacaoMonitorSpawnPoint()
{
    PrimaryActorTick.bCanEverTick = false; 

    ArrowComp = CreateDefaultSubobject<UArrowComponent>(TEXT("ArrowComp"));
    RootComponent = ArrowComp;
}

