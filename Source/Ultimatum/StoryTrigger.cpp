// Ultimatum: сюжетный триггер.

#include "StoryTrigger.h"

#include "StoryState.h"
#include "UltimatumHUD.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AStoryTrigger::AStoryTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(150.0f, 150.0f, 150.0f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->ShapeColor = FColor(255, 60, 200);
	RootComponent = Box;
}

void AStoryTrigger::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &AStoryTrigger::OnOverlap);

	// Клавиши выбора. Не "съедаем" ввод, чтобы работали все триггеры и управление
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		EnableInput(PC);
		if (InputComponent)
		{
			InputComponent->BindKey(EKeys::One, IE_Pressed, this, &AStoryTrigger::Choose1).bConsumeInput = false;
			InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AStoryTrigger::Choose2).bConsumeInput = false;
			InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AStoryTrigger::Choose3).bConsumeInput = false;
			InputComponent->BindKey(EKeys::NumPadOne, IE_Pressed, this, &AStoryTrigger::Choose1).bConsumeInput = false;
			InputComponent->BindKey(EKeys::NumPadTwo, IE_Pressed, this, &AStoryTrigger::Choose2).bConsumeInput = false;
			InputComponent->BindKey(EKeys::NumPadThree, IE_Pressed, this, &AStoryTrigger::Choose3).bConsumeInput = false;
		}
	}
}

void AStoryTrigger::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bStartOnOverlap && OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(this, 0))
	{
		StartStory();
	}
}

void AStoryTrigger::StartStory()
{
	if (bStarted)
	{
		return;
	}
	if (RequiredTrigger && !RequiredTrigger->IsFinished())
	{
		return;
	}
	bStarted = true;

	for (AActor* A : RevealOnStart)
	{
		if (A)
		{
			A->SetActorHiddenInGame(false);
			A->SetActorEnableCollision(true);
		}
	}

	if (bLockPlayer)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->SetIgnoreMoveInput(true);
		}
	}

	StepIndex = 0;
	Pending.Reset();
	PlayNext();
}

static float AutoDuration(const FDialogueLine& Line)
{
	return Line.Duration > 0.0f
		? Line.Duration
		: FMath::Clamp(1.6f + Line.Text.ToString().Len() * 0.055f, 2.0f, 8.0f);
}

void AStoryTrigger::ShowLine(const FDialogueLine& Line)
{
	const float Duration = AutoDuration(Line);
	if (AUltimatumHUD* HUD = AUltimatumHUD::Get(this))
	{
		HUD->ShowLine(Line, Duration);
	}
	GetWorldTimerManager().SetTimer(LineTimer, this, &AStoryTrigger::PlayNext, Duration + GapBetweenLines, false);
}

bool AStoryTrigger::IsStepAllowed(const FStoryStep& Step) const
{
	const UStoryState* State = UStoryState::Get(this);
	if (!State)
	{
		return Step.RequiredFlag.IsNone();
	}
	if (!Step.RequiredFlag.IsNone() && !State->HasFlag(Step.RequiredFlag))
	{
		return false;
	}
	if (!Step.ForbiddenFlag.IsNone() && State->HasFlag(Step.ForbiddenFlag))
	{
		return false;
	}
	return true;
}

void AStoryTrigger::PlayNext()
{
	// Сначала ответы на последний выбор
	if (Pending.Num() > 0)
	{
		const FDialogueLine Line = Pending[0];
		Pending.RemoveAt(0);
		ShowLine(Line);
		return;
	}

	while (StepIndex < Steps.Num())
	{
		const FStoryStep& Step = Steps[StepIndex];
		++StepIndex;

		if (!IsStepAllowed(Step))
		{
			continue;
		}

		if (Step.Options.Num() > 0)
		{
			OpenChoice(Step);
			return;
		}

		if (!Step.Line.Text.IsEmpty())
		{
			ShowLine(Step.Line);
			return;
		}
	}

	Finish();
}

void AStoryTrigger::OpenChoice(const FStoryStep& Step)
{
	ActiveChoice = Step;
	bWaitingChoice = true;

	AUltimatumHUD* HUD = AUltimatumHUD::Get(this);
	const float Time = FMath::Max(1.0f, Step.ChoiceTime);

	if (HUD)
	{
		// вопрос висит, пока игрок думает
		if (!Step.Line.Text.IsEmpty())
		{
			HUD->ShowLine(Step.Line, Time + 0.5f);
		}

		TArray<FText> Labels;
		for (const FChoiceOption& O : Step.Options)
		{
			Labels.Add(O.Label);
		}
		HUD->ShowChoices(Labels, Step.TimeoutLabel, Time);
	}

	GetWorldTimerManager().SetTimer(ChoiceTimer, this, &AStoryTrigger::OnChoiceTimeout, Time, false);
}

void AStoryTrigger::OnChoiceTimeout()
{
	if (!bWaitingChoice)
	{
		return;
	}
	const int32 Def = ActiveChoice.DefaultOption;
	ResolveChoice(ActiveChoice.Options.IsValidIndex(Def) ? Def : -1);
}

void AStoryTrigger::ResolveChoice(int32 Picked)
{
	if (!bWaitingChoice)
	{
		return;
	}
	if (Picked >= 0 && !ActiveChoice.Options.IsValidIndex(Picked))
	{
		return; // нажали 3, а вариантов два
	}

	bWaitingChoice = false;
	GetWorldTimerManager().ClearTimer(ChoiceTimer);

	UStoryState* State = UStoryState::Get(this);
	if (Picked >= 0)
	{
		const FChoiceOption& O = ActiveChoice.Options[Picked];
		Pending = O.Response;
		if (State)
		{
			State->SetFlag(O.SetFlag);
		}
	}
	else
	{
		Pending = ActiveChoice.TimeoutResponse;
		if (State)
		{
			State->SetFlag(ActiveChoice.TimeoutFlag);
		}
	}

	if (AUltimatumHUD* HUD = AUltimatumHUD::Get(this))
	{
		HUD->HideChoices(Picked);
		HUD->ShowLine(FDialogueLine(), 0.0f); // убрать вопрос
	}

	GetWorldTimerManager().SetTimer(LineTimer, this, &AStoryTrigger::PlayNext, 0.5f, false);
}

void AStoryTrigger::Finish()
{
	bFinished = true;

	AUltimatumHUD* HUD = AUltimatumHUD::Get(this);
	if (HUD && !ObjectiveOnEnd.IsEmpty())
	{
		HUD->SetObjective(ObjectiveOnEnd);
	}

	for (AActor* A : HideOnEnd)
	{
		if (A)
		{
			A->SetActorHiddenInGame(true);
			A->SetActorEnableCollision(false);
		}
	}

	if (bFadeOutAtEnd && HUD)
	{
		HUD->FadeTo(1.0f, 2.5f);
		if (!EndTitle.IsEmpty())
		{
			HUD->ShowTitle(EndTitle, EndSubtitle, 9.0f);
		}
	}

	// разблокировать игрока (кроме финала главы)
	if (bLockPlayer && !bFadeOutAtEnd)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->ResetIgnoreMoveInput();
		}
	}

	if (NextTrigger)
	{
		NextTrigger->StartStory();
	}

	// Триггеры, которые ждали этот: если игрок уже стоит в их зоне, запускаем
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Pawn)
	{
		for (TActorIterator<AStoryTrigger> It(GetWorld()); It; ++It)
		{
			AStoryTrigger* T = *It;
			if (T && T != this && T->RequiredTrigger == this && T->bStartOnOverlap && T->Box->IsOverlappingActor(Pawn))
			{
				T->StartStory();
			}
		}
	}
}
