// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoCardActor/MacaoCardActor.h"

// Sets default values
AMacaoCardActor::AMacaoCardActor()
{
    PrimaryActorTick.bCanEverTick = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    SceneRoot->SetMobility(EComponentMobility::Movable);

    CardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CardMesh"));

    CardMesh->SetupAttachment(RootComponent);

    CardMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

}

// Called when the game starts or when spawned
void AMacaoCardActor::BeginPlay()
{
	Super::BeginPlay();

    BaseFanLocation = GetActorLocation();
	
}


void AMacaoCardActor::SetTargetFanLocation(FVector NewLoc)
{
    BaseFanLocation = NewLoc;
}

void AMacaoCardActor::SetSelectedState(bool bIsSelected)
{
    bIsSelectedTarget = bIsSelected;
}

// Called every frame
void AMacaoCardActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    FVector TargetLocation = BaseFanLocation;

    if (bIsSelectedTarget)
    {
        TargetLocation += GetActorUpVector() * SelectionLiftHeight;
    }

    FVector CurrentLoc = GetActorLocation();
    FVector NewLoc = FMath::VInterpTo(CurrentLoc, TargetLocation, DeltaTime, AnimationSpeed);

    SetActorLocation(NewLoc);
  
}

void AMacaoCardActor::InitCard3D(FMacaoCardData NewData, UTexture2D* FrontTexture)
{
    if (CardMesh && FrontTexture)
    {
        if (!FrontDynamicMaterial)
        {
            FrontDynamicMaterial = CardMesh->CreateAndSetMaterialInstanceDynamic(0);
        }

        if (FrontDynamicMaterial)
        {
            FrontDynamicMaterial->SetTextureParameterValue(FName("CardTexture"), FrontTexture);
        }
    }
}

void AMacaoCardActor::SetHighlightState(bool bIsHighlighted)
{
    //UE_LOG(LogTemp, Warning, TEXT("SetHighlightState APELAT pe actorul: %s cu starea: %d"), *GetName(), bIsHighlighted);

    if (CardMesh)
    {
        if (bIsHighlighted)
        {
            if (HighlightOverlayMaterial)
            {
                //UE_LOG(LogTemp, Warning, TEXT("SUCCESS: Aplic materialul %s"), *HighlightOverlayMaterial->GetName());

                CardMesh->SetOverlayMaterial(HighlightOverlayMaterial);
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("CRITIC: Variabila 'HighlightOverlayMaterial' este NULL (None)! Ai uitat sa o setezi in Blueprint!"));
            }
        }
        else
        {
            CardMesh->SetOverlayMaterial(nullptr);
        }
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("CRITIC: CardMesh este NULL!"));
    }
}
