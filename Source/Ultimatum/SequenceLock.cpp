#include "SequenceLock.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "PuzzlePlate.h"
#include "HW2Util.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "TimerManager.h"

static UStaticMeshComponent* MakeLamp(AActor* Owner, USceneComponent* Parent, const TCHAR* Name)
{
	UStaticMeshComponent* L = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
	L->SetupAttachment(Parent);
	L->SetStaticMesh(HW2::CubeMesh());
	L->SetMaterial(0, HW2::BaseMaterial());
	L->SetRelativeScale3D(FVector(0.15f, 0.6f, 0.6f));
	L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return L;
}

ASequenceLock::ASequenceLock()
{
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetupAttachment(RootScene);
	Board->SetStaticMesh(HW2::CubeMesh());
	Board->SetMaterial(0, HW2::BaseMaterial());
	Board->SetRelativeScale3D(FVector(0.1f, 3.6f, 1.2f));
	Board->SetRelativeLocation(FVector(10.f, 0.f, 0.f));
	Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Lamp0 = MakeLamp(this, RootScene, TEXT("Lamp0"));
	Lamp1 = MakeLamp(this, RootScene, TEXT("Lamp1"));
	Lamp2 = MakeLamp(this, RootScene, TEXT("Lamp2"));
	Lamp3 = MakeLamp(this, RootScene, TEXT("Lamp3"));

	Title = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Title"));
	Title->SetupAttachment(RootScene);
	Title->SetRelativeLocation(FVector(-10.f, 0.f, 75.f));
	Title->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Title->SetHorizontalAlignment(EHTA_Center);
	Title->SetWorldSize(28.f);
	Title->SetText(FText::FromString(TEXT("Нет энергии")));
}

void ASequenceLock::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	HW2::Paint(Board, FLinearColor(0.05f, 0.05f, 0.06f));
	const int32 N = FMath::Clamp(CorrectOrder.Num(), 1, 4);
	const TArray<UStaticMeshComponent*> L = Lamps();
	for (int32 i = 0; i < 4; ++i)
	{
		// Read left to right from the player's side (the lock faces -X, so +Y is the player's right).
		const float Y = (i - (N - 1) * 0.5f) * 90.f;
		L[i]->SetRelativeLocation(FVector(0.f, Y, 0.f));
		L[i]->SetVisibility(i < N);
	}
	ShowClue(!bNeedsPower || bPowered);
}

void ASequenceLock::ShowClue(bool bShow)
{
	const TArray<UStaticMeshComponent*> L = Lamps();
	for (int32 i = 0; i < 4; ++i)
	{
		const APuzzlePlate* P = CorrectOrder.IsValidIndex(i) ? CorrectOrder[i].Get() : nullptr;
		HW2::Paint(L[i], (bShow && P) ? P->PlateColor * 2.f : FLinearColor(0.02f, 0.02f, 0.02f));
	}
	Title->SetText(FText::FromString(bShow ? TEXT("В порядке 1-2-3") : TEXT("Нет энергии")));
	Title->SetTextRenderColor(bShow ? FColor(60, 255, 90) : FColor(255, 40, 40));
}

void ASequenceLock::SetPowered_Implementation(bool bNewPowered)
{
	bPowered = bNewPowered;
	ShowClue(!bNeedsPower || bPowered);
}

void ASequenceLock::ResetPlates()
{
	for (APuzzlePlate* P : AllPlates)
	{
		if (P) P->SetPlateState(0);
	}
}

void ASequenceLock::PlateStepped(APuzzlePlate* Plate)
{
	if (bSolved || !Plate) return;
	if (bNeedsPower && !bPowered)
	{
		UGameMessages::Post(this, 3.f, FColor(255, 170, 60), TEXT("Нет энергии. Сначала запусти генератор"));
		ReaperFX::PlayAt(this, TEXT("SW_Error"), Plate->GetActorLocation(), 0.7f);
		return;
	}
	GetWorldTimerManager().ClearTimer(ResetTimer);

	if (CorrectOrder.IsValidIndex(Step) && CorrectOrder[Step] == Plate)
	{
		Plate->SetPlateState(1);
		++Step;
		if (Step >= CorrectOrder.Num())
		{
			bSolved = true;
			Title->SetText(FText::FromString(TEXT("Разблокировано")));
			for (AActor* T : Targets)
			{
				if (T && T->GetClass()->ImplementsInterface(UActivatable::StaticClass()))
				{
					IActivatable::Execute_SetPowered(T, true);
				}
			}
			UGameMessages::Post(this, 5.f, FColor(120, 255, 140), TEXT("Головоломка решена! Тайная комната открыта, берегись Василиска."));
			ReaperFX::Play2D(this, TEXT("SW_Solved"));
			ReaperFX::Burst(GetWorld(), GetActorLocation(), FLinearColor(0.5f, 3.f, 0.8f), 50, 600.f, 1.2f, 0.06f, 200.f, 50000.f);
		}
		else
		{
			UGameMessages::Post(this, 2.f, FColor(120, 220, 255), FString::Printf(TEXT("Правильно %d/%d"), Step, CorrectOrder.Num()));
			ReaperFX::PlayAt(this, TEXT("SW_Ding"), Plate->GetActorLocation(), 1.f, 1.f + 0.12f * Step);
		}
	}
	else
	{
		// Wrong plate: everything flashes red, then the sequence starts again.
		Step = 0;
		for (APuzzlePlate* P : AllPlates)
		{
			if (P) P->SetPlateState(2);
		}
		GetWorldTimerManager().SetTimer(ResetTimer, this, &ASequenceLock::ResetPlates, 0.8f, false);
		UGameMessages::Post(this, 3.f, FColor(255, 90, 80), TEXT("Неправильно! Походу ты немного тугодум"));
		ReaperFX::PlayAt(this, TEXT("SW_Error"), Plate->GetActorLocation());
	}
}
