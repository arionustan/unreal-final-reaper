// Экранный интерфейс: задание, здоровье, перезарядка рывка, прицел стойки, сообщения,
// полоски здоровья врагов, баннер победы/смерти, красная вспышка при уроне, подсказка управления.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "ReaperHUD.generated.h"

class UFont;

UCLASS()
class ULTIMATUM_API AReaperHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD") bool bShowControls = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD") FString ControlsText = TEXT("ПКМ стойка  ЛКМ атака  1/2 оружие  R медитация  E подобрать  F использовать  G выбросить  Tab инвентарь  Q рывок");

private:
	void Rect(float X, float Y, float W, float H, const FLinearColor& C);
	void Text(const FString& S, float X, float Y, float Scale, const FLinearColor& C, bool bCenter = false);
	float TextWidth(const FString& S, float Scale);
	UFont* Font();

	UPROPERTY() TObjectPtr<UFont> CachedFont;
	float Clock = 0.f;
};

UCLASS()
class ULTIMATUM_API AReaperGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AReaperGameMode();
};
