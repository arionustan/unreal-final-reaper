#include "KillGate.h"
#include "Activatable.h"
#include "EnemyWraith.h"
#include "GameMessages.h"
#include "HW2Util.h"
#include "ReaperFX.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

AKillGate::AKillGate()
{
	PrimaryActorTick.bCanEverTick = true;
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	auto MakePost = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* M = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		M->SetupAttachment(RootScene);
		M->SetStaticMesh(HW2::CubeMesh());
		M->SetMaterial(0, HW2::BaseMaterial());
		return M;
	};
	PostL = MakePost(TEXT("PostL"));
	PostR = MakePost(TEXT("PostR"));

	Field = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Field"));
	Field->SetupAttachment(RootScene);
	Field->SetStaticMesh(HW2::CubeMesh());
	Field->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Field->SetCastShadow(false);

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(RootScene);
	Blocker->SetCollisionProfileName(TEXT("BlockAll"));

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootScene);
	Light->SetAttenuationRadius(800.f);
	Light->SetCastShadows(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootScene);
	Label->SetHorizontalAlignment(EHTA_Center);
	if (UFont* F = HW2::CyrillicFont()) Label->SetFont(F);
	Label->SetWorldSize(34.f);
	Label->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Label->SetText(FText::FromString(TEXT("Победи призраков")));
}

void AKillGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PostL->SetRelativeLocation(FVector(0.f, -Width * 0.5f - 25.f, Height * 0.5f));
	PostR->SetRelativeLocation(FVector(0.f, Width * 0.5f + 25.f, Height * 0.5f));
	PostL->SetRelativeScale3D(FVector(0.5f, 0.5f, Height / 100.f + 0.4f));
	PostR->SetRelativeScale3D(FVector(0.5f, 0.5f, Height / 100.f + 0.4f));
	HW2::Paint(PostL, FLinearColor(0.05f, 0.04f, 0.07f));
	HW2::Paint(PostR, FLinearColor(0.05f, 0.04f, 0.07f));
	Field->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f));
	Field->SetRelativeScale3D(FVector(0.04f, Width / 100.f, Height / 100.f));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f));
	Blocker->SetBoxExtent(FVector(20.f, Width * 0.5f, Height * 0.5f));
	Light->SetRelativeLocation(FVector(-80.f, 0.f, Height * 0.5f));
	Light->SetLightColor(GateColor);
	Label->SetRelativeLocation(FVector(-30.f, 0.f, Height + 50.f));
	Label->SetTextRenderColor(GateColor.ToFColor(true));
}

void AKillGate::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* Glow = ReaperFX::GlowMaterial())
	{
		FieldMID = UMaterialInstanceDynamic::Create(Glow, this);
		FieldMID->SetVectorParameterValue(TEXT("Color"), GateColor);
		Field->SetMaterial(0, FieldMID);
	}
}

int32 AKillGate::CountAlive() const
{
	int32 N = 0;
	for (const AEnemyWraith* E : Enemies)
	{
		if (IsValid(E) && !E->IsDead()) ++N;
	}
	return N;
}

void AKillGate::Open()
{
	bOpen = true;
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetText(FText::FromString(TEXT("Путь открыт")));
	Label->SetTextRenderColor(FColor(120, 255, 160));
	ReaperFX::PlayAt(this, TEXT("SW_GateOpen"), GetActorLocation());
	ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, Height * 0.5f), GateColor * 4.f, 50, 600.f, 1.2f, 0.06f, 300.f, 50000.f);
	UGameMessages::Post(this, 4.f, FColor(140, 255, 170), OpenMessage);
	for (AActor* T : Targets)
	{
		if (T && T->GetClass()->ImplementsInterface(UActivatable::StaticClass())) IActivatable::Execute_SetPowered(T, true);
	}
}

void AKillGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	if (!bOpen)
	{
		const int32 Alive = CountAlive();
		if (Alive != LastAlive)
		{
			LastAlive = Alive;
			Label->SetText(FText::FromString(FString::Printf(TEXT("Призраков осталось: %d"), Alive)));
		}
		if (Alive == 0) Open();
		if (FieldMID) FieldMID->SetScalarParameterValue(TEXT("Intensity"), 2.5f + 1.2f * FMath::Sin(Clock * 4.f));
		Light->SetIntensity(6000.f + 2000.f * FMath::Sin(Clock * 4.f));
	}
	else if (OpenAlpha < 1.f)
	{
		OpenAlpha = FMath::Min(1.f, OpenAlpha + DeltaSeconds);
		Field->SetRelativeScale3D(FVector(0.04f, Width / 100.f, FMath::Max(0.001f, Height / 100.f * (1.f - OpenAlpha))));
		Light->SetIntensity(6000.f * (1.f - OpenAlpha));
		if (OpenAlpha >= 1.f) Field->SetVisibility(false);
	}
}
