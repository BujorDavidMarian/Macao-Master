#include "MacaoMaster/MacaoBombCollar/MacaoCollarBlast.h"
#include "MacaoMaster/MacaoBombCollar/MacaoCollarProfile.h"
#include "MacaoMaster/MacaoCardActor/MacaoCardActor.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    constexpr float Gravity = -980.f;
    constexpr float FireballTime = 0.28f;
    constexpr float PoolDelay = 0.6f;
    constexpr float PoolTime = 5.f;
}

AMacaoCollarBlast::AMacaoCollarBlast()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool AMacaoCollarBlast::TraceScenery(UWorld* World, FHitResult& Hit, const FVector& Start, const FVector& End, FCollisionQueryParams Params)
{
    Params.bTraceComplex = true;

    for (int32 Try = 0; Try < 12; Try++)
    {
        if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) return false;

        const AActor* Actor = Hit.GetActor();
        if (!Actor || !(Actor->IsA<APawn>() || Actor->IsA<AMacaoCardActor>())) return true;
        Params.AddIgnoredActor(Actor);
    }
    return false;
}

AMacaoCollarBlast* AMacaoCollarBlast::Spawn(UWorld* World, UMacaoCollarProfile* InProfile, AActor* Victim, const FTransform& Collar, const FVector& Forward, int32 Seed, bool bPool, bool bWithEffects)
{
    if (!World || !InProfile || World->GetNetMode() == NM_DedicatedServer) return nullptr;

    AMacaoCollarBlast* Blast = World->SpawnActor<AMacaoCollarBlast>(StaticClass(), FTransform(Collar.GetLocation()));
    if (!Blast) return nullptr;

    Blast->Profile = InProfile;
    Blast->VictimActor = Victim;
    Blast->Random.Initialize(Seed);
    Blast->Origin = Collar.GetLocation();
    Blast->Facing = Forward.GetSafeNormal2D();

    // Stains first: they are the part that must look the same for everyone, so they get the first random numbers.
    Blast->SpawnStains(bPool);

    if (bWithEffects)
    {
        Blast->SpawnBits();

        for (UStaticMesh* ChunkMesh : InProfile->CollarChunks)
        {
            if (!ChunkMesh) continue;

            UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Blast);
            Mesh->SetStaticMesh(ChunkMesh);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetupAttachment(Blast->RootComponent);
            Mesh->SetUsingAbsoluteLocation(true);
            Mesh->SetUsingAbsoluteRotation(true);
            Mesh->SetUsingAbsoluteScale(true);
            Mesh->RegisterComponent();
            Mesh->SetWorldTransform(Collar);

            // Each piece flies towards the side of the ring it came from.
            const FVector Side = Collar.TransformVectorNoScale(ChunkMesh->GetBounds().Origin).GetSafeNormal();

            FChunk Chunk;
            Chunk.Mesh = Mesh;
            Chunk.Velocity = Side * Blast->Random.FRandRange(170.f, 300.f) + FVector(0.f, 0.f, Blast->Random.FRandRange(180.f, 330.f));
            Chunk.Spin = FRotator(Blast->Random.FRandRange(-600.f, 600.f), Blast->Random.FRandRange(-600.f, 600.f), Blast->Random.FRandRange(-600.f, 600.f));
            Blast->Chunks.Add(Chunk);
        }

        if (InProfile->ExplosionSound) UGameplayStatics::PlaySoundAtLocation(World, InProfile->ExplosionSound, Blast->Origin);
        if (InProfile->GoreSound) UGameplayStatics::PlaySoundAtLocation(World, InProfile->GoreSound, Blast->Origin);
    }
    else
    {
        Blast->Age = PoolDelay + PoolTime;
    }

    return Blast;
}

UInstancedStaticMeshComponent* AMacaoCollarBlast::MakeBitMesh(UMaterialInterface* Material, const FLinearColor& Color, float Glow)
{
    UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
    Mesh->SetStaticMesh(Profile->ParticleMesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    Mesh->SetupAttachment(RootComponent);
    Mesh->RegisterComponent();

    if (Material)
    {
        UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(Material, this);
        Dynamic->SetVectorParameterValue(TEXT("Color"), Color);
        Dynamic->SetScalarParameterValue(TEXT("Glow"), Glow);
        Mesh->SetMaterial(0, Dynamic);
    }

    BitMeshes.Add(Mesh);
    return Mesh;
}

void AMacaoCollarBlast::AddBit(EBit Kind, const FVector& Velocity, float Size, float Life)
{
    FBit Bit;
    Bit.Kind = Kind;
    Bit.Location = Origin + Velocity.GetSafeNormal() * 6.f;
    Bit.Velocity = Velocity;
    Bit.Rotation = FRotator(Random.FRandRange(0.f, 360.f), Random.FRandRange(0.f, 360.f), 0.f);
    Bit.Size = Size;
    Bit.Life = Life;
    Bit.Instance = BitMeshes[(int32)Kind]->AddInstance(FTransform(Bit.Rotation, Bit.Location, FVector(Size / 100.f)), true);
    Bits.Add(Bit);
}

void AMacaoCollarBlast::SpawnBits()
{
    if (Profile->ParticleMesh)
    {
        // Same order as EBit.
        MakeBitMesh(Profile->SolidMaterial, FLinearColor(0.2f, 0.003f, 0.003f), 0.f);
        MakeBitMesh(Profile->FireMaterial, FLinearColor(1.f, 0.4f, 0.04f), 1.6f);
        MakeBitMesh(Profile->SolidMaterial, FLinearColor(0.035f, 0.032f, 0.03f), 0.f);

        for (int32 i = 0; i < 55; i++)
        {
            // Mostly up and over the table.
            const FVector Direction = (Random.VRand() + FVector(0.f, 0.f, 0.7f) + Facing * 0.5f).GetSafeNormal();
            AddBit(EBit::Blood, Direction * Random.FRandRange(90.f, 330.f), Random.FRandRange(1.6f, 3.8f), 1000.f);
        }
        for (int32 i = 0; i < 26; i++)
        {
            AddBit(EBit::Spark, Random.VRand() * Random.FRandRange(250.f, 620.f), Random.FRandRange(0.6f, 1.6f), Random.FRandRange(0.15f, 0.5f));
        }
        for (int32 i = 0; i < 20; i++)
        {
            AddBit(EBit::Smoke, Random.VRand() * Random.FRandRange(20.f, 75.f) + FVector(0.f, 0.f, 35.f), Random.FRandRange(4.f, 10.f), Random.FRandRange(0.7f, 1.7f));
        }
    }

    if (Profile->FireballMesh && Profile->FireMaterial)
    {
        Fireball = NewObject<UStaticMeshComponent>(this);
        Fireball->SetStaticMesh(Profile->FireballMesh);
        Fireball->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Fireball->SetCastShadow(false);
        Fireball->SetupAttachment(RootComponent);
        Fireball->RegisterComponent();
        Fireball->SetWorldScale3D(FVector(0.05f));
        FireballMaterial = Fireball->CreateDynamicMaterialInstance(0, Profile->FireMaterial);
    }

    Flash = NewObject<UPointLightComponent>(this);
    Flash->SetupAttachment(RootComponent);
    Flash->SetCastShadows(false);
    Flash->SetAttenuationRadius(450.f);
    Flash->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f));
    Flash->SetIntensityUnits(ELightUnits::Candelas);
    Flash->SetIntensity(0.f);
    Flash->RegisterComponent();
}

UDecalComponent* AMacaoCollarBlast::AddStain(UMaterialInterface* Material, const FVector& Above, float Yaw, const FVector2D& Size)
{
    if (!Material) return nullptr;

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MacaoCollarStain), true, VictimActor);
    if (!TraceScenery(GetWorld(), Hit, Above, Above - FVector(0.f, 0.f, 220.f), Params)) return nullptr;

    UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(GetWorld(), Material, FVector(7.f, Size.Y, Size.X), Hit.ImpactPoint, FRotator(-90.f, Yaw, 0.f), 0.f);
    if (Decal) Decal->SetFadeScreenSize(0.f);
    return Decal;
}

void AMacaoCollarBlast::SpawnStains(bool bPool)
{
    const float FacingYaw = Facing.Rotation().Yaw;
    const FVector Right(-Facing.Y, Facing.X, 0.f);

    // One long spray across the table in front of the victim, then smaller drops around it.
    AddStain(Profile->BloodSprayDecal, Origin + Facing * 72.f, FacingYaw, FVector2D(34.f, 34.f));

    for (int32 i = 0; i < 7 && Profile->BloodSplatDecals.Num() > 0; i++)
    {
        const int32 Pick = Random.RandHelper(Profile->BloodSplatDecals.Num());
        const FVector Offset = Facing * Random.FRandRange(38.f, 115.f) + Right * Random.FRandRange(-55.f, 55.f);
        const float Size = Random.FRandRange(8.f, 15.f);
        AddStain(Profile->BloodSplatDecals[Pick], Origin + Offset, FacingYaw + 90.f * Random.RandHelper(4), FVector2D(Size, Size));
    }

    if (bPool && Profile->BloodSplatDecals.Num() > 0)
    {
        Pool = AddStain(Profile->BloodSplatDecals[0], Origin + Facing * 34.f, FacingYaw, FVector2D(24.f, 24.f));
        if (Pool)
        {
            PoolSize = Pool->DecalSize;
            Pool->DecalSize = FVector(PoolSize.X, 0.1f, 0.1f);
        }
    }
}

void AMacaoCollarBlast::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    Age += DeltaTime;

    if (Fireball)
    {
        // Few, hard steps instead of a smooth fade, like an old sprite explosion.
        const float Progress = FMath::FloorToFloat(Age / FireballTime * 5.f) / 5.f;
        Fireball->SetVisibility(Progress < 1.f);
        Fireball->SetWorldScale3D(FVector(FMath::Lerp(0.55f, 1.25f, Progress)));
        Fireball->SetWorldRotation(FRotator(Progress * 140.f, Progress * 230.f, 0.f));
        if (FireballMaterial)
        {
            FireballMaterial->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(1.f, 0.55f, 0.08f), FLinearColor(0.9f, 0.05f, 0.01f), Progress));
            FireballMaterial->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(1.6f, 0.6f, Progress));
        }
    }

    if (Flash) Flash->SetIntensity(45.f * FMath::Square(FMath::Max(0.f, 1.f - Age / 0.35f)));

    if (Pool)
    {
        const float Grow = FMath::Sqrt(FMath::Clamp((Age - PoolDelay) / PoolTime, 0.f, 1.f));
        Pool->DecalSize = FVector(PoolSize.X, FMath::Max(0.1f, PoolSize.Y * Grow), FMath::Max(0.1f, PoolSize.Z * Grow));
        Pool->MarkRenderStateDirty();
        if (Grow >= 1.f) Pool = nullptr;
    }

    bool bAnythingMoving = Pool != nullptr || Age < 1.f;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MacaoCollarBits), true, VictimActor);

    for (FBit& Bit : Bits)
    {
        if (Bit.bLanded) continue;
        bAnythingMoving = true;

        FVector Scale(Bit.Size / 100.f);
        const FVector Previous = Bit.Location;

        if (Bit.Kind == EBit::Smoke) Bit.Velocity *= FMath::Exp(-1.6f * DeltaTime);
        else Bit.Velocity.Z += Gravity * DeltaTime;

        Bit.Location += Bit.Velocity * DeltaTime;

        if (Age >= Bit.Life || Bit.Location.Z < Origin.Z - 400.f)
        {
            Bit.bLanded = true;
            Scale = FVector::ZeroVector;
        }
        else if (Bit.Kind == EBit::Blood)
        {
            FHitResult Hit;
            if (TraceScenery(GetWorld(), Hit, Previous, Bit.Location, Params))
            {
                // Splat: a flat square, lined up with the pixels of the other stains.
                Bit.bLanded = true;
                Bit.Location = Hit.ImpactPoint;
                Bit.Rotation = FRotationMatrix::MakeFromZX(Hit.ImpactNormal, Facing).Rotator();
                Scale = FVector(1.f, 1.f, 0.1f) * Bit.Size / 100.f;
            }
        }
        else
        {
            Scale *= FMath::Clamp((Bit.Life - Age) / Bit.Life * 1.6f, 0.f, 1.f);
        }

        BitMeshes[(int32)Bit.Kind]->UpdateInstanceTransform(Bit.Instance, FTransform(Bit.Rotation, Bit.Location, Scale), true, false, true);
    }

    for (UInstancedStaticMeshComponent* Mesh : BitMeshes) Mesh->MarkRenderStateDirty();

    for (FChunk& Chunk : Chunks)
    {
        UStaticMeshComponent* Mesh = Chunk.Mesh.Get();
        if (!Mesh || Chunk.bLanded) continue;
        bAnythingMoving = true;

        Chunk.Velocity.Z += Gravity * DeltaTime;

        // The mesh origin is the middle of the collar, so move the piece by its own centre.
        const FVector Centre = Mesh->Bounds.Origin;
        const FVector Step = Chunk.Velocity * DeltaTime;

        FHitResult Hit;
        if (TraceScenery(GetWorld(), Hit, Centre, Centre + Step + Step.GetSafeNormal() * 1.5f, Params))
        {
            Chunk.Velocity = Chunk.Velocity.MirrorByVector(Hit.ImpactNormal) * 0.35f;
            Chunk.Spin *= 0.4f;
            if (++Chunk.Bounces >= 4 || (Hit.ImpactNormal.Z > 0.7f && Chunk.Velocity.Size() < 45.f)) Chunk.bLanded = true;
        }
        else
        {
            const FQuat Turn = (Chunk.Spin * DeltaTime).Quaternion();
            const FVector Arm = Mesh->GetComponentLocation() - Centre;
            Mesh->SetWorldLocationAndRotation(Centre + Step + Turn.RotateVector(Arm), Turn * Mesh->GetComponentQuat());
            if (Mesh->GetComponentLocation().Z < Origin.Z - 400.f) Chunk.bLanded = true;
        }
    }

    if (!bAnythingMoving) SetActorTickEnabled(false);
}
