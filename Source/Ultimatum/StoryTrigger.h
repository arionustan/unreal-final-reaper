// Ultimatum: сюжетный триггер.
// Игрок заходит в зону (или сцену запускает другой триггер), и проигрываются шаги:
// реплики, мысли и выборы под таймером (клавиши 1, 2, 3).
// Выборы ставят флаги, а флаги включают или выключают шаги в следующих сценах.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UltimatumTypes.h"
#include "StoryTrigger.generated.h"

class UBoxComponent;

UCLASS()
class ULTIMATUM_API AStoryTrigger : public AActor
{
	GENERATED_BODY()

public:
	AStoryTrigger();

	/** Запустить сцену вручную (из другого триггера или директора главы) */
	UFUNCTION(BlueprintCallable, Category = "Story")
	void StartStory();

	bool IsFinished() const { return bFinished; }

protected:
	virtual void BeginPlay() override;

	/** Зона срабатывания (размер меняется через Box Extent) */
	UPROPERTY(VisibleAnywhere, Category = "Story")
	UBoxComponent* Box;

	/** Шаги сцены по порядку */
	UPROPERTY(EditAnywhere, Category = "Story")
	TArray<FStoryStep> Steps;

	/** Срабатывать, когда игрок входит в зону */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bStartOnOverlap = true;

	/** Запретить ходить, пока идёт сцена */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bLockPlayer = false;

	/** Новая цель после сцены (пусто = не менять) */
	UPROPERTY(EditAnywhere, Category = "Story")
	FText ObjectiveOnEnd;

	/** Сцена сработает только после того, как закончится этот триггер */
	UPROPERTY(EditAnywhere, Category = "Story")
	AStoryTrigger* RequiredTrigger = nullptr;

	/** Сразу после этой сцены запустить следующую */
	UPROPERTY(EditAnywhere, Category = "Story")
	AStoryTrigger* NextTrigger = nullptr;

	/** Показать эти объекты в начале сцены */
	UPROPERTY(EditAnywhere, Category = "Story")
	TArray<AActor*> RevealOnStart;

	/** Спрятать эти объекты в конце сцены */
	UPROPERTY(EditAnywhere, Category = "Story")
	TArray<AActor*> HideOnEnd;

	/** Затемнить экран в конце (финал главы) */
	UPROPERTY(EditAnywhere, Category = "Story")
	bool bFadeOutAtEnd = false;

	/** Заставка поверх затемнения в конце */
	UPROPERTY(EditAnywhere, Category = "Story")
	FText EndTitle;

	UPROPERTY(EditAnywhere, Category = "Story")
	FText EndSubtitle;

	/** Пауза между репликами, сек */
	UPROPERTY(EditAnywhere, Category = "Story")
	float GapBetweenLines = 0.35f;

private:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void PlayNext();
	void ShowLine(const FDialogueLine& Line);
	bool IsStepAllowed(const FStoryStep& Step) const;
	void OpenChoice(const FStoryStep& Step);
	void ResolveChoice(int32 Picked);
	void OnChoiceTimeout();
	void Finish();

	void Choose1() { if (bWaitingChoice) ResolveChoice(0); }
	void Choose2() { if (bWaitingChoice) ResolveChoice(1); }
	void Choose3() { if (bWaitingChoice) ResolveChoice(2); }

	int32 StepIndex = 0;
	TArray<FDialogueLine> Pending;
	FStoryStep ActiveChoice;
	bool bWaitingChoice = false;

	bool bStarted = false;
	bool bFinished = false;
	FTimerHandle LineTimer;
	FTimerHandle ChoiceTimer;
};
