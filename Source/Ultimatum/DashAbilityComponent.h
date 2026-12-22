// Midterm: extra character ability. Press Q to dash forward (with the MM_Dash animation).
#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DashAbilityComponent.generated.h"

class UAnimSequenceBase;
class UAnimInstance;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ULTIMATUM_API UDashAbilityComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UDashAbilityComponent();

	/** Horizontal dash speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash") float DashSpeed = 1900.f;
	/** Small hop so the dash carries through the air (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash") float UpBoost = 380.f;
	/** Seconds between dashes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash") float Cooldown = 1.0f;
	/** Animation played on dash. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash") TObjectPtr<UAnimSequenceBase> DashAnim;
	/** true: play as montage in DefaultSlot. false: play directly on the mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash") bool bUseSlotMontage = true;
	/** Скорость проигрывания анимации рывка. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash") float DashAnimRate = 1.2f;

	/** Сам повесить клавишу Q (для шаблонного персонажа). Герой с косой вызывает Dash() через Enhanced Input. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dash") bool bBindQKey = true;

	UFUNCTION(BlueprintCallable, Category = "Dash") void Dash();
	/** true первые 0.35 c после рывка (неуязвимость). */
	UFUNCTION(BlueprintPure, Category = "Dash") bool IsDashing() const;
	/** 0 сразу после рывка, 1 когда рывок снова готов (для интерфейса). */
	UFUNCTION(BlueprintPure, Category = "Dash") float GetCooldownPercent() const;

protected:
	virtual void BeginPlay() override;
	void RestoreAnimBP();

private:
	float LastDashTime = -100.f;
	bool bAirDashUsed = false;
	UPROPERTY() TSubclassOf<UAnimInstance> SavedAnimClass;
	FTimerHandle RestoreTimer;
};
