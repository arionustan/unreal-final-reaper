// Task 06: второе оружие героя, магия душ.
// ASoulFocus: светящийся сгусток душ в левой руке (крепится к сокету MagicSocket на скелете).
// ASoulBolt: снаряд, который выпускает заклинание. Летит прямо, при попадании наносит урон и взрывается.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoulMagic.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class ULTIMATUM_API ASoulFocus : public AActor
{
	GENERATED_BODY()
public:
	ASoulFocus();
	virtual void Tick(float DeltaSeconds) override;

	/** Точка, из которой вылетает снаряд. */
	FVector GetMuzzleLocation() const;
	/** Яркость зависит от оставшихся зарядов (0..1). */
	void SetChargeLevel(float Level) { ChargeLevel = Level; }
	/** Вспышка при выстреле. */
	void Flash(float Strength = 1.f) { FlashValue = FMath::Max(FlashValue, Strength); }
	/** Режим перезарядки: сгусток пульсирует и растёт. */
	void SetReloading(bool b) { bReloading = b; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic") FLinearColor Color = FLinearColor(0.55f, 0.25f, 1.f);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> Core;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> Shell;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> RingA;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> RingB;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UPointLightComponent> Light;

private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CoreMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShellMID;
	float Clock = 0.f;
	float ChargeLevel = 1.f;
	float FlashValue = 0.f;
	bool bReloading = false;
};

UCLASS(Blueprintable)
class ULTIMATUM_API ASoulBolt : public AActor
{
	GENERATED_BODY()
public:
	ASoulBolt();
	virtual void Tick(float DeltaSeconds) override;
	void Launch(const FVector& Direction, AActor* InShooter, float InDamage);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic") float Speed = 2600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic") float Damage = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic") float Radius = 22.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic") float MaxLife = 2.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Magic") FLinearColor Color = FLinearColor(0.55f, 0.25f, 1.f);

protected:
	virtual void BeginPlay() override;
	void Explode(const FVector& At, AActor* Victim);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> Core;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> Glow;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UPointLightComponent> Light;

private:
	TWeakObjectPtr<AActor> Shooter;
	FVector Velocity = FVector::ZeroVector;
	float Age = 0.f;
	float TrailTimer = 0.f;
	bool bDone = false;
};
