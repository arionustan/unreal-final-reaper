// Мелкие актёры уровня: чекпоинт, факел и триггер задания.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReaperProps.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UInstancedStaticMeshComponent;
class UAudioComponent;

/** Кристалл-чекпоинт: игрок проходит рядом, и после смерти вернётся сюда. */
UCLASS(Blueprintable)
class ULTIMATUM_API ACheckpoint : public AActor
{
	GENERATED_BODY()
public:
	ACheckpoint();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(BlueprintReadOnly, Category = "Checkpoint") bool bActivated = false;

protected:
	virtual void BeginPlay() override;
	UFUNCTION() void OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Base;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Crystal;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UBoxComponent> Trigger;
private:
	float Clock = 0.f;
};

/** Факел: пламя, мерцающий свет, искры и треск огня. */
UCLASS(Blueprintable)
class ULTIMATUM_API ATorch : public AActor
{
	GENERATED_BODY()
public:
	ATorch();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch") FLinearColor FireColor = FLinearColor(1.f, 0.45f, 0.1f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch") float Brightness = 9000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Torch") bool bWallMounted = false;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Pole;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Bowl;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Flame;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> FlameCore;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UInstancedStaticMeshComponent> Embers;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UAudioComponent> Crackle;
private:
	float Clock = 0.f;
	TArray<FVector> EmberPos;
	TArray<float> EmberAge;
};

/** Невидимый триггер: игрок вошёл, и задание в интерфейсе меняется. */
UCLASS(Blueprintable)
class ULTIMATUM_API AObjectiveTrigger : public AActor
{
	GENERATED_BODY()
public:
	AObjectiveTrigger();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective") FString Objective;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective") FString Hint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective") FVector Extent = FVector(150.f, 400.f, 200.f);

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	UFUNCTION() void OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UBoxComponent> Box;
private:
	bool bDone = false;
};
