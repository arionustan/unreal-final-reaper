#include "InventoryComponent.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	Slots.SetNum(Capacity);
	for (const FInventorySlot& S : StartingItems)
	{
		if (!S.IsEmpty()) TryAdd(S.Type, S.Count);
	}
}

static FInventorySlot GEmptySlot;

const FInventorySlot& UInventoryComponent::GetSlot(int32 Index) const
{
	return Slots.IsValidIndex(Index) ? Slots[Index] : GEmptySlot;
}

int32 UInventoryComponent::TryAdd(EItemType Type, int32 Count)
{
	if (Type == EItemType::None || Count <= 0) return 0;
	const int32 MaxStack = FMath::Max(1, ItemDB::Get(Type).MaxStack);
	int32 Left = Count;
	// Сначала доливаем в существующие стопки того же типа.
	for (FInventorySlot& S : Slots)
	{
		if (Left <= 0) break;
		if (S.Type == Type && S.Count < MaxStack)
		{
			const int32 Add = FMath::Min(Left, MaxStack - S.Count);
			S.Count += Add;
			Left -= Add;
		}
	}
	// Потом занимаем пустые ячейки.
	for (FInventorySlot& S : Slots)
	{
		if (Left <= 0) break;
		if (S.IsEmpty())
		{
			const int32 Add = FMath::Min(Left, MaxStack);
			S.Type = Type;
			S.Count = Add;
			Left -= Add;
		}
	}
	if (Left != Count) OnChanged.Broadcast();
	return Left;
}

bool UInventoryComponent::RemoveFromSlot(int32 Index, int32 Count)
{
	if (!Slots.IsValidIndex(Index) || Slots[Index].IsEmpty()) return false;
	FInventorySlot& S = Slots[Index];
	S.Count -= FMath::Max(1, Count);
	if (S.Count <= 0)
	{
		S.Type = EItemType::None;
		S.Count = 0;
	}
	OnChanged.Broadcast();
	return true;
}

bool UInventoryComponent::RemoveType(EItemType Type, int32 Count)
{
	const int32 I = FindSlot(Type);
	return I != INDEX_NONE && RemoveFromSlot(I, Count);
}

int32 UInventoryComponent::CountOf(EItemType Type) const
{
	int32 N = 0;
	for (const FInventorySlot& S : Slots) if (S.Type == Type) N += S.Count;
	return N;
}

int32 UInventoryComponent::FindSlot(EItemType Type) const
{
	for (int32 i = 0; i < Slots.Num(); ++i) if (Slots[i].Type == Type && Slots[i].Count > 0) return i;
	return INDEX_NONE;
}

int32 UInventoryComponent::UsedSlots() const
{
	int32 N = 0;
	for (const FInventorySlot& S : Slots) if (!S.IsEmpty()) ++N;
	return N;
}

void UInventoryComponent::SelectNext(int32 Dir)
{
	if (Slots.Num() == 0) return;
	SelectedSlot = (SelectedSlot + (Dir >= 0 ? 1 : -1) + Slots.Num()) % Slots.Num();
}

void UInventoryComponent::Select(int32 Index)
{
	if (Slots.IsValidIndex(Index)) SelectedSlot = Index;
}
