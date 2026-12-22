// Ultimatum: осматриваемый предмет.

#include "InspectableActor.h"

#include "UltimatumHUD.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AInspectableActor::AInspectableActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->SetSphereRadius(Radius);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetRelativeScale3D(FVector(0.3f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}

	Prompt = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Prompt"));
	Prompt->SetupAttachment(Trigger);
	Prompt->SetRelativeLocation(FVector(0.f, 0.f, PromptHeight));
	Prompt->SetHorizontalAlignment(EHTA_Center);
	Prompt->SetVerticalAlignment(EVRTA_TextCenter);
	Prompt->SetWorldSize(24.f);
	Prompt->SetTextRenderColor(FColor::White);
	Prompt->SetText(FText::FromString(TEXT("[E]")));
	Prompt->SetHiddenInGame(true);
}

void AInspectableActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Trigger->SetSphereRadius(Radius);
	Prompt->SetRelativeLocation(FVector(0.f, 0.f, PromptHeight));
}

void AInspectableActor::BeginPlay()
{
	Super::BeginPlay();

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AInspectableActor::OnEnter);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &AInspectableActor::OnExit);

	// Клавиша E. bConsumeInput = false, чтобы E работала у всех предметов на уровне
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		EnableInput(PC);
		if (InputComponent)
		{
			FInputKeyBinding& Binding = InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AInspectableActor::Inspect);
			Binding.bConsumeInput = false;
		}
	}

	// Если игрок появился уже внутри зоны
	TArray<AActor*> Inside;
	Trigger->GetOverlappingActors(Inside);
	for (AActor* A : Inside)
	{
		if (IsPlayer(A))
		{
			bPlayerInside = true;
			Prompt->SetHiddenInGame(false);
		}
	}
}

void AInspectableActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Подсказка всегда смотрит в камеру
	if (bPlayerInside)
	{
		if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector ToCamera = Cam->GetCameraLocation() - Prompt->GetComponentLocation();
			Prompt->SetWorldRotation(FRotator(0.f, ToCamera.Rotation().Yaw, 0.f));
		}
	}
}

bool AInspectableActor::IsPlayer(const AActor* Actor) const
{
	return Actor && Actor == UGameplayStatics::GetPlayerPawn(this, 0);
}

void AInspectableActor::OnEnter(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (IsPlayer(OtherActor))
	{
		bPlayerInside = true;
		Prompt->SetHiddenInGame(false);
	}
}

void AInspectableActor::OnExit(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (IsPlayer(OtherActor))
	{
		bPlayerInside = false;
		Prompt->SetHiddenInGame(true);
	}
}

void AInspectableActor::Inspect()
{
	if (!bPlayerInside || Thoughts.Num() == 0)
	{
		return;
	}

	const FText& Thought = Thoughts[NextThought];
	NextThought = (NextThought + 1) % Thoughts.Num();

	FDialogueLine Line;
	Line.Speaker = Speaker;
	Line.Text = Thought;
	Line.bThought = true;
	Line.SpeakerColor = FLinearColor(0.6f, 0.8f, 1.0f, 1.0f);

	if (AUltimatumHUD* HUD = AUltimatumHUD::Get(this))
	{
		HUD->ShowLine(Line, ThoughtDuration);
	}
	else if (GEngine)
	{
		// запасной вариант, если HUD не наш
		GEngine->AddOnScreenDebugMessage(-1, ThoughtDuration, FColor::White, Thought.ToString(), true, FVector2D(1.6f, 1.6f));
	}
}
