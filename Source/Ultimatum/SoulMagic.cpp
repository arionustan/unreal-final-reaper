#include "SoulMagic.h"
#include "ReaperFX.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UStaticMeshComponent* MakeGlowMesh(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, UStaticMesh* Mesh, float Scale)
	{
		UStaticMeshComponent* C = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Parent);
		C->SetStaticMesh(Mesh);
		C->SetRelativeScale3D(FVector(Scale));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		return C;
	}

	UMaterialInstanceDynamic* GlowMID(UObject* Outer, UStaticMeshComponent* C, const FLinearColor& Color, float Intensity)
	{
		UMaterialInterface* Base = ReaperFX::GlowMaterial();
		if (!Base || !C) return nullptr;
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Outer);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Intensity"), Intensity);
		C->SetMaterial(0, MID);
		return MID;
	}
}

// ------------------------------------------------------------------ ASoulFocus

ASoulFocus::ASoulFocus()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Torus(TEXT("/Engine/BasicShapes/Torus.Torus"));
	UStaticMesh* RingMesh = Torus.Succeeded() ? Torus.Object : Sphere.Object;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Core = MakeGlowMesh(this, Root, TEXT("Core"), Sphere.Object, 0.10f);
	Shell = MakeGlowMesh(this, Root, TEXT("Shell"), Sphere.Object, 0.20f);
	RingA = MakeGlowMesh(this, Root, TEXT("RingA"), RingMesh, 0.16f);
	RingB = MakeGlowMesh(this, Root, TEXT("RingB"), RingMesh, 0.13f);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetIntensity(2500.f);
	Light->SetAttenuationRadius(450.f);
	Light->SetCastShadows(false);
}

void ASoulFocus::BeginPlay()
{
	Super::BeginPlay();
	CoreMID = GlowMID(this, Core, FLinearColor(1.f, 0.9f, 1.f), 12.f);
	ShellMID = GlowMID(this, Shell, Color, 4.f);
	GlowMID(this, RingA, Color, 6.f);
	GlowMID(this, RingB, FLinearColor(0.3f, 0.8f, 1.f), 6.f);
	Light->SetLightColor(Color);
}

FVector ASoulFocus::GetMuzzleLocation() const
{
	return Core->GetComponentLocation();
}

void ASoulFocus::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	FlashValue = FMath::Max(0.f, FlashValue - DeltaSeconds * 4.f);

	const float Spin = bReloading ? 720.f : 160.f;
	RingA->SetRelativeRotation(FRotator(Clock * Spin, Clock * Spin * 0.7f, 0.f));
	RingB->SetRelativeRotation(FRotator(-Clock * Spin * 0.8f, 0.f, Clock * Spin));

	const float Level = bReloading ? 0.6f + 0.4f * FMath::Sin(Clock * 18.f) : FMath::Lerp(0.25f, 1.f, ChargeLevel);
	const float Pulse = 1.f + 0.08f * FMath::Sin(Clock * 6.f) + FlashValue * 0.6f;
	Shell->SetRelativeScale3D(FVector(0.2f * Pulse * (0.6f + 0.4f * Level)));
	if (ShellMID) ShellMID->SetScalarParameterValue(TEXT("Intensity"), 3.f + 5.f * Level + 20.f * FlashValue);
	Light->SetIntensity(800.f + 2500.f * Level + 15000.f * FlashValue);
}

// ------------------------------------------------------------------ ASoulBolt

ASoulBolt::ASoulBolt()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Core = MakeGlowMesh(this, Root, TEXT("Core"), Sphere.Object, 0.16f);
	Glow = MakeGlowMesh(this, Root, TEXT("Glow"), Sphere.Object, 0.38f);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetIntensity(9000.f);
	Light->SetAttenuationRadius(600.f);
	Light->SetCastShadows(false);
	InitialLifeSpan = 4.f;
}

void ASoulBolt::BeginPlay()
{
	Super::BeginPlay();
	GlowMID(this, Core, FLinearColor(1.f, 0.9f, 1.f), 14.f);
	GlowMID(this, Glow, Color, 5.f);
	// Снаряд крупнее и медленнее, чтобы его было хорошо видно в кадре.
	Core->SetRelativeScale3D(FVector(0.28f));
	Glow->SetRelativeScale3D(FVector(0.6f));
	Speed = 1900.f;
	Light->SetLightColor(Color);
}

void ASoulBolt::Launch(const FVector& Direction, AActor* InShooter, float InDamage)
{
	Shooter = InShooter;
	Damage = InDamage;
	Velocity = Direction.GetSafeNormal() * 1900.f;
	SetActorRotation(Velocity.Rotation());
}

void ASoulBolt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDone) return;
	Age += DeltaSeconds;
	if (Age > MaxLife) { Explode(GetActorLocation(), nullptr); return; }

	const FVector From = GetActorLocation();
	const FVector To = From + Velocity * DeltaSeconds;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SoulBolt), false, this);
	if (Shooter.IsValid())
	{
		Params.AddIgnoredActor(Shooter.Get());
		TArray<AActor*> Attached;
		Shooter->GetAttachedActors(Attached);
		Params.AddIgnoredActors(Attached);
	}

	// Сначала цели (враги, барьеры), потом стены.
	FCollisionObjectQueryParams Obj;
	Obj.AddObjectTypesToQuery(ECC_Pawn);
	Obj.AddObjectTypesToQuery(ECC_WorldDynamic);
	Obj.AddObjectTypesToQuery(ECC_PhysicsBody);
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, From, To, FQuat::Identity, Obj, FCollisionShape::MakeSphere(Radius), Params);
	for (const FHitResult& H : Hits)
	{
		AActor* A = H.GetActor();
		if (A && A->ActorHasTag(TEXT("ScytheTarget")))
		{
			Explode(H.ImpactPoint.IsNearlyZero() ? A->GetActorLocation() : FVector(H.ImpactPoint), A);
			return;
		}
	}
	FHitResult Wall;
	if (GetWorld()->SweepSingleByChannel(Wall, From, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(Radius * 0.5f), Params))
	{
		Explode(Wall.ImpactPoint, nullptr);
		return;
	}
	SetActorLocation(To);

	// Светящийся след из маленьких искр.
	TrailTimer -= DeltaSeconds;
	if (TrailTimer <= 0.f)
	{
		TrailTimer = 0.03f;
		ReaperFX::Burst(GetWorld(), From, Color * 3.f, 5, 90.f, 0.45f, 0.05f, 150.f, 0.f);
	}
	const float Wobble = 1.f + 0.15f * FMath::Sin(Age * 40.f);
	Glow->SetRelativeScale3D(FVector(0.6f * Wobble));
}

void ASoulBolt::Explode(const FVector& At, AActor* Victim)
{
	bDone = true;
	if (Victim)
	{
		AController* Inst = nullptr;
		if (APawn* P = Cast<APawn>(Shooter.Get())) Inst = P->GetController();
		UGameplayStatics::ApplyDamage(Victim, Damage, Inst, this, UDamageType::StaticClass());
	}
	ReaperFX::Burst(GetWorld(), At, Color * 4.f, 34, 650.f, 0.6f, 0.05f, 200.f, 40000.f);
	ReaperFX::Burst(GetWorld(), At, FLinearColor(1.f, 0.9f, 1.f) * 3.f, 10, 250.f, 0.3f, 0.07f, 0.f, 0.f);
	ReaperFX::PlayAt(this, TEXT("SW_SoulHit"), At, 1.f, FMath::FRandRange(0.9f, 1.1f));
	Destroy();
}
