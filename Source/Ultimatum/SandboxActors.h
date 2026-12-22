// Task 07: песочница. Манекен, который получает урон, и ловушка, которая наносит урон при касании.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SandboxActors.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UBoxComponent;
class UPointLightComponent;

/** Тренировочный манекен: получает урон от косы и магии, показывает цифры урона и полоску здоровья,
 *  после "смерти" через пару секунд восстанавливается. */
UCLASS(Blueprintable)
class ULTIMATUM_API ATrainingDummy : public AActor
{
	GENERATED_BODY()
public:
	ATrainingDummy();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dummy") float MaxHealth = 300.f;
	UPROPERTY(BlueprintReadOnly, Category = "Dummy") float Health = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dummy") float RespawnDelay = 3.f;

protected:
	virtual void BeginPlay() override;
	void UpdateBar();

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Post;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Torso;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Arms;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Base;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Target;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UTextRenderComponent> Bar;
	UPROPERTY(VisibleAnywhere, Category = "Components") TArray<TObjectPtr<UTextRenderComponent>> Numbers;

private:
	TArray<float> NumberAge;
	int32 NextNumber = 0;
	float Wobble = 0.f;
	float WobbleDir = 1.f;
	float DeadTime = -1.f;
	float Clock = 0.f;
};

/** Ловушка с шипами: каждый раз, когда герой касается её, наносит урон.
 *  Если стоять на ней, урон повторяется раз в RepeatInterval секунд. */
UCLASS(Blueprintable)
class ULTIMATUM_API AHurtBox : public AActor
{
	GENERATED_BODY()
public:
	AHurtBox();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HurtBox") float Damage = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HurtBox") float RepeatInterval = 1.f;

protected:
	virtual void BeginPlay() override;
	UFUNCTION() void OnBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);
	UFUNCTION() void OnEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);
	void Hurt(AActor* Victim);

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UBoxComponent> Box;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Plate;
	UPROPERTY(VisibleAnywhere, Category = "Components") TArray<TObjectPtr<UStaticMeshComponent>> Spikes;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UTextRenderComponent> Label;

private:
	TWeakObjectPtr<AActor> Inside;
	float RepeatTimer = 0.f;
	float Flash = 0.f;
};
