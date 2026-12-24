#include "MacaoMaster/MacaoBombCollar/MacaoBombCollarComponent.h"
#include "MacaoMaster/MacaoBombCollar/MacaoCollarBlast.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectIterator.h"

namespace
{
    constexpr float FlickerDuration = 0.9f;
}

UMacaoBombCollarComponent::UMacaoBombCollarComponent()
{
    PrimaryComponentTick.bCanEverTick = true;

    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    CanCharacterStepUpOn = ECB_No;

    static ConstructorHelpers::FObjectFinder<UMacaoCollarProfile> DefaultProfile(TEXT("/Game/GameStuff/Data/DATA_BombCollar.DATA_BombCollar"));
    if (DefaultProfile.Succeeded()) Profile = DefaultProfile.Object;
}

FTransform UMacaoBombCollarComponent::ToBoneSpace(FName Bone, const FTransform& Offset) const
{
    const USkeletalMesh* Asset = BodyMesh ? BodyMesh->GetSkeletalMeshAsset() : nullptr;
    if (!Asset) return Offset;

    const FReferenceSkeleton& Skeleton = Asset->GetRefSkeleton();

    FQuat BoneRotation = FQuat::Identity;
    for (int32 Index = Skeleton.FindBoneIndex(Bone); Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
    {
        BoneRotation = Skeleton.GetRefBonePose()[Index].GetRotation() * BoneRotation;
    }

    return Offset * FTransform(BoneRotation.Inverse());
}

void UMacaoBombCollarComponent::FitToMesh(USkeletalMeshComponent* CharacterMesh)
{
    BodyMesh = CharacterMesh;
    if (!Profile || !BodyMesh || !Profile->CollarMesh) return;

    Fit = Profile->GetFitFor(BodyMesh->GetSkeletalMeshAsset());

    SetStaticMesh(Profile->CollarMesh);
    AttachToComponent(BodyMesh, FAttachmentTransformRules::KeepRelativeTransform, Fit.NeckBone);
    SetRelativeTransform(ToBoneSpace(Fit.NeckBone, Fit.CollarOffset));

    LifeLights.Reset();
    AlarmLight = nullptr;

    if (Profile->LedMaterial)
    {
        for (int32 Number = 1; ; Number++)
        {
            const int32 Slot = GetMaterialIndex(*FString::Printf(TEXT("LED_%d"), Number));
            if (Slot == INDEX_NONE) break;
            LifeLights.Add(CreateDynamicMaterialInstance(Slot, Profile->LedMaterial));
        }

        const int32 AlarmSlot = GetMaterialIndex(TEXT("LED_Alarm"));
        if (AlarmSlot != INDEX_NONE) AlarmLight = CreateDynamicMaterialInstance(AlarmSlot, Profile->LedMaterial);
    }

    for (int32 i = 0; i < LifeLights.Num(); i++) SetLight(i, Lives == INDEX_NONE || i < Lives);
    SetAlarm(false);
}

void UMacaoBombCollarComponent::SetLight(int32 Index, bool bOn)
{
    if (!LifeLights.IsValidIndex(Index) || !LifeLights[Index]) return;
    LifeLights[Index]->SetVectorParameterValue(TEXT("Color"), bOn ? Profile->LedOnColor : Profile->LedOffColor);
    LifeLights[Index]->SetScalarParameterValue(TEXT("Glow"), bOn ? Profile->LedGlow : 0.f);
}

void UMacaoBombCollarComponent::SetAlarm(bool bOn)
{
    if (!AlarmLight) return;
    AlarmLight->SetVectorParameterValue(TEXT("Color"), bOn ? Profile->LedOnColor : Profile->LedOffColor);
    AlarmLight->SetScalarParameterValue(TEXT("Glow"), bOn ? Profile->LedGlow : 0.f);
}

void UMacaoBombCollarComponent::SetLives(int32 NewLives)
{
    if (!Profile || NewLives == Lives) return;

    const bool bLostLife = Lives != INDEX_NONE && NewLives < Lives;
    Lives = NewLives;

    for (int32 i = 0; i < LifeLights.Num(); i++) SetLight(i, i < Lives);

    if (bLostLife && !bExploded)
    {
        FlickerTime = FlickerDuration;
        if (Profile->LifeLostSound) UGameplayStatics::SpawnSoundAttached(Profile->LifeLostSound, this);
    }
}

void UMacaoBombCollarComponent::UpdateLights(float DeltaTime)
{
    if (FlickerTime > 0.f)
    {
        FlickerTime -= DeltaTime;
        SetLight(Lives, FlickerTime > 0.f && FMath::Fmod(FlickerTime, 0.18f) > 0.09f);
    }

    if (DeathStyle == EMacaoDeathStyle::None)
    {
        // Slow heartbeat, twice as fast on the last life.
        const float Period = Lives == 1 ? 1.f : 2.f;
        AlarmTime = FMath::Fmod(AlarmTime + DeltaTime, Period);
        SetAlarm(AlarmTime < 0.12f);
        return;
    }

    AlarmTime -= DeltaTime;
    if (DeathTime >= NextBeep)
    {
        const float Progress = FMath::Clamp(DeathTime / FMath::Max(Profile->StruggleDuration, 0.1f), 0.f, 1.f);
        const float Interval = FMath::Lerp(0.42f, 0.07f, Progress);
        NextBeep = DeathTime + Interval;
        AlarmTime = Interval * 0.5f;
        if (Profile->BeepSound) UGameplayStatics::SpawnSoundAttached(Profile->BeepSound, this, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, 0.8f, 1.f + Progress * 0.35f);
    }
    SetAlarm(AlarmTime > 0.f);
}

void UMacaoBombCollarComponent::PlayBodyAnim(UAnimSequenceBase* Anim, float StartAt)
{
    UAnimInstance* Instance = BodyMesh ? BodyMesh->GetAnimInstance() : nullptr;
    if (!Anim || !Instance) return;

    if (UAnimMontage* Montage = Instance->PlaySlotAnimationAsDynamicMontage(Anim, Fit.AnimSlot, 0.12f, 0.1f))
    {
        // Hold the last frame: a corpse must not get back up. The running instance has its own copy of this flag.
        if (FAnimMontageInstance* Running = Instance->GetActiveInstanceForMontage(Montage)) Running->bEnableAutoBlendOut = false;
        Instance->Montage_SetPosition(Montage, FMath::Clamp(StartAt, 0.f, FMath::Max(0.f, Montage->GetPlayLength() - 0.01f)));
    }
}

void UMacaoBombCollarComponent::PlayDeath(EMacaoDeathStyle Style, int32 Seed, float Elapsed)
{
    if (DeathStyle != EMacaoDeathStyle::None || Style == EMacaoDeathStyle::None || !Profile || !BodyMesh) return;

    DeathStyle = Style;
    DeathSeed = Seed;
    DeathTime = FMath::Max(0.f, Elapsed);
    NextBeep = DeathTime;
    SetLives(0);

    // The body has to keep animating on a dedicated or minimized host too, so the pose is right when somebody looks.
    BodyMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

    if (DeathTime < Profile->StruggleDuration)
    {
        PlayBodyAnim(Fit.StruggleAnim, DeathTime);
        if (Profile->StruggleSound) StruggleAudio = UGameplayStatics::SpawnSoundAttached(Profile->StruggleSound, this, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, DeathTime);
    }
}

void UMacaoBombCollarComponent::Explode(bool bWithEffects)
{
    bExploded = true;

    if (StruggleAudio) StruggleAudio->Stop();

    AActor* Owner = GetOwner();
    const FVector Forward = Owner->GetActorForwardVector();
    const float SinceBlast = DeathTime - Profile->StruggleDuration;

    AMacaoCollarBlast::Spawn(GetWorld(), Profile, Owner, GetComponentTransform(), Forward, DeathSeed, DeathStyle == EMacaoDeathStyle::FallOnTable, bWithEffects);

    SetVisibility(false);
    BodyMesh->HideBoneByName(Fit.HeadBone, PBO_None);

    if (Profile->StumpMesh)
    {
        Stump = NewObject<UStaticMeshComponent>(Owner);
        Stump->SetStaticMesh(Profile->StumpMesh);
        Stump->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Stump->SetupAttachment(BodyMesh, Fit.NeckBone);
        Stump->SetRelativeTransform(ToBoneSpace(Fit.NeckBone, Fit.StumpOffset));
        Stump->SetRenderCustomDepth(true);
        Stump->SetCustomDepthStencilValue(CorpseStencil);
        Stump->RegisterComponent();
    }

    BodyStart = BodyMesh->GetRelativeLocation();

    if (DeathStyle == EMacaoDeathStyle::FallOnTable)
    {
        PlayBodyAnim(Fit.FallOnTableAnim, SinceBlast);

        // Seats are not all the same distance from the table, so slide the body until it reaches the edge.
        FHitResult Hit;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(MacaoCollarTable), true, Owner);
        const FVector Start = BodyMesh->GetComponentLocation() + FVector(0.f, 0.f, 90.f);
        if (AMacaoCollarBlast::TraceScenery(GetWorld(), Hit, Start, Start + Forward * 130.f, Params))
        {
            BodySlide = FMath::Clamp(Hit.Distance - Fit.FallTableDistance, -6.f, 24.f);
        }
    }
    else
    {
        PlayBodyAnim(Fit.LeanBackAnim, SinceBlast);
    }

    BodyMesh->SetRenderCustomDepth(true);
    BodyMesh->SetCustomDepthStencilValue(CorpseStencil);

    if (Profile->CorpsePixelMaterial && GetNetMode() != NM_DedicatedServer)
    {
        // On for every camera, whatever the angle. The stencil limits it to the corpses, so nothing else on screen changes.
        PixelMaterial = UMaterialInstanceDynamic::Create(Profile->CorpsePixelMaterial, this);
        PixelMaterial->SetScalarParameterValue(TEXT("Strength"), 1.f);
        PixelEffect = NewObject<UPostProcessComponent>(Owner);
        PixelEffect->SetupAttachment(BodyMesh);
        PixelEffect->bUnbound = true;
        PixelEffect->Settings.AddBlendable(PixelMaterial, 1.f);
        PixelEffect->RegisterComponent();
    }
}

void UMacaoBombCollarComponent::UpdateCorpse(float DeltaTime)
{
    const float SinceBlast = DeathTime - Profile->StruggleDuration;

    if (DeathStyle == EMacaoDeathStyle::FallOnTable)
    {
        if (BodySlide != 0.f)
        {
            const float Alpha = FMath::SmoothStep(0.1f, 0.5f, SinceBlast);
            const FVector LocalForward = GetOwner()->GetActorTransform().InverseTransformVectorNoScale(GetOwner()->GetActorForwardVector());
            const FVector NewLocation = BodyStart + LocalForward * BodySlide * Alpha;
            BodyMesh->SetRelativeLocation(NewLocation);

            // Network smoothing would otherwise put the mesh back where it started.
            if (ACharacter* Character = Cast<ACharacter>(GetOwner())) Character->CacheInitialMeshOffset(NewLocation, BodyMesh->GetRelativeRotation());
            if (Alpha >= 1.f) BodySlide = 0.f;
        }

        if (!bBodyLanded && SinceBlast >= 0.5f)
        {
            bBodyLanded = true;
            if (SinceBlast < 1.f && Profile->BodyFallSound) UGameplayStatics::PlaySoundAtLocation(this, Profile->BodyFallSound, BodyMesh->GetSocketLocation(Fit.NeckBone));
        }
    }

    if (PixelMaterial)
    {
        // Keep the blocks about the same size on the body, near or far. All corpses use the nearest one's value,
        // because instances of the same post process material replace each other.
        if (const APlayerCameraManager* View = UGameplayStatics::GetPlayerCameraManager(this, 0))
        {
            float Nearest = MAX_flt;
            for (TObjectIterator<UMacaoBombCollarComponent> It; It; ++It)
            {
                if (It->bExploded && It->BodyMesh && It->GetWorld() == GetWorld()) Nearest = FMath::Min(Nearest, (float)FVector::Dist(View->GetCameraLocation(), It->BodyMesh->GetSocketLocation(It->Fit.NeckBone)));
            }
            PixelMaterial->SetScalarParameterValue(TEXT("Strength"), FMath::GetMappedRangeValueClamped(FVector2f(180.f, 450.f), FVector2f(1.f, 0.4f), Nearest));
        }
    }
}

void UMacaoBombCollarComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!Profile || !BodyMesh || !GetWorld()->IsGameWorld()) return;

    if (DeathStyle != EMacaoDeathStyle::None)
    {
        DeathTime += DeltaTime;
        // Someone who joins after the blast gets the corpse and the stains, not a second explosion.
        if (!bExploded && DeathTime >= Profile->StruggleDuration) Explode(DeathTime < Profile->StruggleDuration + 1.f);
    }

    if (bExploded) UpdateCorpse(DeltaTime);
    else UpdateLights(DeltaTime);
}
