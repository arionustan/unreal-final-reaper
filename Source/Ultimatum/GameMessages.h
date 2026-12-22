// Сообщения для экранного интерфейса: задание, всплывающие подсказки, большой баннер, красная вспышка при уроне.
// Любой актёр может написать сюда, а AReaperHUD рисует это на экране.
#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameMessages.generated.h"

struct FReaperMessage
{
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float Life = 0.f;
	float Total = 1.f;
};

UCLASS()
class ULTIMATUM_API UGameMessages : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	static UGameMessages* Get(const UObject* WorldContext);

	/** Короткое сообщение внизу экрана. Порядок аргументов как у GEngine->AddOnScreenDebugMessage. */
	static void Post(const UObject* WorldContext, float Duration, const FColor& Color, const FString& Text);

	UFUNCTION(BlueprintCallable, Category = "Messages") void SetObjective(const FString& Text);
	UFUNCTION(BlueprintCallable, Category = "Messages") void ShowBanner(const FString& Title, const FString& Sub, float Duration);
	UFUNCTION(BlueprintCallable, Category = "Messages") void DamageFlash(float Strength = 1.f) { Flash = FMath::Max(Flash, Strength); }

	void Advance(float DeltaSeconds);

	TArray<FReaperMessage> Messages;
	FString Objective;
	float ObjectiveAge = 100.f;
	FString BannerTitle;
	FString BannerSub;
	float BannerLife = 0.f;
	float BannerTotal = 1.f;
	float Flash = 0.f;
};
