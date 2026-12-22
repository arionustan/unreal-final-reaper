#include "LaserHazard.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "HW2Util.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

ALaserHazard::ALaserHazard()
{
	PrimaryActorTick.bCanEverTick = false;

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

	PillarL = MakeCube(TEXT("PillarL"));
	PillarR = MakeCube(TEXT("PillarR"));
	Beam1 = MakeCube(TEXT("Beam1"));
	Beam2 = MakeCube(TEXT("Beam2"));
	Beam3 = MakeCube(TEXT("Beam3"));
	Beam1->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam2->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam3->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam1->SetCastShadow(false);
	Beam2->SetCastShadow(false);
	Beam3->SetCastShadow(false);

	BeamLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeamLight"));
	BeamLight->SetupAttachment(RootScene);
	BeamLight->SetIntensity(6000.f);
	BeamLight->SetAttenuationRadius(500.f);
	BeamLight->SetCastShadows(false);

	HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
	HitBox->SetupAttachment(RootScene);
	HitBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	HitBox->SetGenerateOverlapEvents(true);
}

void ALaserHazard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const float W = Width;
	const float H = Height;

	PillarL->SetRelativeScale3D(FVector(0.3f, 0.3f, H / 100.f));
	PillarL->SetRelativeLocation(FVector(0.f, -(W * 0.5f + 15.f), H * 0.5f));
	PillarR->SetRelativeScale3D(FVector(0.3f, 0.3f, H / 100.f));
	PillarR->SetRelativeLocation(FVector(0.f, (W * 0.5f + 15.f), H * 0.5f));

	const FVector BeamScale(0.06f, W / 100.f, 0.05f);
	Beam1->SetRelativeScale3D(BeamScale);
	Beam2->SetRelativeScale3D(BeamScale);
	Beam3->SetRelativeScale3D(BeamScale);
	Beam1->SetRelativeLocation(FVector(0.f, 0.f, H * 0.2f));
	Beam2->SetRelativeLocation(FVector(0.f, 0.f, H * 0.5f));
	Beam3->SetRelativeLocation(FVector(0.f, 0.f, H * 0.8f));

	BeamLight->SetRelativeLocation(FVector(0.f, 0.f, H * 0.5f));

	HitBox->SetBoxExtent(FVector(30.f, W * 0.5f, H * 0.5f));
	HitBox->SetRelativeLocation(FVector(0.f, 0.f, H * 0.5f));

	HW2::Paint(PillarL, FLinearColor(0.1f, 0.1f, 0.12f));
	HW2::Paint(PillarR, FLinearColor(0.1f, 0.1f, 0.12f));

	UpdateVisuals();
}

void ALaserHazard::BeginPlay()
{
	Super::BeginPlay();
	HitBox->OnComponentBeginOverlap.AddDynamic(this, &ALaserHazard::OnHitBegin);
}

void ALaserHazard::UpdateVisuals()
{
	HW2::Paint(Beam1, BeamColor);
	HW2::Paint(Beam2, BeamColor);
	HW2::Paint(Beam3, BeamColor);
	Beam1->SetVisibility(bLaserOn);
	Beam2->SetVisibility(bLaserOn);
	Beam3->SetVisibility(bLaserOn);

	// Laser on: red light. Laser off: soft green light on the pillars, so the player sees it is safe.
	BeamLight->SetLightColor(bLaserOn ? BeamColor : FLinearColor(0.05f, 1.f, 0.15f));
	BeamLight->SetIntensity(bLaserOn ? 6000.f : 1500.f);
}

void ALaserHazard::SetLaserOn(bool bOn)
{
	bLaserOn = bOn;
	UpdateVisuals();
}

void ALaserHazard::SetPowered_Implementation(bool bPowered)
{
	SetLaserOn(bPowerDisablesLaser ? !bPowered : bPowered);
}

void ALaserHazard::OnHitBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	ACharacter* Char = Cast<ACharacter>(Other);
	if (!Char || !bLaserOn) return;

	const FVector Dest = GetActorTransform().TransformPosition(RespawnOffset);
	Char->GetCharacterMovement()->StopMovementImmediately();
	Char->TeleportTo(Dest, Char->GetActorRotation());

	UGameMessages::Post(this, 3.f, FColor(255, 90, 80), TEXT("Лазер! Найди, как его отключить"));
	ReaperFX::PlayAt(this, TEXT("SW_Zap"), Char->GetActorLocation());
	ReaperFX::Burst(GetWorld(), Char->GetActorLocation(), FLinearColor(4.f, 0.2f, 0.2f), 20, 500.f, 0.4f, 0.04f);
}
