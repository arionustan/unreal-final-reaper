// Final: все экраны игры (главное меню, управление, пауза, поражение, победа).
// Сделаны на Slate прямо из C++: окно кладётся поверх игры через GameViewport,
// мышь показывается, игра ставится на паузу. Кнопки вызывают переходы между уровнями.
#pragma once
#include "CoreMinimal.h"

class APlayerController;

namespace FinalUI
{
	// Пути к уровням игры.
	extern const TCHAR* MainMenuMap;
	extern const TCHAR* Chapter1Map;
	extern const TCHAR* Chapter2Map;

	void ShowMainMenu(APlayerController* PC);
	void ShowControls(APlayerController* PC, bool bFromPause);
	void ShowPause(APlayerController* PC);
	void ShowGameOver(APlayerController* PC);
	void ShowVictory(APlayerController* PC);

	/** Закрыть экран и вернуть управление игре. */
	void Close(APlayerController* PC);
	/** Открыт ли сейчас какой-то экран (HUD в это время не рисуется). */
	bool IsOpen();

	/** Перейти на уровень (экран закрывается, пауза снимается). */
	void Travel(APlayerController* PC, const FString& MapPath);
	/** Путь к текущей главе (для «Начать главу заново»). */
	FString CurrentChapterMap(const APlayerController* PC);
	/** Название главы для HUD. */
	FString ChapterTitle(const UObject* WorldContext);
}
