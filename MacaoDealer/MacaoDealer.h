#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/WidgetComponent.h"
#include "MacaoDealer.generated.h"

UCLASS()
class MACAOMASTER_API AMacaoDealer : public ACharacter 
{
    GENERATED_BODY()

public:
    // Sets default values for this character's properties
    AMacaoDealer();

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

public:
    // Called every frame
    virtual void Tick(float DeltaTime) override;

    // Called to bind functionality to input (nu e neaparat nevoie la NPC, dar Character o cere)
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
};