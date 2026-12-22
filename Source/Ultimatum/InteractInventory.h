// HW3: tiny inventory for the whole play session (which items the player has).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "InteractInventory.generated.h"

UCLASS()
class ULTIMATUM_API UInteractInventory : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddItem(FName Item) { if (!Item.IsNone()) { Items.Add(Item); } }

	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool HasItem(FName Item) const { return Item.IsNone() || Items.Contains(Item); }

private:
	TSet<FName> Items;
};
