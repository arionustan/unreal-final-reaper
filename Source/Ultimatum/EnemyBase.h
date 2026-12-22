// Endterm: базовый класс врага. От него в редакторе сделан BP_EnemyBase, а от BP_EnemyBase два дочерних блюпринта
// (BP_EnemyGhoul и BP_EnemySoulCaster). Здесь общее: здоровье, состояния, атака, получение урона, смерть.
// Решения "куда идти и когда бить" принимает Behavior Tree через AEnemyAIController.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyBase.generated.h"

class UAnimSequenceBase;
class UBlendSpace;
class UBehaviorTree;
class USphereComponent;
class UPointLightComponent;
class UMaterialInterface;
class UStaticMeshComponent;

/** Состояние врага. Dead окончательное: движение, атаки и коллизии урона выключены. */
UENUM(BlueprintType)
enum class EEnemyState : uint8
{
	Idle,
	Patrol,
	Chase,
	Attack,
	Hurt,
	Dead
};

/** Как враг атакует. */
UENUM(BlueprintType)
enum class EEnemyAttackStyle : uint8
{
	Melee,
	Ranged
};

UCLASS(Blueprintable)
class ULTIMATUM_API AEnemyBase : public ACharacter
{
	GENERATED_BODY()
public:
	AEnemyBase();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// ---------- Внешний вид и имя
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy") FLinearColor GlowColor = FLinearColor(0.6f, 0.2f, 1.f);
	/** Если задан, этим материалом (через Color/Intensity) перекрашивается всё тело. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Look") TObjectPtr<UMaterialInterface> BodyMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Look") FLinearColor BodyColor = FLinearColor(0.1f, 0.4f, 0.5f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Look") float BodyGlow = 1.5f;
	/** Светящиеся "глаза" или ядро на голове. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Look") FName EyeBone = TEXT("head");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Look") float EyeSize = 0.12f;

	// ---------- Характеристики
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats") float MaxHealth = 100.f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Stats") float Health = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats") float WalkSpeed = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Stats") float ChaseSpeed = 320.f;

	// ---------- ИИ (читает контроллер и узлы дерева поведения)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI") TObjectPtr<UBehaviorTree> BehaviorTree;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI") float SightRadius = 1800.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI") float LoseSightRadius = 2400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI") float SightHalfAngle = 70.f;
	/** Игрока ближе этого расстояния враг "слышит" даже спиной. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI") float HearingRadius = 450.f;
	/** Сколько секунд враг помнит игрока, которого больше не видит. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI") float ForgetTime = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI") float PatrolRadius = 700.f;

	// ---------- Бой
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") EEnemyAttackStyle AttackStyle = EEnemyAttackStyle::Melee;
	/** Ближний бой: дистанция удара. Дальний: максимальная дистанция выстрела. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float AttackRange = 170.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float AttackDamage = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float AttackCooldown = 1.4f;
	/** В какой доле анимации атаки наносится урон (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float AttackHitFraction = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float AttackPlayRate = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float Knockback = 550.f;
	/** Во время своей атаки враг не сбивается от ударов (тяжёлый враг). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") bool bSuperArmorWhileAttacking = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float HurtTime = 0.55f;
	/** При здоровье ниже этой доли враг входит в ярость (0 = никогда). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float EnrageBelow = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat") float EnrageSpeedMultiplier = 1.4f;

	/** Прыжок на игрока с средней дистанции. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Lunge") bool bCanLunge = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Lunge") float LungeMinDistance = 330.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Lunge") float LungeMaxDistance = 700.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Lunge") float LungeCooldown = 5.f;

	/** Дальний бой: держать дистанцию между MinDistance и PreferredDistance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Ranged") float PreferredDistance = 850.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Ranged") float MinDistance = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Ranged") int32 ProjectilesPerVolley = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Ranged") float ProjectileSpread = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Ranged") float ProjectileSpeed = 1300.f;
	/** Если игрок подошёл вплотную, заклинатель отталкивает его волной. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat|Ranged") float RepelDamage = 8.f;

	// ---------- Смерть
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Death") bool bRagdollOnDeath = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Death") float CorpseTime = 7.f;

	// ---------- Анимации
	/** 1D Blend Space: ось = скорость (стоит -> идёт -> бежит). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TObjectPtr<UBlendSpace> LocomotionSpace;
	/** Скорость, на которой Blend Space достигает последнего сэмпла. Быстрее этого анимация ускоряется. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") float LocomotionMaxSpeed = 300.f;
	/** Если Blend Space не задан: отдельные анимации стойки и ходьбы. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TObjectPtr<UAnimSequenceBase> IdleAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TObjectPtr<UAnimSequenceBase> WalkAnim;
	/** Скорость, при которой анимация ходьбы идёт с обычной скоростью. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") float WalkAnimSpeed = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TArray<TObjectPtr<UAnimSequenceBase>> AttackAnims;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TObjectPtr<UAnimSequenceBase> LungeAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TObjectPtr<UAnimSequenceBase> RepelAnim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TArray<TObjectPtr<UAnimSequenceBase>> HitAnims;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Animation") TObjectPtr<UAnimSequenceBase> DeathAnim;

	// ---------- Для ИИ, HUD и блюпринтов
	UFUNCTION(BlueprintPure, Category = "Enemy") EEnemyState GetEnemyState() const { return State; }
	UFUNCTION(BlueprintPure, Category = "Enemy") bool IsDead() const { return State == EEnemyState::Dead; }
	UFUNCTION(BlueprintPure, Category = "Enemy") float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	UFUNCTION(BlueprintPure, Category = "Enemy") bool IsEnraged() const { return bEnraged; }
	bool IsBusy() const { return State == EEnemyState::Attack || State == EEnemyState::Hurt || State == EEnemyState::Dead; }
	bool IsCooldownReady() const { return Clock - LastAttackTime >= AttackCooldown; }
	float TimeSinceHit() const { return Clock - LastHitTime; }
	float TimeSinceAggro() const { return Clock - AggroTime; }
	AActor* GetCombatTarget() const { return Target.Get(); }
	/** Дистанция, с которой можно начинать атаку. */
	float GetEngageDistance() const;

	/** Начать атаку по цели. false, если сейчас нельзя (кулдаун, оглушение, смерть). */
	bool BeginAttack(AActor* InTarget);
	/** Прыжок на цель (тактика гуля). */
	bool TryLunge(AActor* InTarget);
	/** Цель найдена или потеряна: меняет состояние и скорость. */
	void SetCombatTarget(AActor* InTarget);
	/** Плавно повернуться к точке. */
	void FaceTowards(const FVector& Point, float DeltaSeconds, float Speed = 8.f);

	static int32 CountAlive(const UWorld* World);

protected:
	virtual void BeginPlay() override;

	float PlayOneShot(UAnimSequenceBase* Anim, float Rate);
	void UpdateLocomotion();
	void UpdateMoveSpeed();
	void AttackHit();
	void AttackEnd();
	void HurtEnd();
	void Die(AActor* Killer);
	void Vanish();
	void SetHitboxActive(bool bActive);
	void HitboxOff() { SetHitboxActive(false); }
	void DamageVictim(AActor* Victim, float Amount, float Push);
	void SpawnVolley();
	void DoRepel();
	FVector GetMuzzleLocation() const;

	UFUNCTION() void OnHitboxOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Коллизия, которая наносит урон в ближнем бою. Включается только в момент удара, после смерти выключена навсегда. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USphereComponent> AttackHitbox;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UPointLightComponent> Aura;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> EyeGlow;

private:
	UPROPERTY() TObjectPtr<UObject> CurrentAsset;
	TWeakObjectPtr<AActor> Target;
	EEnemyState State = EEnemyState::Idle;
	TSet<TWeakObjectPtr<AActor>> HitThisAttack;
	float Clock = 0.f;
	float LastAttackTime = -100.f;
	float LastLungeTime = -100.f;
	float LastHitTime = -100.f;
	float AggroTime = -100.f;
	float OneShotLeft = 0.f;
	bool bOneShot = false;
	bool bRepelAttack = false;
	bool bLunging = false;
	bool bEnraged = false;
	FTimerHandle AttackHitTimer;
	FTimerHandle AttackEndTimer;
	FTimerHandle HitboxTimer;
	FTimerHandle HurtTimer;
	FTimerHandle VanishTimer;
};

/** Снаряд заклинателя: медленный светящийся шар, слегка доворачивает на игрока. */
UCLASS(NotBlueprintable)
class ULTIMATUM_API AEnemySoulOrb : public AActor
{
	GENERATED_BODY()
public:
	AEnemySoulOrb();
	virtual void Tick(float DeltaSeconds) override;
	void Launch(const FVector& Direction, AActor* InShooter, AActor* InHomingTarget, float InDamage, float InSpeed, const FLinearColor& InColor);

protected:
	void Explode(const FVector& At, AActor* Victim);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Core;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Glow;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Light;

private:
	TWeakObjectPtr<AActor> Shooter;
	TWeakObjectPtr<AActor> HomingTarget;
	FVector Velocity = FVector::ZeroVector;
	FLinearColor Color = FLinearColor(0.2f, 1.f, 0.8f);
	float Damage = 10.f;
	float Age = 0.f;
	float TrailTimer = 0.f;
	bool bDone = false;
};
