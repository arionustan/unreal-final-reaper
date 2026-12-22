#include "BreakableBarrier.h"
#include "GameMessages.h"
#include "HW2Util.h"
#include "ReaperFX.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DamageEvents.h"

static constexpr int32 GPlankCount = 7;   // 2 столба + 5 досок

ABreakableBarrier::ABreakableBarrier()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("ScytheTarget"));
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);
	for (int32 i = 0; i < GPlankCount; ++i)
	{
		UStaticMeshComponent* P = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Plank%d"), i));
		P->SetupAttachment(RootScene);
		P->SetStaticMesh(HW2::CubeMesh());
		P->SetMaterial(0, HW2::BaseMaterial());
		P->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Planks.Add(P);
	}
	Hint = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Hint"));
	Hint->SetupAttachment(RootScene);
	Hint->SetHorizontalAlignment(EHTA_Center);
	if (UFont* F = HW2::CyrillicFont()) Hint->SetFont(F);
	Hint->SetWorldSize(30.f);
	Hint->SetTextRenderColor(FColor(255, 190, 120));
	Hint->SetText(FText::FromString(TEXT("Разруби косой (ЛКМ)")));
	Hint->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
}

void ABreakableBarrier::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Build();
}

void ABreakableBarrier::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	// В PIE актор копируется из редактора, а BaseLocations не сериализуется и приходит пустым.
	// Поэтому запоминаем исходные позиции досок заново при старте игры.
	BaseLocations.Reset();
	for (UStaticMeshComponent* P : Planks) BaseLocations.Add(P ? P->GetRelativeLocation() : FVector::ZeroVector);
	// Оптимизация: тик нужен только пока барьер трясётся или разваливается.
	SetActorTickEnabled(false);
}

void ABreakableBarrier::Build()
{
	BaseLocations.Reset();
	for (int32 i = 0; i < Planks.Num(); ++i)
	{
		UStaticMeshComponent* P = Planks[i];
		FVector Loc, Scale;
		FRotator Rot = FRotator::ZeroRotator;
		if (i < 2)
		{
			// Столбы по краям
			Loc = FVector(0.f, (i == 0 ? -1.f : 1.f) * Width * 0.5f, Height * 0.5f);
			Scale = FVector(0.3f, 0.3f, Height / 100.f);
		}
		else
		{
			// Доски поперёк, немного вразнобой
			const int32 k = i - 2;
			Loc = FVector(15.f, 0.f, 40.f + k * (Height - 60.f) / 4.f);
			Scale = FVector(0.12f, Width / 100.f * 1.05f, 0.35f);
			Rot = FRotator(0.f, 0.f, (k % 2 == 0 ? 1.f : -1.f) * (3.f + k * 1.5f));
		}
		P->SetRelativeLocation(Loc);
		P->SetRelativeRotation(Rot);
		P->SetRelativeScale3D(Scale);
		HW2::Paint(P, WoodColor * (i < 2 ? 0.7f : FMath::Lerp(0.85f, 1.15f, (i % 3) / 2.f)));
		BaseLocations.Add(Loc);
	}
	Hint->SetRelativeLocation(FVector(-40.f, 0.f, Height + 40.f));
}

float ABreakableBarrier::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bBroken || DamageAmount <= 0.f) return 0.f;
	Health -= DamageAmount;
	ShakeLeft = 0.25f;
	SetActorTickEnabled(true);
	const FVector Center = GetActorLocation() + FVector(0, 0, Height * 0.5f);
	ReaperFX::Burst(GetWorld(), Center, WoodColor * 2.f, 16, 600.f, 0.6f, 0.05f, -980.f, 0.f);
	ReaperFX::PlayAt(this, TEXT("SW_WoodHit"), Center, 1.f, FMath::FRandRange(0.9f, 1.1f));
	if (Health <= 0.f)
	{
		Break(DamageCauser ? DamageCauser->GetActorLocation() : GetActorLocation() - GetActorForwardVector() * 100.f);
	}
	return DamageAmount;
}

void ABreakableBarrier::Break(const FVector& From)
{
	bBroken = true;
	Hint->SetVisibility(false);
	Tags.Remove(TEXT("ScytheTarget"));
	const FVector Center = GetActorLocation() + FVector(0, 0, Height * 0.5f);
	for (UStaticMeshComponent* P : Planks)
	{
		P->SetCollisionProfileName(TEXT("PhysicsActor"));
		P->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		P->SetSimulatePhysics(true);
		FVector Dir = (P->GetComponentLocation() - From).GetSafeNormal2D();
		Dir.Z = 0.6f;
		P->AddImpulse(Dir * FMath::FRandRange(500.f, 900.f), NAME_None, true);
		P->AddAngularImpulseInDegrees(FMath::VRand() * 600.f, NAME_None, true);
	}
	ReaperFX::Burst(GetWorld(), Center, FLinearColor(1.5f, 0.8f, 0.3f), 40, 900.f, 0.9f, 0.06f, -980.f, 40000.f);
	ReaperFX::PlayAt(this, TEXT("SW_WoodBreak"), Center);
	UGameMessages::Post(this, 2.5f, FColor(255, 200, 120), TEXT("Барьер разрублен!"));
}

void ABreakableBarrier::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bBroken)
	{
		// Через 3 секунды обломки уменьшаются и исчезают.
		BrokenAge += DeltaSeconds;
		if (BrokenAge > 3.f)
		{
			for (UStaticMeshComponent* P : Planks) if (P) P->SetWorldScale3D(P->GetComponentScale() * FMath::Max(0.f, 1.f - DeltaSeconds * 2.f));
			if (BrokenAge > 4.5f) Destroy();
		}
		return;
	}
	if (ShakeLeft > 0.f)
	{
		ShakeLeft -= DeltaSeconds;
		const float S = 6.f * FMath::Sin(ShakeLeft * 80.f) * (ShakeLeft / 0.25f);
		for (int32 i = 2; i < Planks.Num() && i < BaseLocations.Num(); ++i)
		{
			if (Planks[i]) Planks[i]->SetRelativeLocation(BaseLocations[i] + FVector(S, 0.f, 0.f));
		}
	}
	else
	{
		// Тряска закончилась: возвращаем доски на место и выключаем тик.
		for (int32 i = 2; i < Planks.Num() && i < BaseLocations.Num(); ++i)
		{
			if (Planks[i]) Planks[i]->SetRelativeLocation(BaseLocations[i]);
		}
		SetActorTickEnabled(false);
	}
}
