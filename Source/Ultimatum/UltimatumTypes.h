// Ultimatum: общие типы. Реплика, вариант ответа, шаг сцены.

#pragma once

#include "CoreMinimal.h"
#include "UltimatumTypes.generated.h"

/** Одна реплика или мысль */
USTRUCT(BlueprintType)
struct FDialogueLine
{
	GENERATED_BODY()

	/** Кто говорит. Пусто = описание события */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText Speaker;

	/** Текст реплики */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue", meta = (MultiLine = true))
	FText Text;

	/** Сколько секунд показывать. 0 = посчитать по длине текста */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	float Duration = 0.0f;

	/** Цвет имени говорящего */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FLinearColor SpeakerColor = FLinearColor(0.85f, 0.85f, 0.85f, 1.0f);

	/** Мысль (голубоватый текст), а не реплика вслух */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	bool bThought = false;
};

/** Вариант ответа игрока */
USTRUCT(BlueprintType)
struct FChoiceOption
{
	GENERATED_BODY()

	/** Короткая надпись на кнопке */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FText Label;

	/** Что прозвучит после выбора */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	TArray<FDialogueLine> Response;

	/** Флаг, который игра запомнит (для последствий позже) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choice")
	FName SetFlag;
};

/** Шаг сцены: реплика и, если нужно, выбор */
USTRUCT(BlueprintType)
struct FStoryStep
{
	GENERATED_BODY()

	/** Реплика. Если есть варианты ответа, это вопрос, на который отвечают */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	FDialogueLine Line;

	/** Варианты ответа (клавиши 1, 2, 3). Пусто = просто реплика */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	TArray<FChoiceOption> Options;

	/** Секунд на выбор */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	float ChoiceTime = 7.0f;

	/** Какой вариант выбрать, если время вышло. -1 = молчание */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	int32 DefaultOption = -1;

	/** Подсказка, что будет при молчании (например, "Промолчать") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	FText TimeoutLabel;

	/** Что прозвучит, если игрок промолчал */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	TArray<FDialogueLine> TimeoutResponse;

	/** Флаг за молчание */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	FName TimeoutFlag;

	/** Показывать шаг, только если флаг есть */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	FName RequiredFlag;

	/** Показывать шаг, только если флага нет */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step")
	FName ForbiddenFlag;
};
