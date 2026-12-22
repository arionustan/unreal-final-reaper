#include "DoorBase.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "HW2Util.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"

ADoorBase::ADoorBase()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	auto MakeCube = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(RootScene);
		C->SetStaticMesh(HW2::CubeMesh());
		C->SetMaterial(0, HW2::BaseMaterial());
		return C;
	};

	PostL = MakeCube(TEXT("PostL"));
	PostR = MakeCube(TEXT("PostR"));
	Top = MakeCube(TEXT("Top"));
	PanelL = MakeCube(TEXT("PanelL"));
	PanelR = MakeCube(TEXT("PanelR"));
	PanelL->SetMobility(EComponentMobility::Movable);
	PanelR->SetMobility(EComponentMobility::Movable);
	LightFront = MakeCube(TEXT("LightFront"));
	LightBack = MakeCube(TEXT("LightBack"));
	LightFront->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LightBack->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(RootScene);
	StatusLight->SetIntensity(4000.f);
	StatusLight->SetAttenuationRadius(450.f);
	StatusLight->SetCastShadows(false);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootScene);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
}

void ADoorBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Construction Script: build the door frame, panels and trigger from the settings.
	const float W = DoorWidth;
	const float H = DoorHeight;
	const float T = 30.f;   // frame thickness
	const float D = 60.f;   // frame depth

	PostL->SetRelativeScale3D(FVector(D, T, H) / 100.f);
	PostL->SetRelativeLocation(FVector(0.f, -(W * 0.5f + T * 0.5f), H * 0.5f));
	PostR->SetRelativeScale3D(FVector(D, T, H) / 100.f);
	PostR->SetRelativeLocation(FVector(0.f, (W * 0.5f + T * 0.5f), H * 0.5f));
	Top->SetRelativeScale3D(FVector(D, W + 2.f * T, T) / 100.f);
	Top->SetRelativeLocation(FVector(0.f, 0.f, H + T * 0.5f));

	const FVector PanelScale = FVector(30.f, W * 0.5f, H) / 100.f;
	PanelL->SetRelativeScale3D(PanelScale);
	PanelR->SetRelativeScale3D(PanelScale);

	LightFront->SetRelativeScale3D(FVector(6.f, 60.f, 14.f) / 100.f);
	LightFront->SetRelativeLocation(FVector(D * 0.5f + 3.f, 0.f, H + T * 0.5f));
	LightBack->SetRelativeScale3D(FVector(6.f, 60.f, 14.f) / 100.f);
	LightBack->SetRelativeLocation(FVector(-(D * 0.5f + 3.f), 0.f, H + T * 0.5f));
	StatusLight->SetRelativeLocation(FVector(0.f, 0.f, H + 60.f));

	Trigger->SetBoxExtent(FVector(DetectDistance, W * 0.5f + 40.f, H * 0.5f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, H * 0.5f));

	HW2::Paint(PostL, DoorColor * 0.6f);
	HW2::Paint(PostR, DoorColor * 0.6f);
	HW2::Paint(Top, DoorColor * 0.6f);
	HW2::Paint(PanelL, DoorColor);
	HW2::Paint(PanelR, DoorColor);

	Alpha = 0.f;
	ApplyOpening();
	UpdateLight();
}

void ADoorBase::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ADoorBase::OnTriggerBegin);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &ADoorBase::OnTriggerEnd);

	// The player may already stand inside the trigger at start.
	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping, ACharacter::StaticClass());
	PlayersNear = Overlapping.Num();
}

void ADoorBase::UpdateLight()
{
	const FLinearColor C = bOpenable ? FLinearColor(0.05f, 1.f, 0.15f) : FLinearColor(1.f, 0.05f, 0.05f);
	HW2::Paint(LightFront, C);
	HW2::Paint(LightBack, C);
	StatusLight->SetLightColor(C);
}

void ADoorBase::ApplyOpening()
{
	const float A = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);
	const float Slide = DoorWidth * 0.5f * A;
	PanelL->SetRelativeLocation(FVector(0.f, -DoorWidth * 0.25f - Slide, DoorHeight * 0.5f));
	PanelR->SetRelativeLocation(FVector(0.f, DoorWidth * 0.25f + Slide, DoorHeight * 0.5f));
}

void ADoorBase::SetOpenable(bool bNewOpenable)
{
	bOpenable = bNewOpenable;
	UpdateLight();
}

void ADoorBase::SetPowered_Implementation(bool bPowered)
{
	SetOpenable(bPowered);
}

void ADoorBase::OnTriggerBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (Cast<ACharacter>(Other)) { ++PlayersNear; }
}

void ADoorBase::OnTriggerEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32)
{
	if (Cast<ACharacter>(Other)) { PlayersNear = FMath::Max(0, PlayersNear - 1); }
}

void ADoorBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// A locked door never opens by itself. If it gets locked while open, it closes.
	const float Target = (bOpenable && PlayersNear > 0) ? 1.f : 0.f;
	const float NewAlpha = FMath::FInterpConstantTo(Alpha, Target, DeltaSeconds, 1.f / OpenTime);
	if (!FMath::IsNearlyEqual(NewAlpha, Alpha))
	{
		if (Alpha <= 0.f && NewAlpha > 0.f) ReaperFX::PlayAt(this, TEXT("SW_Door"), GetActorLocation());
		if (Alpha >= 1.f && NewAlpha < 1.f) ReaperFX::PlayAt(this, TEXT("SW_Door"), GetActorLocation(), 0.8f, 0.85f);
		Alpha = NewAlpha;
		ApplyOpening();
	}
}
