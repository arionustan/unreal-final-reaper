// Ultimatum: экранный интерфейс.

#include "UltimatumHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AUltimatumHUD* AUltimatumHUD::Get(const UObject* WorldContext)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContext, 0);
	return PC ? Cast<AUltimatumHUD>(PC->GetHUD()) : nullptr;
}

void AUltimatumHUD::ShowLine(const FDialogueLine& Line, float Duration)
{
	CurrentLine = Line;
	LineTimeLeft = Duration;
}

void AUltimatumHUD::SetObjective(const FText& InObjective)
{
	Objective = InObjective;
	ObjectiveAge = 0.0f;
}

void AUltimatumHUD::ShowTitle(const FText& Title, const FText& Subtitle, float Duration)
{
	TitleText = Title;
	TitleSub = Subtitle;
	TitleTotal = FMath::Max(1.0f, Duration);
	TitleTimeLeft = TitleTotal;
}

void AUltimatumHUD::FadeTo(float TargetAlpha, float Time)
{
	FadeFrom = FadeAlpha;
	FadeTarget = FMath::Clamp(TargetAlpha, 0.0f, 1.0f);
	FadeTime = FMath::Max(0.01f, Time);
	FadeElapsed = 0.0f;
}

void AUltimatumHUD::SetFadeInstant(float Alpha)
{
	FadeAlpha = FadeFrom = FadeTarget = FMath::Clamp(Alpha, 0.0f, 1.0f);
	FadeTime = 0.0f;
	FadeElapsed = 0.0f;
}

void AUltimatumHUD::ShowChoices(const TArray<FText>& Labels, const FText& TimeoutLabel, float Time)
{
	ChoiceLabels = Labels;
	ChoiceTimeoutLabel = TimeoutLabel;
	ChoiceTotal = FMath::Max(0.5f, Time);
	ChoiceLeft = ChoiceTotal;
	bChoicesVisible = true;
	PickedChoice = -1;
	PickedFade = 0.0f;
}

void AUltimatumHUD::HideChoices(int32 Picked)
{
	bChoicesVisible = false;
	PickedChoice = Picked;
	PickedFade = 0.8f;
}

void AUltimatumHUD::WrapText(const FString& In, int32 MaxChars, TArray<FString>& Out)
{
	TArray<FString> Words;
	In.ParseIntoArray(Words, TEXT(" "), true);
	FString Current;
	for (const FString& Word : Words)
	{
		if (!Current.IsEmpty() && Current.Len() + 1 + Word.Len() > MaxChars)
		{
			Out.Add(Current);
			Current.Reset();
		}
		Current += Current.IsEmpty() ? Word : (TEXT(" ") + Word);
	}
	if (!Current.IsEmpty())
	{
		Out.Add(Current);
	}
}

void AUltimatumHUD::DrawCentered(const FString& Str, float Y, float Scale, const FLinearColor& Color)
{
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	float W = 0.0f, H = 0.0f;
	GetTextSize(Str, W, H, Font, Scale);
	const float X = (Canvas->ClipX - W) * 0.5f;
	// тень
	DrawText(Str, FLinearColor(0.0f, 0.0f, 0.0f, Color.A * 0.8f), X + 2.0f, Y + 2.0f, Font, Scale);
	DrawText(Str, Color, X, Y, Font, Scale);
}

void AUltimatumHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine)
	{
		return;
	}

	const float Dt = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
	const float ScreenW = Canvas->ClipX;
	const float ScreenH = Canvas->ClipY;
	const float UI = (ScreenH / 1080.0f) * TextScale;
	UFont* Font = GEngine->GetLargeFont();

	// ---- затемнение
	if (FadeElapsed < FadeTime)
	{
		FadeElapsed += Dt;
		FadeAlpha = FMath::Lerp(FadeFrom, FadeTarget, FMath::Clamp(FadeElapsed / FadeTime, 0.0f, 1.0f));
	}
	else
	{
		FadeAlpha = FadeTarget;
	}
	if (FadeAlpha > 0.001f)
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, FadeAlpha), 0.0f, 0.0f, ScreenW, ScreenH);
	}

	// ---- заставка
	if (TitleTimeLeft > 0.0f)
	{
		TitleTimeLeft -= Dt;
		const float Passed = TitleTotal - TitleTimeLeft;
		const float A = FMath::Clamp(FMath::Min(Passed / 1.2f, TitleTimeLeft / 1.2f), 0.0f, 1.0f);
		DrawCentered(TitleText.ToString(), ScreenH * 0.40f, 2.2f * UI, FLinearColor(0.85f, 0.08f, 0.08f, A));
		DrawCentered(TitleSub.ToString(), ScreenH * 0.40f + 70.0f * UI, 1.0f * UI, FLinearColor(0.95f, 0.95f, 0.95f, A));
	}

	// ---- цель
	if (!Objective.IsEmpty())
	{
		ObjectiveAge += Dt;
		// первые 2 секунды цель подсвечена
		const float Glow = FMath::Clamp(1.0f - (ObjectiveAge - 2.0f), 0.0f, 1.0f);
		const FLinearColor C = FMath::Lerp(FLinearColor(0.75f, 0.75f, 0.75f, 0.85f), FLinearColor(1.0f, 0.85f, 0.4f, 1.0f), Glow);
		const FString Str = FString(TEXT("> ")) + Objective.ToString();
		DrawText(Str, FLinearColor(0.0f, 0.0f, 0.0f, 0.7f), 42.0f * UI, 42.0f * UI, Font, 0.8f * UI);
		DrawText(Str, C, 40.0f * UI, 40.0f * UI, Font, 0.8f * UI);
	}

	// ---- варианты ответа
	if (bChoicesVisible || PickedFade > 0.0f)
	{
		if (bChoicesVisible)
		{
			ChoiceLeft = FMath::Max(0.0f, ChoiceLeft - Dt);
		}
		else
		{
			PickedFade -= Dt;
		}

		const int32 N = ChoiceLabels.Num();
		const float Scale = 0.85f * UI;
		const float Gap = 60.0f * UI;
		const float Y = ScreenH * 0.66f;

		// общая ширина ряда вариантов
		TArray<FString> Items;
		TArray<float> Widths;
		float Total = 0.0f;
		for (int32 i = 0; i < N; ++i)
		{
			const FString Item = FString::Printf(TEXT("%d   %s"), i + 1, *ChoiceLabels[i].ToString());
			float W = 0.0f, H = 0.0f;
			GetTextSize(Item, W, H, Font, Scale);
			Items.Add(Item);
			Widths.Add(W);
			Total += W + (i > 0 ? Gap : 0.0f);
		}

		float X = (ScreenW - Total) * 0.5f;
		for (int32 i = 0; i < N; ++i)
		{
			FLinearColor C(1.0f, 1.0f, 1.0f, 1.0f);
			if (!bChoicesVisible)
			{
				const float A = FMath::Clamp(PickedFade / 0.8f, 0.0f, 1.0f);
				C = (i == PickedChoice) ? FLinearColor(1.0f, 0.85f, 0.4f, A) : FLinearColor(0.5f, 0.5f, 0.5f, A * 0.5f);
			}
			// подложка
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f * C.A), X - 16.0f * UI, Y - 10.0f * UI, Widths[i] + 32.0f * UI, 52.0f * UI);
			DrawText(Items[i], C, X, Y, Font, Scale);
			X += Widths[i] + Gap;
		}

		if (bChoicesVisible)
		{
			// полоска таймера
			const float BarW = FMath::Max(Total, 300.0f * UI);
			const float BarX = (ScreenW - BarW) * 0.5f;
			const float BarY = Y + 56.0f * UI;
			const float Frac = ChoiceTotal > 0.0f ? ChoiceLeft / ChoiceTotal : 0.0f;
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.15f), BarX, BarY, BarW, 4.0f * UI);
			DrawRect(FLinearColor(0.9f, 0.2f, 0.2f, 0.9f), BarX, BarY, BarW * Frac, 4.0f * UI);

			if (!ChoiceTimeoutLabel.IsEmpty())
			{
				DrawCentered(FString(TEXT("... ")) + ChoiceTimeoutLabel.ToString(), BarY + 14.0f * UI, 0.6f * UI,
					FLinearColor(0.6f, 0.6f, 0.6f, 0.8f));
			}
		}
	}

	// ---- субтитры
	if (LineTimeLeft > 0.0f)
	{
		LineTimeLeft -= Dt;
		const float A = FMath::Clamp(LineTimeLeft / 0.3f, 0.0f, 1.0f);

		TArray<FString> Lines;
		WrapText(CurrentLine.Text.ToString(), 60, Lines);
		const float LineH = 38.0f * UI;
		float Y = ScreenH * 0.84f - (Lines.Num() - 1) * LineH;

		const FString Speaker = CurrentLine.Speaker.ToString();
		if (!Speaker.IsEmpty())
		{
			FLinearColor SC = CurrentLine.SpeakerColor;
			SC.A = A;
			DrawCentered(Speaker, Y - 36.0f * UI, 0.8f * UI, SC);
		}

		const FLinearColor BodyColor = CurrentLine.bThought
			? FLinearColor(0.65f, 0.78f, 1.0f, A)
			: (Speaker.IsEmpty() ? FLinearColor(0.9f, 0.25f, 0.25f, A) : FLinearColor(1.0f, 1.0f, 1.0f, A));

		for (const FString& L : Lines)
		{
			DrawCentered(L, Y, 1.0f * UI, BodyColor);
			Y += LineH;
		}
	}
}
