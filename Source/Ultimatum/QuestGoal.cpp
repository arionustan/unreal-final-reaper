#include "QuestGoal.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "DashAbilityComponent.h"
#include "HW2Util.h"
#include "HeroCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AQuestGoal::AQuestGoal()
{
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Pedestal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pedestal"));
	Pedestal->SetupAttachment(RootScene);
	Pedestal->SetStaticMesh(HW2::CubeMesh());
	Pedestal->SetMaterial(0, HW2::BaseMaterial());
	Pedestal->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.f));
	Pedestal->SetRelativeLocation(FVector(0.f, 0.f, 50.f));

	Relic = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Relic"));
	Relic->SetupAttachment(RootScene);
	Relic->SetStaticMesh(HW2::CubeMesh());
	Relic->SetMaterial(0, HW2::BaseMaterial());
	Relic->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.35f));
	Relic->SetRelativeLocation(FVector(0.f, 0.f, 140.f));
	Relic->SetRelativeRotation(FRotator(45.f, 0.f, 45.f));
	Relic->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootScene);
	Light->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	Light->SetIntensity(9000.f);
	Light->SetAttenuationRadius(900.f);
	Light->SetLightColor(FLinearColor(1.f, 0.75f, 0.2f));

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(RootScene);
	Trigger->SetBoxExtent(FVector(200.f, 200.f, 120.f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootScene);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 260.f));
	Label->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(40.f);
	Label->SetTextRenderColor(FColor(255, 200, 60));
	Label->SetText(FText::FromString(TEXT("Реликвия Жнеца")));
}

void AQuestGoal::BeginPlay()
{
	Super::BeginPlay();
	HW2::Paint(Pedestal, FLinearColor(0.15f, 0.15f, 0.18f));
	HW2::Paint(Relic, FLinearColor(1.f, 0.7f, 0.1f) * 2.f);
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AQuestGoal::OnEnter);
	if (UGameMessages* M = UGameMessages::Get(this))
	{
		if (!Objective.IsEmpty()) M->SetObjective(Objective);
	}
	if (bGiveDash)
	{
		GetWorldTimerManager().SetTimer(DashTimer, this, &AQuestGoal::GiveDash, 0.3f, false);
	}
}

void AQuestGoal::GiveDash()
{
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!Player || Player->FindComponentByClass<UDashAbilityComponent>()) return;
	UDashAbilityComponent* Dash = NewObject<UDashAbilityComponent>(Player, TEXT("DashAbility"));
	Dash->RegisterComponent();
}

void AQuestGoal::OnEnter(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (bCompleted || !Cast<AHeroCharacter>(Other)) return;
	bCompleted = true;
	Label->SetText(FText::FromString(TEXT("Реликвия найдена")));
	Label->SetTextRenderColor(FColor(60, 255, 90));
	Light->SetLightColor(FLinearColor(0.2f, 1.f, 0.3f));
	if (UGameMessages* M = UGameMessages::Get(this))
	{
		M->SetObjective(TEXT("Квест завершён"));
		M->ShowBanner(TEXT("РЕЛИКВИЯ НАЙДЕНА"), TEXT("Портал в Арену душ открывается..."), 2.5f);
	}
	ReaperFX::Play2D(this, TEXT("SW_Victory"));
	ReaperFX::Burst(GetWorld(), Relic->GetComponentLocation(), FLinearColor(3.f, 2.2f, 0.4f), 80, 800.f, 1.8f, 0.06f, 150.f, 80000.f);
}
