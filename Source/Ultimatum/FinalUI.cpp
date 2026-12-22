#include "FinalUI.h"
#include "GameRun.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace FinalUI
{
	const TCHAR* MainMenuMap = TEXT("/Game/Final/Maps/MainMenu");
	const TCHAR* Chapter1Map = TEXT("/Game/Midterm/Maps/Midterm_Level");
	const TCHAR* Chapter2Map = TEXT("/Game/Endterm/Maps/Endterm_Arena");
}

namespace
{
	TSharedPtr<SWidget> GScreen;
	TWeakObjectPtr<UGameViewportClient> GViewport;

	const FLinearColor Ink(0.94f, 0.9f, 1.f);
	const FLinearColor Quiet(0.68f, 0.62f, 0.78f);
	const FLinearColor Violet(0.72f, 0.5f, 1.f);
	const FLinearColor Gold(1.f, 0.78f, 0.3f);
	const FLinearColor Blood(1.f, 0.25f, 0.2f);

	// Стили должны жить дольше виджетов, поэтому они статические.
	const FButtonStyle& ButtonStyle()
	{
		static const FButtonStyle Style = []()
		{
			FButtonStyle B;
			B.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.04f, 0.08f, 0.9f), 8.f, FLinearColor(0.42f, 0.28f, 0.7f, 0.9f), 1.5f));
			B.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.2f, 0.11f, 0.33f, 0.96f), 8.f, FLinearColor(0.8f, 0.6f, 1.f, 1.f), 2.f));
			B.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.36f, 0.2f, 0.56f, 1.f), 8.f, FLinearColor(1.f, 0.9f, 1.f, 1.f), 2.f));
			B.SetNormalPadding(FMargin(0.f));
			B.SetPressedPadding(FMargin(0.f));
			return B;
		}();
		return Style;
	}

	const FSlateBrush* PanelBrush()
	{
		static const FSlateRoundedBoxBrush Brush(FLinearColor(0.02f, 0.015f, 0.035f, 0.86f), 14.f, FLinearColor(0.35f, 0.22f, 0.55f, 0.8f), 1.5f);
		return &Brush;
	}

	FSlateFontInfo Font(int32 Size, bool bBold = true)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	TSharedRef<SWidget> Label(const FString& S, int32 Size, const FLinearColor& C, bool bBold = true)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(S))
			.Font(Font(Size, bBold))
			.ColorAndOpacity(C)
			.Justification(ETextJustify::Center)
			.ShadowOffset(FVector2D(2.f, 2.f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
	}

	TSharedRef<SWidget> Button(const FString& Caption, TFunction<void()> OnClick)
	{
		return SNew(SBox).WidthOverride(400.f).HeightOverride(62.f)
			[
				SNew(SButton)
				.ButtonStyle(&ButtonStyle())
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
				[
					SNew(STextBlock).Text(FText::FromString(Caption)).Font(Font(21)).ColorAndOpacity(Ink)
				]
			];
	}

	/** Колонка: заголовок, подзаголовок, строки текста, кнопки. */
	TSharedRef<SVerticalBox> Column()
	{
		return SNew(SVerticalBox);
	}

	void AddRow(TSharedRef<SVerticalBox> Box, TSharedRef<SWidget> W, float Top = 0.f)
	{
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, Top, 0.f, 0.f))[W];
	}

	void Present(APlayerController* PC, TSharedRef<SWidget> Content, bool bPause, float Dim)
	{
		if (!PC) return;
		UWorld* World = PC->GetWorld();
		UGameViewportClient* VC = World ? World->GetGameViewport() : nullptr;
		if (!VC) return;
		if (GScreen.IsValid() && GViewport.IsValid()) GViewport->RemoveViewportWidgetContent(GScreen.ToSharedRef());

		TSharedRef<SWidget> Root =
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.01f, Dim))
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(PanelBrush()).Padding(FMargin(56.f, 40.f))
				[
					Content
				]
			];

		VC->AddViewportWidgetContent(Root, 100);
		GScreen = Root;
		GViewport = VC;

		PC->SetShowMouseCursor(true);
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Root);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(Mode);
		UGameplayStatics::SetGamePaused(PC, bPause);
	}

	TSharedRef<SWidget> StatsBlock(APlayerController* PC)
	{
		UGameRun* Run = UGameRun::Get(PC);
		const FString S = Run
			? FString::Printf(TEXT("Время: %s      Убито врагов: %d      Смертей: %d"), *UGameRun::FormatTime(Run->GetElapsed()), Run->Kills, Run->Deaths)
			: FString();
		return Label(S, 17, Quiet, false);
	}
}

namespace FinalUI
{
	bool IsOpen()
	{
		return GScreen.IsValid() && GViewport.IsValid();
	}

	void Close(APlayerController* PC)
	{
		if (GScreen.IsValid() && GViewport.IsValid()) GViewport->RemoveViewportWidgetContent(GScreen.ToSharedRef());
		GScreen.Reset();
		GViewport.Reset();
		if (PC)
		{
			PC->SetShowMouseCursor(false);
			PC->SetInputMode(FInputModeGameOnly());
			UGameplayStatics::SetGamePaused(PC, false);
		}
	}

	void Travel(APlayerController* PC, const FString& MapPath)
	{
		if (!PC) return;
		Close(PC);
		UGameplayStatics::OpenLevel(PC, FName(*MapPath));
	}

	FString CurrentChapterMap(const APlayerController* PC)
	{
		const FString Name = UGameplayStatics::GetCurrentLevelName(PC, true);
		return Name.Contains(TEXT("Endterm")) ? FString(Chapter2Map) : FString(Chapter1Map);
	}

	FString ChapterTitle(const UObject* WorldContext)
	{
		const FString Name = UGameplayStatics::GetCurrentLevelName(WorldContext, true);
		if (Name.Contains(TEXT("Endterm"))) return TEXT("Глава 2 · Арена душ");
		if (Name.Contains(TEXT("Midterm"))) return TEXT("Глава 1 · Катакомбы");
		return FString();
	}

	void ShowMainMenu(APlayerController* PC)
	{
		TWeakObjectPtr<APlayerController> W(PC);
		TSharedRef<SVerticalBox> Box = Column();
		AddRow(Box, Label(TEXT("ULTIMATUM"), 78, Violet));
		AddRow(Box, Label(TEXT("Жнец душ"), 26, Ink, false), 2.f);
		AddRow(Box, Label(TEXT("Пройди катакомбы, открой портал и очисти арену от проклятых душ."), 15, Quiet, false), 14.f);
		AddRow(Box, Button(TEXT("ИГРАТЬ"), [W]() {
			if (UGameRun* Run = UGameRun::Get(W.Get())) Run->StartNewRun();
			Travel(W.Get(), Chapter1Map);
		}), 34.f);
		AddRow(Box, Button(TEXT("УПРАВЛЕНИЕ"), [W]() { ShowControls(W.Get(), false); }), 12.f);
		AddRow(Box, Button(TEXT("ВЫХОД"), [W]() { UKismetSystemLibrary::QuitGame(W.Get(), W.Get(), EQuitPreference::Quit, false); }), 12.f);
		AddRow(Box, Label(TEXT("KBTU GameLab · Unreal for SE · 2026"), 12, Quiet, false), 30.f);
		Present(PC, Box, false, 0.25f);
	}

	void ShowControls(APlayerController* PC, bool bFromPause)
	{
		TWeakObjectPtr<APlayerController> W(PC);
		TSharedRef<SVerticalBox> Box = Column();
		AddRow(Box, Label(TEXT("УПРАВЛЕНИЕ"), 40, Violet));
		const TCHAR* Lines[] = {
			TEXT("WASD  движение       Пробел  прыжок       Shift  бег"),
			TEXT("ПКМ  боевая стойка       ЛКМ  удар косой / заклинание"),
			TEXT("1 / 2  коса / книга душ       R  медитация (мана)"),
			TEXT("Q  рывок (неуязвимость)       E  подобрать / взаимодействовать"),
			TEXT("F  использовать предмет       G  выбросить       Tab  инвентарь       Z / X  ячейка"),
			TEXT("M или Esc  пауза"),
		};
		float Top = 18.f;
		for (const TCHAR* L : Lines) { AddRow(Box, Label(L, 16, Ink, false), Top); Top = 8.f; }
		AddRow(Box, Button(TEXT("НАЗАД"), [W, bFromPause]() { if (bFromPause) ShowPause(W.Get()); else ShowMainMenu(W.Get()); }), 28.f);
		Present(PC, Box, bFromPause, bFromPause ? 0.55f : 0.25f);
	}

	void ShowPause(APlayerController* PC)
	{
		TWeakObjectPtr<APlayerController> W(PC);
		TSharedRef<SVerticalBox> Box = Column();
		AddRow(Box, Label(TEXT("ПАУЗА"), 52, Violet));
		AddRow(Box, Label(ChapterTitle(PC), 18, Quiet, false), 4.f);
		AddRow(Box, Button(TEXT("ПРОДОЛЖИТЬ"), [W]() { Close(W.Get()); }), 26.f);
		AddRow(Box, Button(TEXT("УПРАВЛЕНИЕ"), [W]() { ShowControls(W.Get(), true); }), 12.f);
		AddRow(Box, Button(TEXT("НАЧАТЬ ГЛАВУ ЗАНОВО"), [W]() {
			if (UGameRun* Run = UGameRun::Get(W.Get())) Run->RestartChapter();
			Travel(W.Get(), CurrentChapterMap(W.Get()));
		}), 12.f);
		AddRow(Box, Button(TEXT("ГЛАВНОЕ МЕНЮ"), [W]() { Travel(W.Get(), MainMenuMap); }), 12.f);
		AddRow(Box, Button(TEXT("ВЫХОД ИЗ ИГРЫ"), [W]() { UKismetSystemLibrary::QuitGame(W.Get(), W.Get(), EQuitPreference::Quit, false); }), 12.f);
		Present(PC, Box, true, 0.55f);
	}

	void ShowGameOver(APlayerController* PC)
	{
		TWeakObjectPtr<APlayerController> W(PC);
		TSharedRef<SVerticalBox> Box = Column();
		AddRow(Box, Label(TEXT("ТЫ ПАЛ"), 64, Blood));
		AddRow(Box, Label(TEXT("Все жизни потрачены. Души снова держат катакомбы."), 18, Ink, false), 6.f);
		AddRow(Box, StatsBlock(PC), 14.f);
		AddRow(Box, Button(TEXT("НАЧАТЬ ГЛАВУ ЗАНОВО"), [W]() {
			if (UGameRun* Run = UGameRun::Get(W.Get())) Run->RestartChapter();
			Travel(W.Get(), CurrentChapterMap(W.Get()));
		}), 30.f);
		AddRow(Box, Button(TEXT("ГЛАВНОЕ МЕНЮ"), [W]() { Travel(W.Get(), MainMenuMap); }), 12.f);
		Present(PC, Box, true, 0.6f);
	}

	void ShowVictory(APlayerController* PC)
	{
		TWeakObjectPtr<APlayerController> W(PC);
		if (UGameRun* Run = UGameRun::Get(PC)) Run->MarkVictory();
		TSharedRef<SVerticalBox> Box = Column();
		AddRow(Box, Label(TEXT("ПОБЕДА"), 68, Gold));
		AddRow(Box, Label(TEXT("Арена очищена, души освобождены. Жнец уходит через портал."), 18, Ink, false), 6.f);
		AddRow(Box, StatsBlock(PC), 14.f);
		AddRow(Box, Button(TEXT("ИГРАТЬ СНОВА"), [W]() {
			if (UGameRun* Run = UGameRun::Get(W.Get())) Run->StartNewRun();
			Travel(W.Get(), Chapter1Map);
		}), 30.f);
		AddRow(Box, Button(TEXT("ГЛАВНОЕ МЕНЮ"), [W]() { Travel(W.Get(), MainMenuMap); }), 12.f);
		Present(PC, Box, true, 0.5f);
	}
}
