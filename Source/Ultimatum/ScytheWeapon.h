// Коса героя: модель, свечение лезвия и светящийся след (trail) при ударе.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScytheWeapon.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class ULTIMATUM_API AScytheWeapon : public AActor
{
	GENERATED_BODY()
public:
	AScytheWeapon();
	virtual void Tick(float DeltaSeconds) override;

	/** Включить или выключить след за лезвием (на время удара). */
	UFUNCTION(BlueprintCallable, Category = "Scythe") void SetTrailActive(bool bActive);
	/** Начало и конец лезвия в мировых координатах, для проверки попаданий. */
	void GetBladeSegment(FVector& OutBase, FVector& OutTip) const;
	/** Вспышка свечения лезвия (при попадании). */
	void Pulse(float Strength = 1.f) { PulseValue = FMath::Max(PulseValue, Strength); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scythe") FLinearColor TrailColor = FLinearColor(0.35f, 0.8f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scythe") float TrailLife = 0.22f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scythe") float TrailIntensity = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scythe") float IdleGlow = 600.f;

protected:
	virtual void BeginPlay() override;
	void RebuildTrail();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> BladeBase;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> BladeTip;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UPointLightComponent> BladeLight;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UProceduralMeshComponent> Trail;

private:
	struct FTrailSample { FVector Base; FVector Tip; float Time; };
	TArray<FTrailSample> Samples;
	bool bTrail = false;
	float PulseValue = 0.f;
	float Clock = 0.f;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TrailMID;
};
