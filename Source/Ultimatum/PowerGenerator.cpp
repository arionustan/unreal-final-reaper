#include "PowerGenerator.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "Activatable.h"
#include "HW2Util.h"
#include "InteractInventory.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

APowerGenerator::APowerGenerator()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootScene);
	Body->SetStaticMesh(HW2::CubeMesh());
	Body->SetMaterial(0, HW2::BaseMaterial());
	Body->SetRelativeScale3D(FVector(1.2f, 1.2f, 1.5f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, 75.f));

	Lamp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(RootScene);
	Lamp->SetStaticMesh(HW2::CubeMesh());
	Lamp->SetMaterial(0, HW2::BaseMaterial());
	Lamp->SetRelativeScale3D(FVector(0.7f, 0.7f, 0.2f));
	Lamp->SetRelativeLocation(FVector(0.f, 0.f, 160.f));
	Lamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LampLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LampLight"));
	LampLight->SetupAttachment(RootScene);
	LampLight->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	LampLight->SetIntensity(5000.f);
	LampLight->SetAttenuationRadius(500.f);
	LampLight->SetCastShadows(false);

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootScene);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);

	Prompt = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Prompt"));
	Prompt->SetupAttachment(RootScene);
	Prompt->SetRelativeLocation(FVector(0.f, 0.f, 260.f));
	Prompt->SetHorizontalAlignment(EHTA_Center);
	Prompt->SetWorldSize(30.f);
	Prompt->SetText(FText::FromString(TEXT("[E]")));
	Prompt->SetVisibility(false);
}

void APowerGenerator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Trigger->SetSphereRadius(UseDistance);
	HW2::Paint(Body, FLinearColor(0.12f, 0.13f, 0.16f));
	RefreshVisuals();
}

void APowerGenerator::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &APowerGenerator::OnTriggerBegin);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &APowerGenerator::OnTriggerEnd);
}

void APowerGenerator::RefreshVisuals()
{
	// Red = no power, green = running.
	const FLinearColor C = bPowered ? FLinearColor(0.05f, 1.f, 0.15f) : FLinearColor(1.f, 0.05f, 0.05f);
	HW2::Paint(Lamp, C);
	LampLight->SetLightColor(C);
}

void APowerGenerator::OnTriggerBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	ACharacter* Char = Cast<ACharacter>(Other);
	APlayerController* PC = Char ? Cast<APlayerController>(Char->GetController()) : nullptr;
	if (!PC) return;

	bPlayerNear = true;
	Prompt->SetVisibility(true);
	EnableInput(PC);
	if (!bBound && InputComponent)
	{
		FInputKeyBinding& B = InputComponent->BindKey(EKeys::E, IE_Pressed, this, &APowerGenerator::Use);
		B.bConsumeInput = false;
		bBound = true;
	}
}

void APowerGenerator::OnTriggerEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32)
{
	ACharacter* Char = Cast<ACharacter>(Other);
	APlayerController* PC = Char ? Cast<APlayerController>(Char->GetController()) : nullptr;
	if (!PC) return;

	bPlayerNear = false;
	Prompt->SetVisibility(false);
	DisableInput(PC);
}

void APowerGenerator::SetPower(bool bOn)
{
	bPowered = bOn;
	RefreshVisuals();
	for (AActor* Target : Targets)
	{
		if (Target && Target->GetClass()->ImplementsInterface(UActivatable::StaticClass()))
		{
			IActivatable::Execute_SetPowered(Target, bOn);
		}
	}
}

void APowerGenerator::Use()
{
	if (!bPlayerNear) return;

	if (bPowered && !bToggle) return;

	if (!bPowered)
	{
		UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
		UInteractInventory* Inv = GI ? GI->GetSubsystem<UInteractInventory>() : nullptr;
		if (!Inv || !Inv->HasItem(RequiredItem))
		{
			UGameMessages::Post(this, 3.f, FColor(255, 90, 80), TEXT("Генератору нужна батарейка"));
			ReaperFX::PlayAt(this, TEXT("SW_Error"), GetActorLocation());
			return;
		}
		SetPower(true);
		UGameMessages::Post(this, 4.f, FColor(120, 255, 140), TEXT("Заработало йоу!"));
		ReaperFX::PlayAt(this, TEXT("SW_PowerOn"), GetActorLocation());
		ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 100), FLinearColor(0.5f, 2.f, 3.f), 40, 700.f, 0.9f, 0.05f, -300.f, 40000.f);
	}
	else
	{
		SetPower(false);
		UGameMessages::Post(this, 3.f, FColor(255, 170, 60), TEXT("Не заработало йоу!"));
	}
}

void APowerGenerator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Time += DeltaSeconds;
	// Powered lamp gently pulses, unpowered lamp stays steady.
	LampLight->SetIntensity(bPowered ? 5000.f + FMath::Sin(Time * 5.f) * 1500.f : 3000.f);

	if (bPlayerNear)
	{
		if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector ToCam = Cam->GetCameraLocation() - Prompt->GetComponentLocation();
			Prompt->SetWorldRotation(FRotator(0.f, ToCam.Rotation().Yaw, 0.f));
		}
	}
}
