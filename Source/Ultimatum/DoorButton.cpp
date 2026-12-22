#include "DoorButton.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "DoorBase.h"
#include "HW2Util.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

ADoorButton::ADoorButton()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(RootScene);
	Base->SetStaticMesh(HW2::CubeMesh());
	Base->SetMaterial(0, HW2::BaseMaterial());
	Base->SetRelativeScale3D(FVector(0.4f, 0.4f, 1.0f));
	Base->SetRelativeLocation(FVector(0.f, 0.f, 50.f));

	Pad = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pad"));
	Pad->SetupAttachment(RootScene);
	Pad->SetStaticMesh(HW2::CubeMesh());
	Pad->SetMaterial(0, HW2::BaseMaterial());
	Pad->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.1f));
	Pad->SetRelativeLocation(FVector(0.f, 0.f, 105.f));
	Pad->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PadLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PadLight"));
	PadLight->SetupAttachment(RootScene);
	PadLight->SetRelativeLocation(FVector(0.f, 0.f, 140.f));
	PadLight->SetIntensity(2500.f);
	PadLight->SetAttenuationRadius(300.f);
	PadLight->SetCastShadows(false);

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootScene);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);

	Prompt = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Prompt"));
	Prompt->SetupAttachment(RootScene);
	Prompt->SetRelativeLocation(FVector(0.f, 0.f, 190.f));
	Prompt->SetHorizontalAlignment(EHTA_Center);
	Prompt->SetWorldSize(32.f);
	Prompt->SetText(FText::FromString(TEXT("[E]")));
	Prompt->SetVisibility(false);
}

void ADoorButton::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Trigger->SetSphereRadius(PressDistance);
	HW2::Paint(Base, FLinearColor(0.15f, 0.15f, 0.18f));
	RefreshVisuals();
}

void ADoorButton::RefreshVisuals()
{
	// The button light shows the state of the connected door: green = unlocked, red = locked, white = not connected.
	FLinearColor C(0.8f, 0.8f, 0.8f);
	if (TargetDoor)
	{
		C = TargetDoor->bOpenable ? FLinearColor(0.05f, 1.f, 0.15f) : FLinearColor(1.f, 0.05f, 0.05f);
	}
	HW2::Paint(Pad, C);
	PadLight->SetLightColor(C);
}

void ADoorButton::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ADoorButton::OnTriggerBegin);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &ADoorButton::OnTriggerEnd);
}

void ADoorButton::OnTriggerBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	ACharacter* Char = Cast<ACharacter>(Other);
	APlayerController* PC = Char ? Cast<APlayerController>(Char->GetController()) : nullptr;
	if (!PC) return;

	bPlayerNear = true;
	Prompt->SetVisibility(true);
	EnableInput(PC);
	if (!bBound && InputComponent)
	{
		FInputKeyBinding& B = InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ADoorButton::Press);
		B.bConsumeInput = false;
		bBound = true;
	}
}

void ADoorButton::OnTriggerEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32)
{
	ACharacter* Char = Cast<ACharacter>(Other);
	APlayerController* PC = Char ? Cast<APlayerController>(Char->GetController()) : nullptr;
	if (!PC) return;

	bPlayerNear = false;
	Prompt->SetVisibility(false);
	DisableInput(PC);
}

void ADoorButton::Press()
{
	if (!bPlayerNear || !TargetDoor) return;

	TargetDoor->SetOpenable(bToggle ? !TargetDoor->bOpenable : true);
	ReaperFX::PlayAt(this, TEXT("SW_Click"), GetActorLocation());
	UGameMessages::Post(this, 2.5f, FColor(120, 255, 140), TEXT("Ворота открыты"));
	RefreshVisuals();
}

void ADoorButton::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Keep the light in sync with the door (the door may be changed by something else).
	if (TargetDoor)
	{
		RefreshVisuals();
	}

	// Face the [E] prompt to the camera.
	if (bPlayerNear)
	{
		if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector ToCam = Cam->GetCameraLocation() - Prompt->GetComponentLocation();
			Prompt->SetWorldRotation(FRotator(0.f, ToCam.Rotation().Yaw, 0.f));
		}
	}
}
