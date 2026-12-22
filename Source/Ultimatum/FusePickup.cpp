#include "FusePickup.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "HW2Util.h"
#include "InteractInventory.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

AFusePickup::AFusePickup()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootScene);
	Mesh->SetStaticMesh(HW2::CubeMesh());
	Mesh->SetMaterial(0, HW2::BaseMaterial());
	Mesh->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.5f));
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootScene);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	Glow->SetIntensity(3000.f);
	Glow->SetAttenuationRadius(350.f);
	Glow->SetCastShadows(false);

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootScene);
	Trigger->SetSphereRadius(110.f);
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
}

void AFusePickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	HW2::Paint(Mesh, ItemColor);
	Glow->SetLightColor(ItemColor);
}

void AFusePickup::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AFusePickup::OnTriggerBegin);
}

void AFusePickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	Mesh->AddLocalRotation(FRotator(0.f, SpinSpeed * DeltaSeconds, 0.f));
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 90.f + FMath::Sin(Time * 2.f) * 10.f));
	Glow->SetIntensity(3000.f + FMath::Sin(Time * 4.f) * 1200.f);
}

void AFusePickup::OnTriggerBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (!Cast<ACharacter>(Other)) return;

	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
	{
		if (UInteractInventory* Inv = GI->GetSubsystem<UInteractInventory>())
		{
			Inv->AddItem(ItemName);
		}
	}
	UGameMessages::Post(this, 4.f, FColor(255, 220, 90), PickupMessage);
	ReaperFX::PlayAt(this, TEXT("SW_Pickup"), GetActorLocation());
	ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 90), FLinearColor(3.f, 2.f, 0.3f), 30, 400.f, 0.8f, 0.05f, 200.f, 25000.f);
	Destroy();
}
