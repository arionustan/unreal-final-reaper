#include "MovingPlatformBase.h"
#include "HW2Util.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"

AMovingPlatformBase::AMovingPlatformBase()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Mover = CreateDefaultSubobject<USceneComponent>(TEXT("Mover"));
	Mover->SetupAttachment(RootScene);
	Mover->SetMobility(EComponentMobility::Movable);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Mover);
	Mesh->SetStaticMesh(HW2::CubeMesh());
	Mesh->SetMaterial(0, HW2::BaseMaterial());

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Mover);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);

	TargetGhost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetGhost"));
	TargetGhost->SetupAttachment(RootScene);
	TargetGhost->SetStaticMesh(HW2::CubeMesh());
	TargetGhost->SetMaterial(0, HW2::BaseMaterial());
	TargetGhost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TargetGhost->SetHiddenInGame(true);
	TargetGhost->SetCastShadow(false);
}

void AMovingPlatformBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Construction Script: build the platform from the settings.
	const FVector Size = PlatformSize.ComponentMax(FVector(10.f));
	Mesh->SetRelativeScale3D(Size / 100.f);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, -Size.Z * 0.5f));   // top of the platform sits at the actor origin

	// Trigger: a thin box right above the surface.
	Trigger->SetBoxExtent(FVector(Size.X * 0.5f, Size.Y * 0.5f, 50.f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 50.f));

	TargetGhost->SetRelativeScale3D(Size / 100.f);
	TargetGhost->SetRelativeLocation(MoveOffset + FVector(0.f, 0.f, -Size.Z * 0.5f));

	HW2::Paint(Mesh, PlatformColor);
	HW2::Paint(TargetGhost, PlatformColor * 0.35f);

	Alpha = 0.f;
	ApplyPosition();
}

void AMovingPlatformBase::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AMovingPlatformBase::OnTriggerBegin);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &AMovingPlatformBase::OnTriggerEnd);
}

void AMovingPlatformBase::ApplyPosition()
{
	const float A = bSmooth ? FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f) : Alpha;
	Mover->SetRelativeLocation(MoveOffset * A);
}

void AMovingPlatformBase::OnTriggerBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (Cast<ACharacter>(Other))
	{
		++PlayersOn;
	}
}

void AMovingPlatformBase::OnTriggerEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32)
{
	if (Cast<ACharacter>(Other))
	{
		PlayersOn = FMath::Max(0, PlayersOn - 1);
		EmptyTime = 0.f;
	}
}

void AMovingPlatformBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Length = MoveOffset.Size();
	if (Length < 1.f)
	{
		return;
	}

	const float Step = (Speed / Length) * DeltaSeconds;
	float NewAlpha = Alpha;

	if (PlayersOn > 0)
	{
		NewAlpha = FMath::Min(1.f, Alpha + Step);
	}
	else if (bReturnWhenEmpty)
	{
		EmptyTime += DeltaSeconds;
		if (EmptyTime >= ReturnDelay)
		{
			NewAlpha = FMath::Max(0.f, Alpha - Step);
		}
	}

	if (!FMath::IsNearlyEqual(NewAlpha, Alpha))
	{
		Alpha = NewAlpha;
		ApplyPosition();
	}
}
