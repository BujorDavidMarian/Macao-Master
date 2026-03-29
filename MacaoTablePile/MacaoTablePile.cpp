// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoTablePile/MacaoTablePile.h"
#include "MacaoMaster/MacaoGameState/MacaoGameState.h"
#include "MacaoMaster/MacaoCardActor/MacaoCardActor.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AMacaoTablePile::AMacaoTablePile()
{
	PrimaryActorTick.bCanEverTick = false;

	PileSpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("PileSpawnPoint"));
	RootComponent = PileSpawnPoint;

    SetReplicates(true);

}

// Called when the game starts or when spawned
void AMacaoTablePile::BeginPlay()
{
    Super::BeginPlay();

    AMacaoGameState* GS = Cast<AMacaoGameState>(UGameplayStatics::GetGameState(this));
    if (GS)
    {
        GS->OnTopCardChangedDelegate.AddDynamic(this, &AMacaoTablePile::UpdatePileVisuals);

        if (GS->TopPileCard.Rank != ECardRank::None)
        {
            UpdatePileVisuals(GS->TopPileCard);
        }
    }
	
}

void AMacaoTablePile::UpdatePileVisuals(FMacaoCardData NewCardData)
{
    if (NewCardData.Rank == ECardRank::None)
    {
        return;
    }

    if (!DeckTheme || !CardActorClass || !PileSpawnPoint) return;

    FVector BaseLoc = PileSpawnPoint->GetComponentLocation();

    FVector HeightOffset = PileSpawnPoint->GetUpVector() * (StackedCards.Num() * 0.05f);

    FVector SpawnLoc = BaseLoc + HeightOffset;

    FRotator SpawnRot = PileSpawnPoint->GetComponentRotation();

    SpawnRot.Pitch = -90.0f;

    float RandomYaw = FMath::FRandRange(-MaxRandomYawRotation, MaxRandomYawRotation);
    SpawnRot.Yaw += RandomYaw;

    float RandomRoll = FMath::FRandRange(-MaxRandomTiltRotation, MaxRandomTiltRotation);
    SpawnRot.Roll += RandomRoll;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;

    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AMacaoCardActor* NewCard = GetWorld()->SpawnActor<AMacaoCardActor>(CardActorClass, SpawnLoc, SpawnRot, SpawnParams);

    if (NewCard)
    {
        NewCard->Tags.Add(FName("TableCard"));

        UTexture2D* CardTexture = DeckTheme->GetTextureForCard(NewCardData);
        NewCard->InitCard3D(NewCardData, CardTexture);

        NewCard->AttachToComponent(PileSpawnPoint, FAttachmentTransformRules::KeepWorldTransform);

        StackedCards.Add(NewCard);

        if (StackedCards.Num() > 30)
        {
            if (StackedCards[0])
            {
                StackedCards[0]->Destroy();
            }
            StackedCards.RemoveAt(0); 
        }
    }
}

void AMacaoTablePile::ClearTable()
{
    TArray<AActor*> AttachedActors;
    GetAttachedActors(AttachedActors);

    for (AActor* Child : AttachedActors)
    {
        if (Child) Child->Destroy();
    }

    StackedCards.Empty();
}

void AMacaoTablePile::MultiCast_ClearTable_Implementation()
{
    UE_LOG(LogTemp, Warning, TEXT("MultiCast: Incep curatenia "));

    ClearTable();
}

void AMacaoTablePile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (AMacaoGameState* GS = Cast<AMacaoGameState>(UGameplayStatics::GetGameState(this)))
    {
        GS->OnTopCardChangedDelegate.RemoveDynamic(this, &AMacaoTablePile::UpdatePileVisuals);
    }
    Super::EndPlay(EndPlayReason);
}

