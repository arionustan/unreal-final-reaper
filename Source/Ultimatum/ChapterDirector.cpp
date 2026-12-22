// Ultimatum: директор главы.

#include "ChapterDirector.h"

#include "StoryTrigger.h"
#include "UltimatumHUD.h"
#include "Components/BillboardComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AChapterDirector::AChapterDirector()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Icon"));
}

void AChapterDirector::BeginPlay()
{
	Super::BeginPlay();
	// HUD создаётся чуть позже, поэтому стартуем со следующего кадра
	GetWorldTimerManager().SetTimerForNextTick(this, &AChapterDirector::StartChapter);
}

void AChapterDirector::StartChapter()
{
	AUltimatumHUD* HUD = AUltimatumHUD::Get(this);
	if (!HUD)
	{
		if (++HudRetries < 30)
		{
			GetWorldTimerManager().SetTimerForNextTick(this, &AChapterDirector::StartChapter);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("ChapterDirector: UltimatumHUD not found. Set GameMode Override to UltimatumGameMode in World Settings."));
		}
		return;
	}

	HUD->SetTextScale(TextScale);
	HUD->SetFadeInstant(1.0f);
	HUD->ShowTitle(ChapterTitle, ChapterSubtitle, TitleDuration);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetIgnoreMoveInput(true);
	}

	GetWorldTimerManager().SetTimer(ChapterTimer, this, &AChapterDirector::AfterTitle, TitleDuration, false);
}

void AChapterDirector::AfterTitle()
{
	if (AUltimatumHUD* HUD = AUltimatumHUD::Get(this))
	{
		HUD->FadeTo(0.0f, 2.5f);
		if (!StartObjective.IsEmpty())
		{
			HUD->SetObjective(StartObjective);
		}
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->ResetIgnoreMoveInput();
	}

	if (OpeningTrigger)
	{
		OpeningTrigger->StartStory();
	}
}
