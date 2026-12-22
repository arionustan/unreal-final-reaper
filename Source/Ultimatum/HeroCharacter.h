// Task 04-05 + мидтерм + Task 06 + Task 07: герой с косой, магией душ и инвентарём.
// Task 07: инвентарь на 10 ячеек, подбор (E), использование (F), выброс (G), выносливость для косы, мана для магии.
// Task 06: два оружия (коса и магия), переключение на 1/2 или колесом мыши, у каждого свои стойка, атака и перезарядка.
// Enhanced Input: ходьба, камера, прыжок, бег (Shift), режим косы (зажать ПКМ = Aiming), удар (ЛКМ).
// Free: коса за спиной, персонаж поворачивается туда, куда идёт.
// Aiming (боевая стойка): коса в руках, персонаж смотрит за камерой, камера ближе и через плечо (Timeline 0.5 c).
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "InventoryTypes.h"
#include "HeroCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UTimelineComponent;
class UCurveFloat;
class UInputMappingContext;
class UInputAction;
class UAnimSequenceBase;
class AScytheWeapon;
class UDashAbilityComponent;
class ASoulFocus;
class ASoulBolt;
class UInventoryComponent;
class AItemPickup;
class UPointLightComponent;

/** Оружие героя (Task 06). */
UENUM(BlueprintType)
enum class EHeroWeapon : uint8
{
	Scythe UMETA(DisplayName = "Коса"),
	Magic  UMETA(DisplayName = "Магия душ"),
	None   UMETA(DisplayName = "Без оружия")
};

UCLASS(Blueprintable)
class ULTIMATUM_API AHeroCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	AHeroCharacter();
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void NotifyControllerChanged() override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// ---------- Ввод (ассеты выставлены в Blueprint)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TArray<TObjectPtr<UInputMappingContext>> MappingContexts;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> LookAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> AimAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> AttackAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> DashAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> Weapon1Action;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> Weapon2Action;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> WeaponWheelAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> ReloadAction;
	// Task 07: инвентарь
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> UseItemAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> DropItemAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> InventoryAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> SlotPrevAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> SlotNextAction;

	// ---------- Скорости (см/с)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") float WalkSpeed = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") float SprintSpeed = 600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") float AimWalkSpeed = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement") float AttackMoveSpeed = 90.f;

	// ---------- Камера для каждого режима
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float FreeArmLength = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") FVector FreeSocketOffset = FVector(0.f, 0.f, 70.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float FreeFOV = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float AimArmLength = 260.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") FVector AimSocketOffset = FVector(0.f, 80.f, 60.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera") float AimFOV = 75.f;

	// ---------- Коса
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scythe") TSubclassOf<AScytheWeapon> WeaponClass;
	/** Кости для косы: первая найденная используется. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scythe") TArray<FName> HandSockets;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scythe") TArray<FName> BackSockets;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scythe") FVector HandOffset = FVector(0.f, 0.f, -70.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scythe") FRotator HandRotation = FRotator(0.f, 0.f, 0.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scythe") FVector BackOffset = FVector(-25.f, 0.f, -80.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scythe") FRotator BackRotation = FRotator(0.f, 90.f, 30.f);
	/** Коса за спиной: смещение и поворот относительно кости Spine2 (в осях кости). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scythe") FVector SpineOffset = FVector(0.f, 123.f, -18.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scythe") FRotator SpineRotation = FRotator(0.f, 0.f, -70.f);

	// ---------- Магия душ (Task 06)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") TSubclassOf<ASoulFocus> FocusClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") TSubclassOf<ASoulBolt> BoltClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") TArray<FName> MagicSockets;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") TArray<TObjectPtr<UAnimSequenceBase>> CastAnims;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") TObjectPtr<UAnimSequenceBase> ReloadAnim;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") float CastPlayRate = 1.4f;
	/** Момент вылета снаряда в долях длины анимации. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") float CastReleaseAt = 0.38f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") float CastDamage = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") int32 MaxCharges = 6;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic") float ReloadPlayRate = 1.3f;
	UPROPERTY(BlueprintReadOnly, Category = "Magic") int32 Charges = 6;

	// ---------- Смена оружия
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons") TObjectPtr<UAnimSequenceBase> EquipAnim;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons") float EquipPlayRate = 1.6f;
	UPROPERTY(BlueprintReadOnly, Category = "Weapons") EHeroWeapon CurrentWeapon = EHeroWeapon::Scythe;
	UFUNCTION(BlueprintCallable, Category = "Weapons") void EquipWeapon(EHeroWeapon NewWeapon);
	UFUNCTION(BlueprintPure, Category = "Weapons") FString GetWeaponName() const;

	// ---------- Удары (комбо из нескольких анимаций)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") TArray<TObjectPtr<UAnimSequenceBase>> AttackAnims;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") TArray<float> AttackDamage = { 25.f, 25.f, 45.f };
	/** Окно урона в долях длины анимации (X = начало, Y = конец). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") FVector2D DamageWindow = FVector2D(0.25f, 0.62f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") float AttackPlayRate = 1.25f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") float BladeRadius = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") TObjectPtr<UAnimSequenceBase> HitAnim;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") TObjectPtr<UAnimSequenceBase> DeathAnim;

	// ---------- Здоровье
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health") float MaxHealth = 100.f;
	UPROPERTY(BlueprintReadOnly, Category = "Health") float Health = 100.f;

	// ---------- Выносливость и мана (Task 07)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float MaxStamina = 100.f;
	UPROPERTY(BlueprintReadOnly, Category = "Stats") float Stamina = 100.f;
	/** Сколько выносливости тратит каждый удар косой. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float MeleeStaminaCost = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float SprintStaminaPerSecond = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float StaminaRegenPerSecond = 9.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float StaminaRegenDelay = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float MaxMana = 100.f;
	UPROPERTY(BlueprintReadOnly, Category = "Stats") float Mana = 100.f;
	/** Сколько маны тратит каждый снаряд. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float ManaPerCast = 20.f;
	/** Сколько маны даёт медитация на R. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats") float ManaPerChannel = 30.f;
	UFUNCTION(BlueprintPure, Category = "Stats") float GetMaxStaminaTotal() const;
	UFUNCTION(BlueprintPure, Category = "Stats") float GetStaminaPercent() const { return Stamina / FMath::Max(1.f, GetMaxStaminaTotal()); }
	UFUNCTION(BlueprintPure, Category = "Stats") float GetManaPercent() const { return Mana / FMath::Max(1.f, MaxMana); }

	// ---------- Инвентарь (Task 07)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory") TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY(BlueprintReadOnly, Category = "Inventory") bool bInventoryOpen = false;
	AItemPickup* GetFocusedPickup() const;
	UFUNCTION(BlueprintCallable, Category = "Inventory") void UseSelectedItem();
	UFUNCTION(BlueprintCallable, Category = "Inventory") void DropSelectedItem();
	UFUNCTION(BlueprintCallable, Category = "Inventory") void TryPickup();
	bool HasWeaponItem(EHeroWeapon W) const;

	// ---------- Состояние (читает Animation Blueprint)
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bIsAiming = false;
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bIsSprinting = false;
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bIsAttacking = false;
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bWeaponInHand = false;
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bIsDead = false;
	/** Магия в боевой готовности (стойка, каст или перезарядка). ABP переходит в состояние Magic. */
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bMagicReady = false;
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bIsCasting = false;
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bIsReloading = false;
	UPROPERTY(BlueprintReadOnly, Category = "State") bool bIsSwitching = false;

	/** Чекпоинт, куда вернёт после смерти. */
	UFUNCTION(BlueprintCallable, Category = "Health") void SetCheckpoint(const FVector& Location, const FRotator& Rotation);
	UFUNCTION(BlueprintPure, Category = "Health") float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	UFUNCTION(BlueprintPure, Category = "Combat") float GetDashCooldownPercent() const;
	/** Тряска камеры (при ударах и уроне). */
	void AddCameraShake(float Strength, float Duration);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void SprintStart();
	void SprintStop();
	void AimStart();
	void AimStop();
	void AttackPressed();
	void DashPressed();
	void Weapon1Pressed();
	void Weapon2Pressed();
	void WeaponWheel(const FInputActionValue& Value);
	void ReloadPressed();
	void InteractPressed();
	void UseItemPressed();
	void DropItemPressed();
	void InventoryPressed();
	void SlotPrevPressed();
	void SlotNextPressed();
	void UpdateFocusedPickup();
	void UpdateStats(float DeltaSeconds);
	void OnInventoryChanged();
	bool ConsumeItem(EItemType Type);
	void ForceUnequip();
	void SpawnWeaponActor();
	void DespawnWeaponActor();
	void FinishSwitch();
	void CastSpell();
	void ReleaseBolt();
	void EndCast();
	void FinishReload();
	void UpdateMagicState();
	float PlaySlot(UAnimSequenceBase* Anim, float Rate, float BlendIn = 0.08f, float BlendOut = 0.2f);
	void ApplySpeed();

	void StartAttack(int32 Index);
	void EndAttack();
	void TraceBlade();
	void HitStop(AActor* Victim);
	void RestoreTime();
	void AttachWeapon(bool bToHand);
	FName FindSocket(const TArray<FName>& Candidates) const;
	void Die();
	void Respawn();
	/** Final: жизни кончились, показываем экран поражения. */
	void ShowGameOverScreen();
	void UpdateFootsteps(float DeltaSeconds);
	void UpdateShake(float DeltaSeconds);

	/** Timeline: Alpha 0 = камера Free, 1 = камера Aiming. */
	UFUNCTION() void OnAimTimeline(float Alpha);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UTimelineComponent> AimTimeline;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UCurveFloat> AimCurve;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UDashAbilityComponent> DashAbility;
	UPROPERTY(BlueprintReadOnly, Category = "Scythe") TObjectPtr<AScytheWeapon> Weapon;
	UPROPERTY(BlueprintReadOnly, Category = "Magic") TObjectPtr<ASoulFocus> Focus;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UPointLightComponent> LanternLight;

private:
	int32 AttackIndex = 0;
	float AttackElapsed = 0.f;
	float AttackLength = 0.f;
	bool bComboQueued = false;
	bool bDamageActive = false;
	TSet<TWeakObjectPtr<AActor>> HitThisSwing;
	TArray<TWeakObjectPtr<AActor>> FrozenActors;
	FVector PrevTip = FVector::ZeroVector;
	FTimerHandle HitStopTimer;
	FTimerHandle SheatheTimer;
	FTimerHandle RespawnTimer;
	FVector CheckpointLocation = FVector::ZeroVector;
	FRotator CheckpointRotation = FRotator::ZeroRotator;
	float StepDistance = 0.f;
	float ShakeTime = 0.f;
	float ShakeTotal = 0.f;
	float ShakeStrength = 0.f;
	float LastHurtTime = -10.f;
	EHeroWeapon PendingWeapon = EHeroWeapon::Scythe;
	int32 CastIndex = 0;
	FTimerHandle SwitchSpawnTimer;
	FTimerHandle SwitchEndTimer;
	FTimerHandle CastReleaseTimer;
	FTimerHandle CastEndTimer;
	FTimerHandle ReloadTimer;
	float LastWheelTime = -10.f;
	float LastStaminaUse = -10.f;
	float FocusTimer = 0.f;
	bool bLanternOn = false;
	bool bSprintBlocked = false;
	TWeakObjectPtr<AItemPickup> FocusedPickup;
};
