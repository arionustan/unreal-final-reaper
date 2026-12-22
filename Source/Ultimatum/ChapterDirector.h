// Ultimatum: директор главы.
// При старте уровня: чёрный экран, название главы, потом картинка и первая сцена.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChapterDirector.generated.h"

class AStoryTrigger;

UCLASS()
class ULTIMATUM_API AChapterDirector : public AActor
{
	GENERATED_BODY()

public:
	AChapterDirector();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Chapter")
	FText ChapterTitle;

	UPROPERTY(EditAnywhere, Category = "Chapter")
	FText ChapterSubtitle;

	UPROPERTY(EditAnywhere, Category = "Chapter", meta = (ClampMin = "1.0"))
	float TitleDuration = 5.0f;

	/** Цель в начале главы */
	UPROPERTY(EditAnywhere, Category = "Chapter")
	FText StartObjective;

	/** Первая сцена, запускается после заставки */
	UPROPERTY(EditAnywhere, Category = "Chapter")
	AStoryTrigger* OpeningTrigger = nullptr;

	/** Размер всего текста на экране */
	UPROPERTY(EditAnywhere, Category = "Chapter", meta = (ClampMin = "0.3"))
	float TextScale = 1.0f;

private:
	void StartChapter();
	void AfterTitle();

	FTimerHandle ChapterTimer;
	int32 HudRetries = 0;
};
