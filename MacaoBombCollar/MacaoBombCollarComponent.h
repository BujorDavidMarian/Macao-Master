// MacaoBombCollarComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "MacaoMaster/MacaoBombCollar/MacaoCollarProfile.h"
#include "MacaoBombCollarComponent.generated.h"

class ACharacter;
class UAudioComponent;
class UPostProcessComponent;

UENUM(BlueprintType)
enum class EMacaoDeathStyle : uint8
{
    None,
    LeanBack,
    FallOnTable
};

// The collar on a character's neck. Purely visual: the server decides lives and deaths, every machine shows them.
UCLASS(ClassGroup = (Macao), meta = (BlueprintSpawnableComponent))
class MACAOMASTER_API UMacaoBombCollarComponent : public UStaticMeshComponent
{
    GENERATED_BODY()

public:

    UMacaoBombCollarComponent();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bomb Collar")
    TObjectPtr<UMacaoCollarProfile> Profile;

    // Attaches the collar to this mesh, using the fit for its skeletal mesh. Call again after swapping the character model.
    UFUNCTION(BlueprintCallable, Category = "Bomb Collar")
    void FitToMesh(USkeletalMeshComponent* CharacterMesh);

    UFUNCTION(BlueprintCallable, Category = "Bomb Collar")
    void SetLives(int32 NewLives);

    // Elapsed is how long ago the death started on the server, so late joiners go straight to the corpse.
    void PlayDeath(EMacaoDeathStyle Style, int32 Seed, float Elapsed);

    UFUNCTION(BlueprintPure, Category = "Bomb Collar")
    bool HasExploded() const { return bExploded; }

    float GetStruggleDuration() const { return Profile ? Profile->StruggleDuration : 0.f; }

    float GetDeathDuration() const { return Profile ? Profile->StruggleDuration + Profile->DeathCameraHold : 0.f; }

    bool IsDeathCameraDue() const { return Profile && DeathStyle != EMacaoDeathStyle::None && DeathTime >= Profile->StruggleDuration - Profile->DeathCameraLead; }

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // Custom stencil value that marks corpses for the pixelation material.
    static constexpr int32 CorpseStencil = 77;

private:

    void UpdateLights(float DeltaTime);
    void SetLight(int32 Index, bool bOn);
    void SetAlarm(bool bOn);
    void Explode(bool bWithEffects);
    void PlayBodyAnim(UAnimSequenceBase* Anim, float StartAt);
    void UpdateCorpse(float DeltaTime);
    FTransform ToBoneSpace(FName Bone, const FTransform& Offset) const;

    UPROPERTY()
    TObjectPtr<USkeletalMeshComponent> BodyMesh;

    UPROPERTY()
    TArray<TObjectPtr<UMaterialInstanceDynamic>> LifeLights;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> AlarmLight;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Stump;

    UPROPERTY()
    TObjectPtr<UPostProcessComponent> PixelEffect;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> PixelMaterial;

    UPROPERTY()
    TObjectPtr<UAudioComponent> StruggleAudio;

    FMacaoCollarFit Fit;

    int32 Lives = INDEX_NONE;
    float FlickerTime = 0.f;   // The light that was just lost flickers before it goes out.
    float AlarmTime = 0.f;
    float NextBeep = 0.f;

    EMacaoDeathStyle DeathStyle = EMacaoDeathStyle::None;
    int32 DeathSeed = 0;
    float DeathTime = 0.f;
    bool bExploded = false;
    bool bBodyLanded = false;

    FVector BodyStart = FVector::ZeroVector;
    float BodySlide = 0.f;
};
