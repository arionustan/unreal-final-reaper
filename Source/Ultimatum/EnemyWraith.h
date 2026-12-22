// Враг-призрак: идёт к игроку, бьёт вблизи, получает урон от косы, умирает с эффектом "души".
// Анимации проигрываются напрямую на меше (Idle / Walk / Attack / Hit / Death).
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyWraith.generated.h"

class UAnimSequenceBase;
class UPointLightComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API AEnemyWraith : public ACharacter
{
	GENERATED_BODY()
public:
	AEnemyWraith();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") float MaxHealth = 70.f;
	UPROPERTY(BlueprintReadOnly, Category = "Enemy") float Health = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") float Damage = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") float AggroRadius = 1500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") float AttackRange = 170.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") float AttackCooldown = 1.8f;
	/** Через сколько секунд после начала замаха наносится урон. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") float AttackHitDelay = 0.55f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") float MoveSpeed = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") FLinearColor GlowColor = FLinearColor(0.6f, 0.2f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequenceBase> IdleAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequenceBase> WalkAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequenceBase> AttackAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequenceBase> HitAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation") TObjectPtr<UAnimSequenceBase> DeathAnim;

	UFUNCTION(BlueprintPure, Category = "Enemy") bool IsDead() const { return bDead; }
	UFUNCTION(BlueprintPure, Category = "Enemy") float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	/** Время с последнего попадания (для полоски здоровья в HUD). */
	float TimeSinceHit() const;
	bool IsAggro() const { return bAggro; }

protected:
	virtual void BeginPlay() override;
	void PlayAnim(UAnimSequenceBase* Anim, bool bLoop);
	void StartAttack();
	void DealDamage();
	void FinishAttack();
	void Vanish();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UPointLightComponent> Aura;

private:
	UPROPERTY() TObjectPtr<UAnimSequenceBase> CurrentAnim;
	bool bDead = false;
	bool bAttacking = false;
	bool bAggro = false;
	float StunLeft = 0.f;
	float LastAttack = -10.f;
	float LastHit = -10.f;
	float Clock = 0.f;
	float GrowlTimer = 0.f;
	FTimerHandle AttackTimer;
	FTimerHandle AttackEndTimer;
	FTimerHandle VanishTimer;
};
