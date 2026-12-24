// MacaoCollarBlast.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MacaoCollarBlast.generated.h"

class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMacaoCollarProfile;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

// The explosion and the mess it leaves. Each machine spawns its own copy from the same seed, so it is never replicated.
UCLASS(NotPlaceable)
class MACAOMASTER_API AMacaoCollarBlast : public AActor
{
    GENERATED_BODY()

public:

    AMacaoCollarBlast();

    static AMacaoCollarBlast* Spawn(UWorld* World, UMacaoCollarProfile* InProfile, AActor* Victim, const FTransform& Collar, const FVector& Forward, int32 Seed, bool bPool, bool bWithEffects);

    // Traces against the level only. Cards, pawns and hands are looked through.
    static bool TraceScenery(UWorld* World, FHitResult& Hit, const FVector& Start, const FVector& End, FCollisionQueryParams Params);

    virtual void Tick(float DeltaTime) override;

private:

    enum class EBit : uint8 { Blood, Spark, Smoke };

    struct FBit
    {
        EBit Kind;
        int32 Instance;
        FVector Location;
        FVector Velocity;
        FRotator Rotation;
        float Size;
        float Life;
        bool bLanded = false;
    };

    struct FChunk
    {
        TWeakObjectPtr<UStaticMeshComponent> Mesh;
        FVector Velocity;
        FRotator Spin;
        int32 Bounces = 0;
        bool bLanded = false;
    };

    void SpawnBits();
    void SpawnStains(bool bPool);
    void AddBit(EBit Kind, const FVector& Velocity, float Size, float Life);
    UDecalComponent* AddStain(UMaterialInterface* Material, const FVector& Above, float Yaw, const FVector2D& Size);
    UInstancedStaticMeshComponent* MakeBitMesh(UMaterialInterface* Material, const FLinearColor& Color, float Glow);

    UPROPERTY()
    TObjectPtr<UMacaoCollarProfile> Profile;

    UPROPERTY()
    TObjectPtr<AActor> VictimActor;

    UPROPERTY()
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> BitMeshes;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Fireball;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> FireballMaterial;

    UPROPERTY()
    TObjectPtr<UPointLightComponent> Flash;

    UPROPERTY()
    TObjectPtr<UDecalComponent> Pool;

    TArray<FBit> Bits;
    TArray<FChunk> Chunks;

    FRandomStream Random;
    FVector Origin = FVector::ZeroVector;
    FVector Facing = FVector::ForwardVector;
    FVector PoolSize = FVector::ZeroVector;
    float Age = 0.f;
};
