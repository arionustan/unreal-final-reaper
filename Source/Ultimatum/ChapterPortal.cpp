#include "ChapterPortal.h"
#include "EnemyBase.h"
#include "EnemyWraith.h"
#include "FinalUI.h"
#include "GameMessages.h"
#include "GameRun.h"
#include "HeroCharacter.h"
#include "QuestGoal.h"
#include "ReaperFX.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor Sealed(1.f, 0.18f, 0.12f);
	const FLinearColor Opened(0.2f, 0.95f, 1.f);
}

AChapterPortal::AChapterPortal()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// Каменное основание.
	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(Root);
	Base->SetStaticMesh(Cyl.Object);
	Base->SetRelativeLocation(FVector(0.f, 0.f, 10.f));
	Base->SetRelativeScale3D(FVector(3.4f, 3.4f, 0.2f));

	// Светящееся кольцо-рамка (плоский цилиндр, поставленный вертикально).
	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(Root);
	Frame->SetStaticMesh(Cyl.Object);
	Frame->SetRelativeLocation(FVector(0.f, 0.f, 175.f));
	Frame->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Frame->SetRelativeScale3D(FVector(3.2f, 3.2f, 0.1f));
	Frame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Frame->SetCastShadow(false);

	// Внутренняя «пелена» портала.
	Veil = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Veil"));
	Veil->SetupAttachment(Root);
	Veil->SetStaticMesh(Cyl.Object);
	Veil->SetRelativeLocation(FVector(4.f, 0.f, 175.f));
	Veil->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Veil->SetRelativeScale3D(FVector(2.8f, 2.8f, 0.12f));
	Veil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Veil->SetCastShadow(false);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(FVector(120.f, 0.f, 180.f));
	Light->SetAttenuationRadius(1400.f);
	Light->SetIntensity(30000.f);
	Light->SetCastShadows(false);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetBoxExtent(FVector(90.f, 170.f, 170.f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 175.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
}

void AChapterPortal::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* Glow = ReaperFX::GlowMaterial())
	{
		FrameMID = UMaterialInstanceDynamic::Create(Glow, this);
		VeilMID = UMaterialInstanceDynamic::Create(Glow, this);
		Frame->SetMaterial(0, FrameMID);
		Veil->SetMaterial(0, VeilMID);
	}
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AChapterPortal::OnEnter);
	SetOpen(CheckConditions());
}

bool AChapterPortal::CheckConditions() const
{
	UWorld* W = GetWorld();
	if (!W) return false;
	if (bRequireEnemiesCleared)
	{
		if (AEnemyBase::CountAlive(W) > 0) return false;
	}
	if (bRequireQuest)
	{
		bool bAny = false;
		for (TActorIterator<AQuestGoal> It(W); It; ++It)
		{
			bAny = true;
			if (!It->bCompleted) return false;
		}
		if (!bAny) return true;
	}
	return true;
}

void AChapterPortal::SetOpen(bool bNewOpen)
{
	const bool bChanged = bNewOpen != bOpen;
	bOpen = bNewOpen;
	const FLinearColor C = bOpen ? Opened : Sealed;
	Light->SetLightColor(C);
	if (FrameMID) { FrameMID->SetVectorParameterValue(TEXT("Color"), C); FrameMID->SetScalarParameterValue(TEXT("Intensity"), bOpen ? 4.f : 2.f); }
	// Пелена внутри кольца тёмная, чтобы портал читался как проход, а не как сплошной светящийся диск.
	if (VeilMID) { VeilMID->SetVectorParameterValue(TEXT("Color"), bOpen ? FLinearColor(0.02f, 0.12f, 0.22f) : FLinearColor(0.15f, 0.02f, 0.02f)); VeilMID->SetScalarParameterValue(TEXT("Intensity"), bOpen ? 1.f : 0.6f); }
	if (bChanged && bOpen && HasActorBegunPlay())
	{
		ReaperFX::Play2D(this, TEXT("SW_Objective"));
		ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 175), Opened * 4.f, 70, 900.f, 1.4f, 0.06f, 150.f, 60000.f);
		if (UGameMessages* M = UGameMessages::Get(this))
		{
			M->SetObjective(OpenedObjective);
			M->ShowBanner(TEXT("ПОРТАЛ ОТКРЫТ"), OpenedObjective, 3.5f);
		}
	}
}

void AChapterPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	HintCooldown -= DeltaSeconds;

	CheckTimer -= DeltaSeconds;
	if (CheckTimer <= 0.f && !bOpen)
	{
		CheckTimer = 0.3f;
		if (CheckConditions()) SetOpen(true);
	}

	// Пелена медленно вращается и «дышит».
	Veil->AddLocalRotation(FRotator(0.f, DeltaSeconds * (bOpen ? 90.f : 20.f), 0.f));
	const float Pulse = 1.f + 0.06f * FMath::Sin(Clock * (bOpen ? 4.f : 1.5f));
	Veil->SetRelativeScale3D(FVector(2.8f * Pulse, 2.8f * Pulse, 0.12f));
	Light->SetIntensity((bOpen ? 32000.f : 9000.f) * Pulse);

	FxTimer -= DeltaSeconds;
	if (FxTimer <= 0.f)
	{
		FxTimer = bOpen ? 0.08f : 0.25f;
		const float A = Clock * 3.f;
		const FVector P = GetActorLocation() + FVector(0.f, FMath::Cos(A) * 150.f, 175.f + FMath::Sin(A) * 150.f);
		ReaperFX::Burst(GetWorld(), P, (bOpen ? Opened : Sealed) * 3.f, bOpen ? 6 : 3, 120.f, 0.7f, 0.05f, 60.f, 0.f);
	}
}

void AChapterPortal::OnEnter(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	AHeroCharacter* Hero = Cast<AHeroCharacter>(Other);
	if (!Hero || Hero->bIsDead || bUsed) return;
	if (!bOpen)
	{
		if (HintCooldown <= 0.f)
		{
			HintCooldown = 2.f;
			UGameMessages::Post(this, 2.5f, FColor(255, 120, 90), LockedHint);
			ReaperFX::PlayAt(this, TEXT("SW_Error"), GetActorLocation());
		}
		return;
	}
	bUsed = true;
	ReaperFX::Play2D(this, TEXT("SW_Victory"));
	ReaperFX::Burst(GetWorld(), Hero->GetActorLocation(), Opened * 5.f, 90, 1000.f, 1.2f, 0.07f, 300.f, 80000.f);
	Hero->GetMesh()->SetVisibility(false, true);
	if (UGameMessages* M = UGameMessages::Get(this))
	{
		M->ShowBanner(NextLevel.IsEmpty() ? TEXT("ПОБЕДА") : TEXT("ГЛАВА ПРОЙДЕНА"), NextLevel.IsEmpty() ? TEXT("") : TEXT("Портал уносит тебя дальше..."), 2.f);
	}
	GetWorldTimerManager().SetTimer(EnterTimer, this, &AChapterPortal::Enter, 1.4f, false);
}

void AChapterPortal::Enter()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return;
	if (NextLevel.IsEmpty()) FinalUI::ShowVictory(PC);
	else FinalUI::Travel(PC, NextLevel);
}
