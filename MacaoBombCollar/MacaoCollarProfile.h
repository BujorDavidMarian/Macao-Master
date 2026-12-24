// MacaoCollarProfile.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MacaoCollarProfile.generated.h"

class UAnimSequenceBase;
class UMaterialInterface;
class USkeletalMesh;
class USoundBase;
class UStaticMesh;

// How the collar sits on one kind of character, and how that character dies.
USTRUCT(BlueprintType)
struct FMacaoCollarFit
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fit")
    FName NeckBone = TEXT("Neck");

    // Hidden (with everything below it) when the collar explodes.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fit")
    FName HeadBone = TEXT("Head");

    // Offset from the neck joint. Uses the character mesh's own axes (Y forward, Z up), whatever way the bone points.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fit")
    FTransform CollarOffset = FTransform(FRotator(0.f, 0.f, 15.f), FVector(0.f, 2.7f, 5.4f), FVector(0.88f));

    // Same axes as CollarOffset.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fit")
    FTransform StumpOffset = FTransform(FRotator::ZeroRotator, FVector(0.f, 1.5f, 4.5f));

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimSequenceBase> StruggleAnim;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimSequenceBase> LeanBackAnim;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimSequenceBase> FallOnTableAnim;

    // Distance from the character to the table edge that FallOnTableAnim was made for. The body slides to match the real one.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
    float FallTableDistance = 46.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
    FName AnimSlot = TEXT("DefaultSlot");
};

// Everything the bomb collar needs. Make another one of these for a different collar style.
UCLASS(BlueprintType)
class MACAOMASTER_API UMacaoCollarProfile : public UDataAsset
{
    GENERATED_BODY()

public:

    // Life lights are the material slots named LED_1, LED_2, LED_3... The rear light is LED_Alarm.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
    TObjectPtr<UStaticMesh> CollarMesh;

    // Needs a vector parameter "Color" and a scalar parameter "Glow".
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
    TObjectPtr<UMaterialInterface> LedMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
    FLinearColor LedOnColor = FLinearColor(1.f, 0.012f, 0.01f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
    FLinearColor LedOffColor = FLinearColor(0.05f, 0.012f, 0.01f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
    float LedGlow = 0.7f;

    // Used by every character that has no entry in Fits.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Characters")
    FMacaoCollarFit DefaultFit;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Characters")
    TMap<TObjectPtr<USkeletalMesh>, FMacaoCollarFit> Fits;

    // Seconds between losing the last life and the explosion.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    float StruggleDuration = 3.2f;

    // How long before the explosion the dying player's view cuts to their own character. Same as StruggleDuration = the whole struggle.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    float DeathCameraLead = 0.7f;

    // How long that view stays after the explosion, before the spectator cameras.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    float DeathCameraHold = 3.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    TObjectPtr<UStaticMesh> StumpMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    TArray<TObjectPtr<UStaticMesh>> CollarChunks;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    TObjectPtr<UStaticMesh> FireballMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    TObjectPtr<UStaticMesh> ParticleMesh;

    // Same parameters as LedMaterial. Used for the fireball, sparks, smoke and blood bits.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    TObjectPtr<UMaterialInterface> FireMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Death")
    TObjectPtr<UMaterialInterface> SolidMaterial;

    // Points away from the victim.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blood")
    TObjectPtr<UMaterialInterface> BloodSprayDecal;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blood")
    TArray<TObjectPtr<UMaterialInterface>> BloodSplatDecals;

    // Post process material with a scalar parameter "Strength". It pixelates pixels marked with CorpseStencil.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corpse")
    TObjectPtr<UMaterialInterface> CorpsePixelMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundBase> LifeLostSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundBase> BeepSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundBase> StruggleSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundBase> ExplosionSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundBase> GoreSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
    TObjectPtr<USoundBase> BodyFallSound;

    const FMacaoCollarFit& GetFitFor(const USkeletalMesh* Mesh) const;
};
