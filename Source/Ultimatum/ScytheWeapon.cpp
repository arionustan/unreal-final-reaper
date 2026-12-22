#include "ScytheWeapon.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AScytheWeapon::AScytheWeapon()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;   // после анимации, чтобы след шёл ровно за лезвием

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ScytheMesh(TEXT("/Game/Reaper/Meshes/SM_Scythe.SM_Scythe"));
	if (ScytheMesh.Succeeded()) Mesh->SetStaticMesh(ScytheMesh.Object);

	// Модель: древко вдоль +Z (0..200 см), лезвие сверху смотрит вдоль +X.
	BladeBase = CreateDefaultSubobject<USceneComponent>(TEXT("BladeBase"));
	BladeBase->SetupAttachment(Mesh);
	BladeBase->SetRelativeLocation(FVector(10.f, 0.f, 190.f));

	BladeTip = CreateDefaultSubobject<USceneComponent>(TEXT("BladeTip"));
	BladeTip->SetupAttachment(Mesh);
	BladeTip->SetRelativeLocation(FVector(115.f, 0.f, 150.f));

	BladeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BladeLight"));
	BladeLight->SetupAttachment(Mesh);
	BladeLight->SetRelativeLocation(FVector(60.f, 0.f, 180.f));
	BladeLight->SetAttenuationRadius(350.f);
	BladeLight->SetCastShadows(false);
	BladeLight->SetLightColor(TrailColor);

	Trail = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Trail"));
	Trail->SetupAttachment(Root);
	Trail->SetUsingAbsoluteLocation(true);
	Trail->SetUsingAbsoluteRotation(true);
	Trail->SetUsingAbsoluteScale(true);
	Trail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Trail->SetCastShadow(false);
}

void AScytheWeapon::BeginPlay()
{
	Super::BeginPlay();
	Trail->SetWorldTransform(FTransform::Identity);
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Reaper/Materials/M_ReaperTrail.M_ReaperTrail"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		TrailMID = UMaterialInstanceDynamic::Create(M, this);
		TrailMID->SetVectorParameterValue(TEXT("Color"), TrailColor);
		TrailMID->SetScalarParameterValue(TEXT("Intensity"), TrailIntensity);
	}
	BladeLight->SetLightColor(TrailColor);
}

void AScytheWeapon::SetTrailActive(bool bActive)
{
	bTrail = bActive;
}

void AScytheWeapon::GetBladeSegment(FVector& OutBase, FVector& OutTip) const
{
	OutBase = BladeBase->GetComponentLocation();
	OutTip = BladeTip->GetComponentLocation();
}

void AScytheWeapon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	PulseValue = FMath::Max(0.f, PulseValue - DeltaSeconds * 3.f);

	// Лезвие слегка "дышит", а при ударе и попадании вспыхивает.
	const float Breath = IdleGlow * (0.75f + 0.25f * FMath::Sin(Clock * 3.f));
	BladeLight->SetIntensity(Breath + (bTrail ? 4000.f : 0.f) + PulseValue * 20000.f);

	if (bTrail)
	{
		FTrailSample S;
		GetBladeSegment(S.Base, S.Tip);
		S.Time = Clock;
		Samples.Add(S);
	}
	for (int32 i = Samples.Num() - 1; i >= 0; --i)
	{
		if (Clock - Samples[i].Time > TrailLife) Samples.RemoveAt(i);
	}
	RebuildTrail();
}

void AScytheWeapon::RebuildTrail()
{
	if (Samples.Num() < 2)
	{
		Trail->ClearAllMeshSections();
		return;
	}
	TArray<FVector> V; TArray<int32> T; TArray<FVector> N; TArray<FVector2D> UV; TArray<FLinearColor> C; TArray<FProcMeshTangent> Tan;
	const int32 Count = Samples.Num();
	for (int32 i = 0; i < Count; ++i)
	{
		const float Age = FMath::Clamp((Clock - Samples[i].Time) / TrailLife, 0.f, 1.f);
		const float A = FMath::Square(1.f - Age);
		const float U = (float)i / (float)(Count - 1);
		// Ближе к древку след прозрачнее, у острия ярче.
		const FVector Inner = FMath::Lerp(Samples[i].Base, Samples[i].Tip, 0.25f);
		V.Add(Inner);            C.Add(FLinearColor(1.f, 1.f, 1.f, A * 0.15f)); UV.Add(FVector2D(U, 0.f));
		V.Add(Samples[i].Tip);   C.Add(FLinearColor(1.f, 1.f, 1.f, A));         UV.Add(FVector2D(U, 1.f));
		N.Add(FVector::UpVector); N.Add(FVector::UpVector);
		Tan.Add(FProcMeshTangent(1.f, 0.f, 0.f)); Tan.Add(FProcMeshTangent(1.f, 0.f, 0.f));
		if (i > 0)
		{
			const int32 a = (i - 1) * 2, b = a + 1, c = i * 2, d = c + 1;
			T.Append({ a, b, c, b, d, c });
		}
	}
	Trail->CreateMeshSection_LinearColor(0, V, T, N, UV, C, Tan, false);
	if (TrailMID) Trail->SetMaterial(0, TrailMID);
}
