// Final: состояние одного прохождения игры (жизни, смерти, убийства, время).
// Это подсистема GameInstance, поэтому она живёт между уровнями: глава 1 -> глава 2 -> победа.
#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameRun.generated.h"

UCLASS()
class ULTIMATUM_API UGameRun : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	static UGameRun* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Новая игра из главного меню: все счётчики с нуля. */
	void StartNewRun();
	/** Перезапуск главы после поражения: жизни снова полные, время и счётчики остаются. */
	void RestartChapter();
	/** Победа: фиксируем итоговое время. */
	void MarkVictory();

	float GetElapsed() const;
	static FString FormatTime(float Seconds);

	UPROPERTY(BlueprintReadOnly, Category = "Run") int32 MaxLives = 3;
	UPROPERTY(BlueprintReadOnly, Category = "Run") int32 Lives = 3;
	UPROPERTY(BlueprintReadOnly, Category = "Run") int32 Deaths = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Run") int32 Kills = 0;

private:
	double RunStart = 0.0;
	double FinishTime = -1.0;
};
