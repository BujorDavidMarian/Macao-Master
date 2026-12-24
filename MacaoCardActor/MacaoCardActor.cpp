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
}


void AMacaoCardActor::SetFanTarget(const FVector& NewOffset, const FRotator& NewRotation)
{
    FanOffset = NewOffset;
    FanRotation = NewRotation;
    bHasFanTarget = true;

    SetActorRelativeRotation(FanRotation);
}

void AMacaoCardActor::SetSelectedState(bool bIsSelected)
{
    bIsSelectedTarget = bIsSelected;
}

// Called every frame
void AMacaoCardActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const USceneComponent* HandParent = RootComponent->GetAttachParent();
    if (!bHasFanTarget || !HandParent) return;

    FVector TargetLocation = FanOffset;

    if (bIsSelectedTarget)
    {
        TargetLocation += FanRotation.RotateVector(FVector::UpVector) * SelectionLiftHeight;
    }

    // Relative locations are multiplied by the parent's scale, so divide it out to keep world units.
    const FVector ParentScale = HandParent->GetComponentScale();
    if (!ParentScale.IsNearlyZero())
    {
        TargetLocation /= ParentScale.GetAbsMax();
    }

    // Move relative to the hand, so the card keeps following it while the character animates.
    const FVector CurrentLoc = RootComponent->GetRelativeLocation();
    SetActorRelativeLocation(FMath::VInterpTo(CurrentLoc, TargetLocation, DeltaTime, AnimationSpeed));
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