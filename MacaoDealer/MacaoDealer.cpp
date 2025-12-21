#include "MacaoMaster/MacaoDealer/MacaoDealer.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

AMacaoDealer::AMacaoDealer()
{
    // Set this character to call Tick() every frame.
    PrimaryActorTick.bCanEverTick = true;

    GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -89.f));
    GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
}

void AMacaoDealer::BeginPlay()
{
    Super::BeginPlay();
}

void AMacaoDealer::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AMacaoDealer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
}
