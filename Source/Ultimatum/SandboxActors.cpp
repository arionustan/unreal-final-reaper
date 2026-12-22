#include "SandboxActors.h"
#include "HW2Util.h"
#include "ReaperFX.h"
#include "GameMessages.h"
#include "HeroCharacter.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	UStaticMeshComponent* MakePart(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, const TCHAR* Mesh, FVector Loc, FVector Scale, FRotator Rot = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* C = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Parent);
		ConstructorHelpers::FObjectFinder<UStaticMesh> F(*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Mesh, Mesh));
		C->SetStaticMesh(F.Object);
		C->SetMaterial(0, HW2::BaseMaterial());
		C->SetRelativeLocation(Loc);
		C->SetRelativeScale3D(Scale);
		C->SetRelativeRotation(Rot);
		return C;
	}

	void FaceCamera(UTextRenderComponent* T)
	{
		if (!T || !T->GetWorld()) return;
		if (APlayerController* PC = T->GetWorld()->GetFirstPlayerController())
		{
			if (PC->PlayerCameraManager)
			{
				const FVector To = PC->PlayerCameraManager->GetCameraLocation() - T->GetComponentLocation();
				T->SetWorldRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
			}
		}
	}
}

// ======================================================================== ATrainingDummy

ATrainingDummy::ATrainingDummy()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("ScytheTarget"));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Base = MakePart(this, Root, TEXT("Base"), TEXT("Cylinder"), FVector(0, 0, 5), FVector(0.9f, 0.9f, 0.1f));
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Post = MakePart(this, Body, TEXT("Post"), TEXT("Cylinder"), FVector(0, 0, 60), FVector(0.12f, 0.12f, 1.2f));
	Torso = MakePart(this, Body, TEXT("Torso"), TEXT("Cylinder"), FVector(0, 0, 130), FVector(0.55f, 0.45f, 0.8f));
	Head = MakePart(this, Body, TEXT("Head"), TEXT("Sphere"), FVector(0, 0, 195), FVector(0.4f));
	Arms = MakePart(this, Body, TEXT("Arms"), TEXT("Cylinder"), FVector(0, 0, 150), FVector(0.1f, 0.1f, 1.3f), FRotator(0.f, 0.f, 90.f));
	Target = MakePart(this, Body, TEXT("Target"), TEXT("Cylinder"), FVector(-24, 0, 135), FVector(0.3f, 0.3f, 0.02f), FRotator(90.f, 0.f, 0.f));
	for (UStaticMeshComponent* C : { Post.Get(), Torso.Get(), Head.Get(), Arms.Get(), Target.Get() })
	{
		C->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	}

	Bar = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Bar"));
	Bar->SetupAttachment(Root);
	Bar->SetRelativeLocation(FVector(0, 0, 250));
	Bar->SetHorizontalAlignment(EHTA_Center);
	Bar->SetWorldSize(22.f);
	if (UFont* F = HW2::CyrillicFont()) Bar->SetFont(F);
	for (int32 i = 0; i < 6; ++i)
	{
		UTextRenderComponent* N = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("Num%d"), i));
		N->SetupAttachment(Root);
		N->SetHorizontalAlignment(EHTA_Center);
		N->SetWorldSize(34.f);
		N->SetTextRenderColor(FColor(255, 220, 80));
		N->SetVisibility(false);
		if (UFont* F = HW2::CyrillicFont()) N->SetFont(F);
		Numbers.Add(N);
	}
}

void ATrainingDummy::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	NumberAge.Init(10.f, Numbers.Num());
	HW2::Paint(Base, FLinearColor(0.15f, 0.12f, 0.1f));
	HW2::Paint(Post, FLinearColor(0.3f, 0.18f, 0.08f));
	HW2::Paint(Torso, FLinearColor(0.55f, 0.42f, 0.22f));   // мешковина
	HW2::Paint(Head, FLinearColor(0.6f, 0.47f, 0.26f));
	HW2::Paint(Arms, FLinearColor(0.3f, 0.18f, 0.08f));
	HW2::Paint(Target, FLinearColor(0.8f, 0.1f, 0.08f));
	UpdateBar();
}

void ATrainingDummy::UpdateBar()
{
	const int32 Cells = 10;
	const int32 Full = FMath::Clamp(FMath::CeilToInt(Health / MaxHealth * Cells), 0, Cells);
	FString S = TEXT("Манекен  ");
	for (int32 i = 0; i < Cells; ++i) S += i < Full ? TEXT("|") : TEXT(".");
	S += FString::Printf(TEXT("  %d/%d"), FMath::RoundToInt(Health), FMath::RoundToInt(MaxHealth));
	Bar->SetText(FText::FromString(S));
	const float P = Health / MaxHealth;
	Bar->SetTextRenderColor(FLinearColor(1.f - P, 0.3f + 0.7f * P, 0.2f).ToFColor(true));
}

float ATrainingDummy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (DamageAmount <= 0.f || DeadTime >= 0.f) return 0.f;
	Health = FMath::Max(0.f, Health - DamageAmount);
	UpdateBar();

	// Цифра урона над манекеном.
	UTextRenderComponent* N = Numbers[NextNumber];
	NumberAge[NextNumber] = 0.f;
	N->SetText(FText::FromString(FString::Printf(TEXT("-%d"), FMath::RoundToInt(DamageAmount))));
	N->SetRelativeLocation(FVector(0.f, FMath::FRandRange(-40.f, 40.f), 215.f));
	N->SetVisibility(true);
	NextNumber = (NextNumber + 1) % Numbers.Num();

	// Качнуться от удара в сторону от атакующего.
	Wobble = 1.f;
	if (DamageCauser)
	{
		const FVector Away = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D();
		WobbleDir = FVector::DotProduct(Away, GetActorForwardVector()) >= 0.f ? 1.f : -1.f;
	}
	ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 140), FLinearColor(1.f, 0.75f, 0.35f), 14, 380.f, 0.5f, 0.04f, -600.f, 0.f);
	ReaperFX::PlayAt(this, TEXT("SW_WoodHit"), GetActorLocation(), 0.9f, FMath::FRandRange(0.9f, 1.1f));

	if (Health <= 0.f)
	{
		DeadTime = 0.f;
		UGameMessages::Post(this, 2.f, FColor(255, 200, 120), TEXT("Манекен разбит! Восстановится через 3 секунды"));
		ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 120), FLinearColor(1.5f, 0.9f, 0.4f), 40, 700.f, 0.8f, 0.05f, -900.f, 20000.f);
	}
	return DamageAmount;
}

void ATrainingDummy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	Wobble = FMath::Max(0.f, Wobble - DeltaSeconds * 1.5f);
	const float Angle = FMath::Sin(Clock * 18.f) * 14.f * Wobble * WobbleDir;
	Body->SetRelativeRotation(FRotator(Angle, 0.f, 0.f));

	if (DeadTime >= 0.f)
	{
		DeadTime += DeltaSeconds;
		Body->SetRelativeRotation(FRotator(FMath::Min(DeadTime * 200.f, 80.f), 0.f, 0.f));   // падает
		if (DeadTime > RespawnDelay)
		{
			DeadTime = -1.f;
			Health = MaxHealth;
			UpdateBar();
			Body->SetRelativeRotation(FRotator::ZeroRotator);
			ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 120), FLinearColor(0.3f, 1.f, 1.5f), 24, 300.f, 0.7f, 0.04f, 300.f, 8000.f);
		}
	}

	for (int32 i = 0; i < Numbers.Num(); ++i)
	{
		if (NumberAge[i] > 1.2f) continue;
		NumberAge[i] += DeltaSeconds;
		UTextRenderComponent* N = Numbers[i];
		N->AddRelativeLocation(FVector(0.f, 0.f, 70.f * DeltaSeconds));
		FaceCamera(N);
		if (NumberAge[i] > 1.2f) N->SetVisibility(false);
	}
	FaceCamera(Bar);
}

// ======================================================================== AHurtBox

AHurtBox::AHurtBox()
{
	PrimaryActorTick.bCanEverTick = true;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(FVector(110.f, 110.f, 40.f));
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetGenerateOverlapEvents(true);

	Plate = MakePart(this, Box, TEXT("Plate"), TEXT("Cube"), FVector(0, 0, -36), FVector(2.2f, 2.2f, 0.08f));
	Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	int32 Idx = 0;
	for (int32 x = -2; x <= 2; ++x)
	{
		for (int32 y = -2; y <= 2; ++y)
		{
			UStaticMeshComponent* S = MakePart(this, Box, *FString::Printf(TEXT("Spike%d"), Idx++), TEXT("Cone"),
				FVector(x * 40.f, y * 40.f, -14.f), FVector(0.16f, 0.16f, 0.38f));
			S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Spikes.Add(S);
		}
	}
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Box);
	Light->SetRelativeLocation(FVector(0, 0, 40));
	Light->SetLightColor(FLinearColor(1.f, 0.1f, 0.05f));
	Light->SetIntensity(3000.f);
	Light->SetAttenuationRadius(350.f);
	Light->SetCastShadows(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Box);
	Label->SetRelativeLocation(FVector(0, 0, 90));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(22.f);
	Label->SetTextRenderColor(FColor(255, 90, 70));
	if (UFont* F = HW2::CyrillicFont()) Label->SetFont(F);
	Label->SetText(FText::FromString(TEXT("Шипы: -15 HP при касании")));
}

void AHurtBox::BeginPlay()
{
	Super::BeginPlay();
	HW2::Paint(Plate, FLinearColor(0.12f, 0.1f, 0.1f));
	if (UMaterialInterface* G = ReaperFX::GlowMaterial())
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(G, this);
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.12f, 0.06f));
		MID->SetScalarParameterValue(TEXT("Intensity"), 2.f);
		for (UStaticMeshComponent* S : Spikes) S->SetMaterial(0, MID);
	}
	Label->SetText(FText::FromString(FString::Printf(TEXT("Шипы: -%d HP при касании"), FMath::RoundToInt(Damage))));
	Box->OnComponentBeginOverlap.AddDynamic(this, &AHurtBox::OnBegin);
	Box->OnComponentEndOverlap.AddDynamic(this, &AHurtBox::OnEnd);
}

void AHurtBox::OnBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit)
{
	if (!Cast<AHeroCharacter>(Other)) return;
	Inside = Other;
	RepeatTimer = RepeatInterval;
	Hurt(Other);
}

void AHurtBox::OnEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex)
{
	if (Other == Inside.Get()) Inside.Reset();
}

void AHurtBox::Hurt(AActor* Victim)
{
	UGameplayStatics::ApplyDamage(Victim, Damage, nullptr, this, UDamageType::StaticClass());
	Flash = 1.f;
	ReaperFX::Burst(GetWorld(), Victim->GetActorLocation() - FVector(0, 0, 60), FLinearColor(3.f, 0.2f, 0.1f), 16, 450.f, 0.5f, 0.04f, -600.f, 0.f);
	ReaperFX::PlayAt(this, TEXT("SW_Zap"), GetActorLocation(), 0.8f, 1.3f);
}

void AHurtBox::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Flash = FMath::Max(0.f, Flash - DeltaSeconds * 3.f);
	Light->SetIntensity(1500.f + 12000.f * Flash);
	for (int32 i = 0; i < Spikes.Num(); ++i)
	{
		const float Z = -14.f + 12.f * Flash;
		FVector L = Spikes[i]->GetRelativeLocation();
		L.Z = Z;
		Spikes[i]->SetRelativeLocation(L);
	}
	FaceCamera(Label);
	if (AActor* V = Inside.Get())
	{
		RepeatTimer -= DeltaSeconds;
		if (RepeatTimer <= 0.f)
		{
			RepeatTimer = RepeatInterval;
			Hurt(V);
		}
	}
}
