#include "PuzzlePlate.h"
#include "SequenceLock.h"
#include "HW2Util.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Character.h"

APuzzlePlate::APuzzlePlate()
{
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
	Plate->SetupAttachment(RootScene);
	Plate->SetStaticMesh(HW2::CubeMesh());
	Plate->SetMaterial(0, HW2::BaseMaterial());
	Plate->SetRelativeScale3D(FVector(1.5f, 1.5f, 0.06f));
	Plate->SetRelativeLocation(FVector(0.f, 0.f, 3.f));

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootScene);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Glow->SetIntensity(0.f);
	Glow->SetAttenuationRadius(350.f);
	Glow->SetCastShadows(false);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootScene);
	Trigger->SetBoxExtent(FVector(70.f, 70.f, 60.f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootScene);
	Label->SetRelativeLocation(FVector(-95.f, 0.f, 8.f));
	Label->SetRelativeRotation(FRotator(90.f, 180.f, 0.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(50.f);
}

void APuzzlePlate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Label->SetText(FText::FromString(Symbol));
	Label->SetTextRenderColor(PlateColor.ToFColor(true));
	SetPlateState(0);
}

void APuzzlePlate::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &APuzzlePlate::OnStep);
}

void APuzzlePlate::SetPlateState(int32 NewState)
{
	if (NewState == 1)
	{
		HW2::Paint(Plate, PlateColor * 1.5f);
		Glow->SetLightColor(PlateColor);
		Glow->SetIntensity(6000.f);
	}
	else if (NewState == 2)
	{
		HW2::Paint(Plate, FLinearColor(1.f, 0.02f, 0.02f));
		Glow->SetLightColor(FLinearColor::Red);
		Glow->SetIntensity(6000.f);
	}
	else
	{
		HW2::Paint(Plate, PlateColor * 0.3f);
		Glow->SetIntensity(0.f);
	}
}

void APuzzlePlate::OnStep(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (Cast<ACharacter>(Other) && Lock)
	{
		Lock->PlateStepped(this);
	}
}
