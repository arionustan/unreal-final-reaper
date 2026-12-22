// Родитель для Anim Blueprint героя: каждый кадр берёт из персонажа скорость и режим.
#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HeroAnimInstance.generated.h"

UCLASS()
class ULTIMATUM_API UHeroAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Hero") float Speed = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") float Direction = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsAiming = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsInAir = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsMoving = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsAttacking = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bWeaponInHand = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsDead = false;
	// Task 06: состояние оружия
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bMagicReady = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsCasting = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsReloading = false;
	UPROPERTY(BlueprintReadOnly, Category = "Hero") bool bIsSwitching = false;
	/** 0 = коса, 1 = магия. */
	UPROPERTY(BlueprintReadOnly, Category = "Hero") int32 WeaponIndex = 0;
};
