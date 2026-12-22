// Task 07: предмет, лежащий в мире. Подбирается на E, если в инвентаре есть место.
// Внешний вид собирается из нескольких деталей (сферы, цилиндры, конусы, меш косы) с разными материалами,
// поэтому у каждого из 12 видов предметов своя форма и цвет.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InventoryTypes.h"
#include "ItemPickup.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API AItemPickup : public AActor
{
	GENERATED_BODY()
public:
	AItemPickup();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item") EItemType ItemType = EItemType::HealthPotion;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "1")) int32 Count = 1;
	/** Расстояние, с которого можно подобрать. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item") float PickupRadius = 230.f;

	/** Настроить вид после смены типа или количества (например, при выбрасывании из инвентаря). */
	void Setup(EItemType InType, int32 InCount);
	/** Подсветка, когда герой рядом. */
	void SetHighlighted(bool b);
	/** Предмет не поместился: короткая тряска. */
	void Reject();

protected:
	virtual void BeginPlay() override;
	void BuildVisual();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<USceneComponent> Visual;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UStaticMeshComponent> Pedestal;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components") TObjectPtr<UTextRenderComponent> Label;

private:
	float Clock = 0.f;
	float RejectTime = 0.f;
	bool bHighlighted = false;
};
