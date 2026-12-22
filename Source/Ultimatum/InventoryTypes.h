// Task 07: типы предметов инвентаря и их описание.
// Каждый предмет описан одной строкой в таблице ItemDB: название, категория, размер стопки, цвет, сила эффекта.
#pragma once
#include "CoreMinimal.h"
#include "InventoryTypes.generated.h"

/** Все виды предметов. None означает пустую ячейку. */
UENUM(BlueprintType)
enum class EItemType : uint8
{
	None,
	// Расходники
	HealthPotion,
	Medkit,
	ManaPotion,
	StaminaElixir,
	SoulBread,
	// Не расходуются
	CryptKey,
	Lantern,
	OldMap,
	GoldCoins,
	RuneAmulet,
	// Оружие
	Scythe,
	SoulTome,
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EItemCategory : uint8
{
	Consumable,
	NonConsumable,
	Weapon
};

/** Описание вида предмета. */
struct FItemDef
{
	FString Name;          // полное название
	FString Short;         // 2-3 буквы для иконки в HUD
	FString Desc;          // описание для панели инвентаря
	EItemCategory Category = EItemCategory::Consumable;
	int32 MaxStack = 1;
	FLinearColor Color = FLinearColor::White;
	float Amount = 0.f;    // сколько лечит/восстанавливает
};

/** Одна ячейка инвентаря. */
USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory") EItemType Type = EItemType::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory") int32 Count = 0;
	FInventorySlot() {}
	FInventorySlot(EItemType InType, int32 InCount) : Type(InType), Count(InCount) {}
	bool IsEmpty() const { return Type == EItemType::None || Count <= 0; }
};

namespace ItemDB
{
	inline const FItemDef& Get(EItemType T)
	{
		static TArray<FItemDef> Defs;
		if (Defs.Num() == 0)
		{
			Defs.SetNum(static_cast<int32>(EItemType::Count));
			auto Set = [](FItemDef& D, const TCHAR* N, const TCHAR* S, const TCHAR* Desc, EItemCategory C, int32 Stack, FLinearColor Col, float A)
			{
				D.Name = N; D.Short = S; D.Desc = Desc; D.Category = C; D.MaxStack = Stack; D.Color = Col; D.Amount = A;
			};
			auto& X = Defs;
			Set(X[(int32)EItemType::None], TEXT(""), TEXT(""), TEXT(""), EItemCategory::NonConsumable, 0, FLinearColor::Black, 0.f);
			Set(X[(int32)EItemType::HealthPotion], TEXT("Зелье здоровья"), TEXT("HP"), TEXT("Восстанавливает 35 здоровья"), EItemCategory::Consumable, 5, FLinearColor(0.9f, 0.08f, 0.1f), 35.f);
			Set(X[(int32)EItemType::Medkit], TEXT("Аптечка"), TEXT("+"), TEXT("Полностью восстанавливает здоровье"), EItemCategory::Consumable, 2, FLinearColor(0.95f, 0.95f, 0.95f), 100.f);
			Set(X[(int32)EItemType::ManaPotion], TEXT("Зелье маны"), TEXT("MP"), TEXT("Восстанавливает 50 маны"), EItemCategory::Consumable, 5, FLinearColor(0.15f, 0.35f, 1.f), 50.f);
			Set(X[(int32)EItemType::StaminaElixir], TEXT("Эликсир выносливости"), TEXT("ST"), TEXT("Полностью восстанавливает выносливость"), EItemCategory::Consumable, 5, FLinearColor(0.2f, 0.9f, 0.25f), 100.f);
			Set(X[(int32)EItemType::SoulBread], TEXT("Хлеб душ"), TEXT("Хл"), TEXT("Еда: +15 здоровья и +40 выносливости"), EItemCategory::Consumable, 5, FLinearColor(0.75f, 0.5f, 0.22f), 15.f);
			Set(X[(int32)EItemType::CryptKey], TEXT("Ключ от склепа"), TEXT("Кл"), TEXT("Старый ключ. Не расходуется"), EItemCategory::NonConsumable, 1, FLinearColor(1.f, 0.78f, 0.2f), 0.f);
			Set(X[(int32)EItemType::Lantern], TEXT("Фонарь душ"), TEXT("Фн"), TEXT("Использовать: включить или выключить свет"), EItemCategory::NonConsumable, 1, FLinearColor(1.f, 0.85f, 0.4f), 0.f);
			Set(X[(int32)EItemType::OldMap], TEXT("Старая карта"), TEXT("Кр"), TEXT("Карта подземелья. Не расходуется"), EItemCategory::NonConsumable, 1, FLinearColor(0.85f, 0.75f, 0.55f), 0.f);
			Set(X[(int32)EItemType::GoldCoins], TEXT("Золотые монеты"), TEXT("$"), TEXT("Валюта, складывается до 99"), EItemCategory::NonConsumable, 99, FLinearColor(1.f, 0.8f, 0.1f), 0.f);
			Set(X[(int32)EItemType::RuneAmulet], TEXT("Рунный амулет"), TEXT("Ам"), TEXT("Пока в инвентаре: +25 к макс. выносливости"), EItemCategory::NonConsumable, 1, FLinearColor(0.7f, 0.3f, 1.f), 25.f);
			Set(X[(int32)EItemType::Scythe], TEXT("Коса жнеца"), TEXT("Кс"), TEXT("Оружие ближнего боя. Каждый удар тратит выносливость"), EItemCategory::Weapon, 1, FLinearColor(0.45f, 0.85f, 1.f), 0.f);
			Set(X[(int32)EItemType::SoulTome], TEXT("Книга душ"), TEXT("Кн"), TEXT("Магия: каждый снаряд тратит ману"), EItemCategory::Weapon, 1, FLinearColor(0.65f, 0.35f, 1.f), 0.f);
		}
		const int32 I = static_cast<int32>(T);
		return Defs.IsValidIndex(I) ? Defs[I] : Defs[0];
	}
}
