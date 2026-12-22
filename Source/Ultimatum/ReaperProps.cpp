#include "ReaperProps.h"
#include "GameMessages.h"
#include "HeroCharacter.h"
#include "HW2Util.h"
#include "ReaperFX.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	UStaticMesh* SphereMesh()
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> F(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		return F.Object;
	}
	UStaticMesh* ConeMesh()
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> F(TEXT("/Engine/BasicShapes/Cone.Cone"));
		return F.Object;
	}
	UStaticMesh* CylinderMesh()
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> F(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		return F.Object;
	}
	void GlowPaint(UStaticMeshComponent* M, UObject* Outer, const FLinearColor& C, float Intensity)
	{
		if (UMaterialInterface* G = ReaperFX::GlowMaterial())
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(G, Outer);
			MID->SetVectorParameterValue(TEXT("Color"), C);
			MID->SetScalarParameterValue(TEXT("Intensity"), Intensity);
			M->SetMaterial(0, MID);
		}
	}
	bool IsPlayer(AActor* A)
	{
		const APawn* P = Cast<APawn>(A);
		return P && P->IsPlayerControlled();
	}
}

// ---------------------------------------------------------------- Checkpoint

ACheckpoint::ACheckpoint()
{
	PrimaryActorTick.bCanEverTick = true;
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(RootScene);
	Base->SetStaticMesh(CylinderMesh());
	Base->SetMaterial(0, HW2::BaseMaterial());
	Base->SetRelativeScale3D(FVector(0.8f, 0.8f, 0.3f));
	Base->SetRelativeLocation(FVector(0.f, 0.f, 15.f));

	Crystal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crystal"));
	Crystal->SetupAttachment(RootScene);
	Crystal->SetStaticMesh(HW2::CubeMesh());
	Crystal->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.6f));
	Crystal->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	Crystal->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootScene);
	Light->SetRelativeLocation(FVector(0.f, 0.f, 130.f));
	Light->SetAttenuationRadius(500.f);
	Light->SetIntensity(5000.f);
	Light->SetCastShadows(false);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootScene);
	Trigger->SetBoxExtent(FVector(160.f, 160.f, 150.f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void ACheckpoint::BeginPlay()
{
	Super::BeginPlay();
	HW2::Paint(Base, FLinearColor(0.08f, 0.08f, 0.1f));
	GlowPaint(Crystal, this, FLinearColor(0.2f, 0.5f, 1.f), 6.f);
	Light->SetLightColor(FLinearColor(0.2f, 0.5f, 1.f));
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ACheckpoint::OnEnter);
}

void ACheckpoint::OnEnter(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (bActivated || !IsPlayer(Other)) return;
	AHeroCharacter* Hero = Cast<AHeroCharacter>(Other);
	if (!Hero) return;
	bActivated = true;
	Hero->SetCheckpoint(GetActorLocation() + GetActorForwardVector() * 150.f + FVector(0, 0, 100.f), GetActorRotation());
	GlowPaint(Crystal, this, FLinearColor(0.2f, 1.f, 0.4f), 8.f);
	Light->SetLightColor(FLinearColor(0.2f, 1.f, 0.4f));
	ReaperFX::Burst(GetWorld(), Crystal->GetComponentLocation(), FLinearColor(0.4f, 3.f, 0.8f), 30, 400.f, 1.f, 0.05f, 300.f, 30000.f);
	ReaperFX::PlayAt(this, TEXT("SW_Checkpoint"), GetActorLocation());
	UGameMessages::Post(this, 3.f, FColor(120, 255, 160), TEXT("Чекпоинт сохранён"));
}

void ACheckpoint::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	Crystal->SetRelativeLocation(FVector(0.f, 0.f, 110.f + FMath::Sin(Clock * 2.f) * 8.f));
	Crystal->AddLocalRotation(FRotator(0.f, 60.f * DeltaSeconds, 0.f));
}

// ---------------------------------------------------------------- Torch

ATorch::ATorch()
{
	PrimaryActorTick.bCanEverTick = true;
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Pole = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pole"));
	Pole->SetupAttachment(RootScene);
	Pole->SetStaticMesh(CylinderMesh());
	Pole->SetMaterial(0, HW2::BaseMaterial());

	Bowl = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bowl"));
	Bowl->SetupAttachment(RootScene);
	Bowl->SetStaticMesh(ConeMesh());
	Bowl->SetMaterial(0, HW2::BaseMaterial());
	Bowl->SetRelativeRotation(FRotator(180.f, 0.f, 0.f));
	Bowl->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Flame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flame"));
	Flame->SetupAttachment(RootScene);
	Flame->SetStaticMesh(ConeMesh());
	Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flame->SetCastShadow(false);

	FlameCore = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlameCore"));
	FlameCore->SetupAttachment(RootScene);
	FlameCore->SetStaticMesh(SphereMesh());
	FlameCore->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FlameCore->SetCastShadow(false);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootScene);
	Light->SetAttenuationRadius(1100.f);
	Light->SetSourceRadius(20.f);
	// Оптимизация: на уровне больше 20 факелов, тени от каждого слишком дорогие (и переполняли Virtual Shadow Maps).
	Light->SetCastShadows(false);

	Embers = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Embers"));
	Embers->SetupAttachment(RootScene);
	Embers->SetStaticMesh(SphereMesh());
	Embers->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Embers->SetCastShadow(false);
	Embers->SetUsingAbsoluteScale(true);

	Crackle = CreateDefaultSubobject<UAudioComponent>(TEXT("Crackle"));
	Crackle->SetupAttachment(RootScene);
	Crackle->bAutoActivate = false;
}

void ATorch::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	const float Top = bWallMounted ? 60.f : 220.f;
	Pole->SetVisibility(true);
	Pole->SetRelativeLocation(FVector(0.f, 0.f, Top * 0.5f));
	Pole->SetRelativeScale3D(FVector(0.12f, 0.12f, Top / 100.f));
	Bowl->SetRelativeLocation(FVector(0.f, 0.f, Top + 15.f));
	Bowl->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.3f));
	Flame->SetRelativeLocation(FVector(0.f, 0.f, Top + 45.f));
	Flame->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.6f));
	FlameCore->SetRelativeLocation(FVector(0.f, 0.f, Top + 35.f));
	FlameCore->SetRelativeScale3D(FVector(0.25f));
	Light->SetRelativeLocation(FVector(0.f, 0.f, Top + 70.f));
	Embers->SetRelativeLocation(FVector(0.f, 0.f, Top + 40.f));
	HW2::Paint(Pole, FLinearColor(0.12f, 0.07f, 0.04f));
	HW2::Paint(Bowl, FLinearColor(0.05f, 0.05f, 0.05f));
}

void ATorch::BeginPlay()
{
	Super::BeginPlay();
	GlowPaint(Flame, this, FireColor, 6.f);
	GlowPaint(FlameCore, this, FLinearColor(1.f, 0.85f, 0.4f), 10.f);
	GlowPaint(Embers, this, FireColor, 12.f);
	Light->SetLightColor(FireColor);
	Clock = FMath::FRand() * 20.f;
	for (int32 i = 0; i < 10; ++i)
	{
		EmberPos.Add(FVector(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), 0.f));
		EmberAge.Add(FMath::FRand());
		Embers->AddInstance(FTransform(FRotator::ZeroRotator, EmberPos.Last(), FVector(0.025f)));
	}
	if (USoundBase* S = ReaperFX::Sound(TEXT("SW_Fire")))
	{
		Crackle->SetSound(S);
		Crackle->SetVolumeMultiplier(0.35f);
		FSoundAttenuationSettings Att;
		Att.bAttenuate = true;
		Att.bSpatialize = true;
		Att.AttenuationShapeExtents = FVector(150.f, 0.f, 0.f);
		Att.FalloffDistance = 900.f;
		Crackle->bOverrideAttenuation = true;
		Crackle->AttenuationOverrides = Att;
		Crackle->Play(FMath::FRand() * 2.f);
	}
}

void ATorch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	// Мерцание: сумма двух синусов и шум, чтобы не было ровной пульсации.
	const float N = 0.75f + 0.15f * FMath::Sin(Clock * 13.f) + 0.1f * FMath::Sin(Clock * 29.f + 1.3f) + 0.08f * FMath::PerlinNoise1D(Clock * 4.f);
	Light->SetIntensity(Brightness * N);
	const float Top = bWallMounted ? 60.f : 220.f;
	Flame->SetRelativeScale3D(FVector(0.33f + 0.04f * N, 0.33f + 0.04f * N, 0.5f + 0.25f * N));
	Flame->SetRelativeRotation(FRotator(0.f, Clock * 90.f, 0.f));
	for (int32 i = 0; i < EmberPos.Num(); ++i)
	{
		EmberAge[i] += DeltaSeconds * 0.8f;
		if (EmberAge[i] > 1.f)
		{
			EmberAge[i] = 0.f;
			EmberPos[i] = FVector(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), 0.f);
		}
		const float A = EmberAge[i];
		const FVector P = EmberPos[i] + FVector(FMath::Sin(Clock * 3.f + i) * 10.f * A, FMath::Cos(Clock * 2.f + i) * 10.f * A, A * 120.f);
		Embers->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, P, FVector(0.03f * (1.f - A) + 0.002f)), false, i == EmberPos.Num() - 1, true);
	}
	(void)Top;
}

// ---------------------------------------------------------------- ObjectiveTrigger

AObjectiveTrigger::AObjectiveTrigger()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->ShapeColor = FColor::Yellow;
}

void AObjectiveTrigger::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Box->SetBoxExtent(Extent);
}

void AObjectiveTrigger::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &AObjectiveTrigger::OnEnter);
}

void AObjectiveTrigger::OnEnter(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (bDone || !IsPlayer(Other)) return;
	bDone = true;
	if (UGameMessages* M = UGameMessages::Get(this))
	{
		if (!Objective.IsEmpty()) M->SetObjective(Objective);
	}
	if (!Hint.IsEmpty()) UGameMessages::Post(this, 5.f, FColor(255, 230, 160), Hint);
	ReaperFX::Play2D(this, TEXT("SW_Objective"), 0.6f);
}
