// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoCardWidget/MacaoCardWidget.h"

void UMacaoCardWidget::InitCardData(FMacaoCardData InData)
{
    MyCardData = InData;

    OnUpdateVisuals();
}

