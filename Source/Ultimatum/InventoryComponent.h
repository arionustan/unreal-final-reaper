// Task 07: инвентарь фиксированного размера.
// Ячеек ровно Capacity, их число не меняется. Одинаковые предметы складываются в стопку до MaxStack.
// Если места нет, TryAdd возвращает остаток, и предмет остаётся лежать в мире.
#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryTypes.h"
#include "InventoryComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnInventoryChanged);

UCLASS(ClassGroup = (Reaper), meta = (BlueprintSpawnableComponent))
class ULTIMATUM_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UInventoryComponent();

	/** Размер инвентаря (фиксированный). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1", ClampMax = "20")) int32 Capacity = 10;
	/** Что лежит в инвентаре при старте. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory") TArray<FInventorySlot> StartingItems;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory") TArray<FInventorySlot> Slots;
	UPROPERTY(BlueprintReadOnly, Category = "Inventory") int32 SelectedSlot = 0;

	/** Положить Count штук. Возвращает, сколько НЕ поместилось (0 = всё поместилось). */
	int32 TryAdd(EItemType Type, int32 Count);
	/** Убрать Count штук из ячейки. */
	bool RemoveFromSlot(int32 Index, int32 Count = 1);
	/** Убрать Count штук данного типа откуда угодно. */
	bool RemoveType(EItemType Type, int32 Count = 1);

	int32 CountOf(EItemType Type) const;
	bool Has(EItemType Type) const { return CountOf(Type) > 0; }
	int32 FindSlot(EItemType Type) const;
	const FInventorySlot& GetSlot(int32 Index) const;
	const FInventorySlot& GetSelected() const { return GetSlot(SelectedSlot); }
	int32 UsedSlots() const;
	void SelectNext(int32 Dir);
	void Select(int32 Index);

	FOnInventoryChanged OnChanged;

protected:
	virtual void BeginPlay() override;
};
