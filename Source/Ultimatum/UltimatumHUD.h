// Ultimatum: экранный интерфейс. Субтитры, мысли, цель, заставка главы, затемнение.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UltimatumTypes.h"
#include "UltimatumHUD.generated.h"

UCLASS()
class ULTIMATUM_API AUltimatumHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Показать реплику или мысль внизу экрана */
	void ShowLine(const FDialogueLine& Line, float Duration);

	/** Текущая цель в левом верхнем углу */
	void SetObjective(const FText& InObjective);

	/** Большая заставка по центру (название главы, финал) */
	void ShowTitle(const FText& Title, const FText& Subtitle, float Duration);

	/** Плавное затемнение: 1 = чёрный экран, 0 = картинка */
	void FadeTo(float TargetAlpha, float Time);
	void SetFadeInstant(float Alpha);

	void SetTextScale(float InScale) { TextScale = FMath::Max(0.3f, InScale); }

	/** Варианты ответа с таймером (клавиши 1, 2, 3) */
	void ShowChoices(const TArray<FText>& Labels, const FText& TimeoutLabel, float Time);

	/** Убрать варианты. Picked = выбранный (подсветится), -1 = молчание */
	void HideChoices(int32 Picked);

	/** Держать текущую реплику на экране ещё Seconds секунд */
	void HoldLine(float Seconds) { LineTimeLeft = FMath::Max(LineTimeLeft, Seconds); }

	/** Найти HUD игрока */
	static AUltimatumHUD* Get(const UObject* WorldContext);

private:
	void DrawCentered(const FString& Str, float Y, float Scale, const FLinearColor& Color);
	static void WrapText(const FString& In, int32 MaxChars, TArray<FString>& Out);

	FDialogueLine CurrentLine;
	float LineTimeLeft = 0.0f;

	FText Objective;
	float ObjectiveAge = 100.0f;

	FText TitleText;
	FText TitleSub;
	float TitleTimeLeft = 0.0f;
	float TitleTotal = 0.0f;

	float FadeAlpha = 0.0f;
	float FadeFrom = 0.0f;
	float FadeTarget = 0.0f;
	float FadeTime = 0.0f;
	float FadeElapsed = 0.0f;

	float TextScale = 1.0f;

	TArray<FText> ChoiceLabels;
	FText ChoiceTimeoutLabel;
	float ChoiceTotal = 0.0f;
	float ChoiceLeft = 0.0f;
	bool bChoicesVisible = false;
	int32 PickedChoice = -1;
	float PickedFade = 0.0f;
};
