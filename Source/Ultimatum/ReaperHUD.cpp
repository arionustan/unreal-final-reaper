#include "ReaperHUD.h"
#include "EnemyWraith.h"
#include "EnemyBase.h"
#include "FinalUI.h"
#include "GameRun.h"
#include "GameMessages.h"
#include "HeroCharacter.h"
#include "InventoryComponent.h"
#include "ItemPickup.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

AReaperGameMode::AReaperGameMode()
{
	HUDClass = AReaperHUD::StaticClass();
}

// Общий множитель размера текста: на маленьком окне PIE шрифт был слишком мелким.
static constexpr float TextBoost = 1.4f;

UFont* AReaperHUD::Font()
{
	if (!CachedFont)
	{
		CachedFont = GEngine ? GEngine->GetLargeFont() : nullptr;
	}
	return CachedFont;
}

void AReaperHUD::Rect(float X, float Y, float W, float H, const FLinearColor& C)
{
	DrawRect(C, X, Y, W, H);
}

float AReaperHUD::TextWidth(const FString& S, float Scale)
{
	float XL = 0.f, YL = 0.f;
	GetTextSize(S, XL, YL, Font(), Scale * TextBoost);
	return XL;
}

void AReaperHUD::Text(const FString& S, float X, float Y, float Scale, const FLinearColor& C, bool bCenter)
{
	if (bCenter) X -= TextWidth(S, Scale) * 0.5f;
	DrawText(S, FLinearColor(0.f, 0.f, 0.f, C.A * 0.8f), X + 2.f, Y + 2.f, Font(), Scale * TextBoost);
	DrawText(S, C, X, Y, Font(), Scale * TextBoost);
}

void AReaperHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !Font()) return;
	// Final: когда открыт экран меню/паузы/победы, игровой HUD не рисуем.
	if (FinalUI::IsOpen()) return;
	const float Dt = GetWorld()->GetDeltaSeconds();
	Clock += Dt;
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const float U = H / 1080.f;          // масштаб под разрешение
	UGameMessages* M = UGameMessages::Get(this);
	if (M) M->Advance(Dt);
	AHeroCharacter* Hero = Cast<AHeroCharacter>(GetOwningPawn());

	// ---- Красная вспышка по краям при уроне
	if (M && M->Flash > 0.f)
	{
		const float A = M->Flash * 0.45f;
		Rect(0, 0, W, H, FLinearColor(0.6f, 0.f, 0.f, A * 0.35f));
		Rect(0, 0, W, 60 * U, FLinearColor(0.8f, 0.f, 0.f, A));
		Rect(0, H - 60 * U, W, 60 * U, FLinearColor(0.8f, 0.f, 0.f, A));
	}

	// ---- Задание (слева сверху)
	if (M && !M->Objective.IsEmpty())
	{
		const float X = 40 * U, Y = 40 * U;
		const float TW = FMath::Max(TextWidth(M->Objective, 0.85f * U), 260 * U);
		const float Pulse = M->ObjectiveAge < 1.5f ? (1.f - M->ObjectiveAge / 1.5f) : 0.f;
		Rect(X - 14 * U, Y - 10 * U, TW + 40 * U, 86 * U, FLinearColor(0.02f, 0.02f, 0.04f, 0.62f));
		Rect(X - 14 * U, Y - 10 * U, 5 * U, 86 * U, FLinearColor(1.f, 0.72f, 0.2f, 0.9f));
		if (Pulse > 0.f) Rect(X - 14 * U, Y - 10 * U, TW + 40 * U, 86 * U, FLinearColor(1.f, 0.8f, 0.3f, 0.25f * Pulse));
		Text(TEXT("ЗАДАНИЕ"), X + 6 * U, Y, 0.6f * U, FLinearColor(1.f, 0.75f, 0.25f));
		Text(M->Objective, X + 6 * U, Y + 30 * U, 0.85f * U, FLinearColor::White);
	}

	// ---- Здоровье, выносливость, мана и рывок (слева снизу)
	if (Hero)
	{
		const float X = 40 * U, BW = 360 * U, BH = 20 * U;
		const float Y0 = H - 250 * U;
		Rect(X - 12 * U, Y0 - 12 * U, BW + 24 * U, 222 * U, FLinearColor(0.02f, 0.02f, 0.04f, 0.55f));
		auto Bar = [&](const TCHAR* Name, float Y, float P, float Value, float Max, const FLinearColor& Col, const FLinearColor& Back)
		{
			Text(Name, X, Y, 0.5f * U, FLinearColor(0.9f, 0.9f, 0.9f, 0.9f));
			Rect(X, Y + 24 * U, BW, BH, Back);
			Rect(X, Y + 24 * U, BW * FMath::Clamp(P, 0.f, 1.f), BH, Col);
			Text(FString::Printf(TEXT("%.0f / %.0f"), Value, Max), X + BW - 110 * U, Y + 22 * U, 0.55f * U, FLinearColor::White);
		};
		const float HP = Hero->GetHealthPercent();
		Bar(TEXT("ЗДОРОВЬЕ"), Y0, HP, Hero->Health, Hero->MaxHealth,
			FLinearColor::LerpUsingHSV(FLinearColor(0.9f, 0.08f, 0.05f), FLinearColor(0.2f, 0.85f, 0.3f), HP), FLinearColor(0.15f, 0.02f, 0.02f, 0.9f));
		Bar(TEXT("ВЫНОСЛИВОСТЬ"), Y0 + 52 * U, Hero->GetStaminaPercent(), Hero->Stamina, Hero->GetMaxStaminaTotal(),
			FLinearColor(0.95f, 0.8f, 0.15f), FLinearColor(0.15f, 0.12f, 0.02f, 0.9f));
		Bar(TEXT("МАНА"), Y0 + 104 * U, Hero->GetManaPercent(), Hero->Mana, Hero->MaxMana,
			FLinearColor(0.25f, 0.45f, 1.f), FLinearColor(0.03f, 0.05f, 0.15f, 0.9f));

		const float DashP = Hero->GetDashCooldownPercent();
		const float DY = Y0 + 166 * U;
		Text(TEXT("РЫВОК [Q]"), X, DY, 0.5f * U, FLinearColor(0.7f, 0.9f, 1.f, 0.9f));
		Rect(X + 120 * U, DY + 6 * U, 160 * U, 10 * U, FLinearColor(0.05f, 0.1f, 0.15f, 0.9f));
		Rect(X + 120 * U, DY + 6 * U, 160 * U * DashP, 10 * U, DashP >= 1.f ? FLinearColor(0.3f, 0.85f, 1.f) : FLinearColor(0.2f, 0.4f, 0.6f));
	}

	// ---- Оружие (справа снизу, над подсказкой)
	if (Hero && !Hero->bIsDead)
	{
		const bool bMagic = Hero->CurrentWeapon == EHeroWeapon::Magic;
		const bool bNone = Hero->CurrentWeapon == EHeroWeapon::None;
		const FLinearColor Accent = bNone ? FLinearColor(0.7f, 0.7f, 0.7f) : (bMagic ? FLinearColor(0.7f, 0.45f, 1.f) : FLinearColor(0.45f, 0.85f, 1.f));
		const float PW = 380 * U, PH = 118 * U;
		const float X = W - PW - 40 * U, Y = H - PH - 80 * U;
		Rect(X, Y, PW, PH, FLinearColor(0.02f, 0.02f, 0.04f, 0.6f));
		Rect(X + PW - 5 * U, Y, 5 * U, PH, Accent);
		Text(TEXT("ОРУЖИЕ"), X + 16 * U, Y + 10 * U, 0.5f * U, FLinearColor(0.8f, 0.8f, 0.8f, 0.9f));
		Text(Hero->GetWeaponName(), X + 16 * U, Y + 34 * U, 0.85f * U, Accent);
		for (int32 i = 0; i < 2; ++i)
		{
			const EHeroWeapon Wp = i == 0 ? EHeroWeapon::Scythe : EHeroWeapon::Magic;
			const bool bSel = Hero->CurrentWeapon == Wp;
			const bool bOwned = Hero->HasWeaponItem(Wp);
			const float SX = X + PW - 120 * U + i * 52 * U, SY = Y + 12 * U;
			Rect(SX, SY, 44 * U, 44 * U, bSel ? FLinearColor(Accent.R, Accent.G, Accent.B, 0.55f) : FLinearColor(0.1f, 0.1f, 0.12f, bOwned ? 0.7f : 0.25f));
			Text(FString::Printf(TEXT("%d"), i + 1), SX + 22 * U, SY + 8 * U, 0.7f * U, bOwned ? FLinearColor::White : FLinearColor(0.4f, 0.4f, 0.4f), true);
		}
		FString Info;
		FLinearColor InfoCol(0.8f, 0.8f, 0.8f, 0.95f);
		if (bNone) Info = TEXT("подбери оружие (E)");
		else if (bMagic)
		{
			Info = Hero->bIsReloading ? FString(TEXT("медитация... мана восстанавливается"))
				: FString::Printf(TEXT("снаряд = %.0f маны   [R] медитация"), Hero->ManaPerCast);
			InfoCol = Hero->Mana < Hero->ManaPerCast ? FLinearColor(1.f, 0.4f, 0.3f) : FLinearColor(0.6f, 0.7f, 1.f);
		}
		else
		{
			Info = FString::Printf(TEXT("удар = %.0f выносливости"), Hero->MeleeStaminaCost);
			InfoCol = Hero->Stamina < Hero->MeleeStaminaCost ? FLinearColor(1.f, 0.4f, 0.3f) : FLinearColor(1.f, 0.85f, 0.4f);
		}
		Text(Info, X + 16 * U, Y + 80 * U, 0.5f * U, InfoCol);
	}

	// ---- Инвентарь: панель ячеек внизу по центру (Task 07)
	if (Hero && Hero->Inventory && !Hero->bIsDead)
	{
		UInventoryComponent* Inv = Hero->Inventory;
		const int32 N = Inv->Slots.Num();
		const float S = 76 * U, Gap = 8 * U;
		const float TotalW = N * S + (N - 1) * Gap;
		const float X0 = (W - TotalW) * 0.5f, Y0 = H - 150 * U;
		Rect(X0 - 14 * U, Y0 - 44 * U, TotalW + 28 * U, S + 60 * U, FLinearColor(0.02f, 0.02f, 0.04f, Hero->bInventoryOpen ? 0.8f : 0.5f));
		Text(FString::Printf(TEXT("ИНВЕНТАРЬ %d/%d   [Tab]"), Inv->UsedSlots(), Inv->Capacity), X0, Y0 - 38 * U, 0.5f * U,
			Inv->UsedSlots() >= Inv->Capacity ? FLinearColor(1.f, 0.45f, 0.35f) : FLinearColor(0.85f, 0.85f, 0.85f));
		const FInventorySlot& Sel = Inv->GetSelected();
		if (!Sel.IsEmpty())
		{
			const FItemDef& SD = ItemDB::Get(Sel.Type);
			Text(SD.Name, X0 + TotalW, Y0 - 38 * U, 0.55f * U, SD.Color, false);
		}
		for (int32 i = 0; i < N; ++i)
		{
			const FInventorySlot& Sl = Inv->Slots[i];
			const float SX = X0 + i * (S + Gap);
			const bool bSel = i == Inv->SelectedSlot;
			Rect(SX, Y0, S, S, bSel ? FLinearColor(1.f, 0.85f, 0.35f, 0.9f) : FLinearColor(0.25f, 0.25f, 0.3f, 0.6f));
			Rect(SX + 3 * U, Y0 + 3 * U, S - 6 * U, S - 6 * U, FLinearColor(0.05f, 0.05f, 0.07f, 0.95f));
			if (!Sl.IsEmpty())
			{
				const FItemDef& D = ItemDB::Get(Sl.Type);
				// "Иконка": цветной кружок-плашка и короткое обозначение предмета.
				Rect(SX + 9 * U, Y0 + 9 * U, S - 18 * U, S - 18 * U, FLinearColor(D.Color.R, D.Color.G, D.Color.B, 0.35f));
				Rect(SX + 9 * U, Y0 + S - 14 * U, S - 18 * U, 5 * U, D.Color);
				Text(D.Short, SX + S * 0.5f, Y0 + 14 * U, 0.7f * U, FLinearColor::White, true);
				if (Sl.Count > 1) Text(FString::Printf(TEXT("%d"), Sl.Count), SX + S - 22 * U, Y0 + S - 30 * U, 0.5f * U, FLinearColor::White);
			}
		}

		// Развёрнутая панель с описанием выбранного предмета.
		if (Hero->bInventoryOpen)
		{
			const float PW = FMath::Max(TotalW, 1000 * U), PH = 190 * U;
			const float PX = (W - PW) * 0.5f, PY = Y0 - 60 * U - PH;
			Rect(PX, PY, PW, PH, FLinearColor(0.02f, 0.02f, 0.05f, 0.85f));
			Rect(PX, PY, PW, 4 * U, FLinearColor(1.f, 0.8f, 0.3f, 0.9f));
			if (Sel.IsEmpty())
			{
				Text(TEXT("Пустая ячейка"), PX + 20 * U, PY + 18 * U, 0.8f * U, FLinearColor(0.7f, 0.7f, 0.7f));
			}
			else
			{
				const FItemDef& D = ItemDB::Get(Sel.Type);
				const TCHAR* Cat = D.Category == EItemCategory::Consumable ? TEXT("Расходник") : (D.Category == EItemCategory::Weapon ? TEXT("Оружие") : TEXT("Не расходуется"));
				Text(FString::Printf(TEXT("%s  x%d"), *D.Name, Sel.Count), PX + 20 * U, PY + 16 * U, 0.85f * U, D.Color);
				Text(FString::Printf(TEXT("%s   (стопка до %d)"), Cat, D.MaxStack), PX + 20 * U, PY + 58 * U, 0.5f * U, FLinearColor(0.75f, 0.75f, 0.75f));
				Text(D.Desc, PX + 20 * U, PY + 92 * U, 0.6f * U, FLinearColor::White);
			}
			Text(TEXT("F использовать / взять в руки     G выбросить     Z / X или колесо: выбор ячейки     Tab закрыть"),
				PX + 20 * U, PY + PH - 36 * U, 0.48f * U, FLinearColor(1.f, 0.85f, 0.45f));
		}
	}

	// ---- Подсказка подбора предмета
	if (Hero && !Hero->bIsDead)
	{
		if (AItemPickup* P = Hero->GetFocusedPickup())
		{
			const FItemDef& D = ItemDB::Get(P->ItemType);
			UInventoryComponent* Inv = Hero->Inventory;
			bool bRoom = !Inv;
			if (Inv)
			{
				for (const FInventorySlot& Sl : Inv->Slots)
				{
					if (Sl.IsEmpty() || (Sl.Type == P->ItemType && Sl.Count < D.MaxStack)) { bRoom = true; break; }
				}
			}
			const FString Msg = P->Count > 1 ? FString::Printf(TEXT("[E] Подобрать: %s x%d"), *D.Name, P->Count) : FString::Printf(TEXT("[E] Подобрать: %s"), *D.Name);
			const float Sc = 0.8f * U;
			const float TW = TextWidth(Msg, Sc);
			const float PY = H * 0.6f;
			Rect((W - TW) * 0.5f - 20 * U, PY - 8 * U, TW + 40 * U, bRoom ? 62 * U : 104 * U, FLinearColor(0.02f, 0.02f, 0.04f, 0.7f));
			Text(Msg, W * 0.5f, PY, Sc, D.Color, true);
			if (!bRoom) Text(TEXT("инвентарь полон"), W * 0.5f, PY + 50 * U, 0.6f * U, FLinearColor(1.f, 0.35f, 0.3f), true);
		}
	}

	// ---- Прицел стойки (по центру)
	if (Hero && (Hero->bIsAiming || Hero->bMagicReady) && !Hero->bIsDead && Hero->CurrentWeapon != EHeroWeapon::None)
	{
		const float CX = W * 0.5f, CY = H * 0.5f, S = 10 * U;
		const FLinearColor C(0.6f, 0.9f, 1.f, 0.85f);
		Rect(CX - 1.5f * U, CY - S * 1.6f, 3 * U, S, C);
		Rect(CX - 1.5f * U, CY + S * 0.6f, 3 * U, S, C);
		Rect(CX - S * 1.6f, CY - 1.5f * U, S, 3 * U, C);
		Rect(CX + S * 0.6f, CY - 1.5f * U, S, 3 * U, C);
	}

	// ---- Полоски здоровья врагов над головой
	if (PlayerOwner && PlayerOwner->PlayerCameraManager)
	{
		const FVector CamLoc = PlayerOwner->PlayerCameraManager->GetCameraLocation();
		const FVector CamFwd = PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector();
		for (TActorIterator<AEnemyWraith> It(GetWorld()); It; ++It)
		{
			AEnemyWraith* E = *It;
			if (E->IsDead() || (!E->IsAggro() && E->TimeSinceHit() > 3.f)) continue;
			const FVector Head = E->GetActorLocation() + FVector(0, 0, 120.f);
			if (FVector::DotProduct(Head - CamLoc, CamFwd) <= 0.f || FVector::Dist(Head, CamLoc) > 3000.f) continue;
			const FVector S = Canvas->Project(Head);
			const float BW = 110 * U, BH = 9 * U;
			Rect(S.X - BW * 0.5f - 2 * U, S.Y - 2 * U, BW + 4 * U, BH + 4 * U, FLinearColor(0.f, 0.f, 0.f, 0.6f));
			Rect(S.X - BW * 0.5f, S.Y, BW * E->GetHealthPercent(), BH, FLinearColor(0.65f, 0.25f, 1.f, 0.95f));
		}

		// Endterm: враги на Behavior Tree. Имя, полоска здоровья и значок "!" при обнаружении игрока.
		int32 Alive = 0;
		for (TActorIterator<AEnemyBase> It(GetWorld()); It; ++It)
		{
			AEnemyBase* E = *It;
			if (E->IsDead()) continue;
			++Alive;
			if (!E->GetCombatTarget() && E->TimeSinceHit() > 3.f) continue;
			const FVector Head = E->GetActorLocation() + FVector(0, 0, 135.f);
			if (FVector::DotProduct(Head - CamLoc, CamFwd) <= 0.f || FVector::Dist(Head, CamLoc) > 3500.f) continue;
			const FVector S = Canvas->Project(Head);
			const float BW = 120 * U, BH = 10 * U;
			FLinearColor C = E->GlowColor; C.A = 0.95f;
			if (E->IsEnraged()) C = FLinearColor(1.f, 0.2f, 0.1f, 0.95f);
			Rect(S.X - BW * 0.5f - 2 * U, S.Y - 2 * U, BW + 4 * U, BH + 4 * U, FLinearColor(0.f, 0.f, 0.f, 0.6f));
			Rect(S.X - BW * 0.5f, S.Y, BW * E->GetHealthPercent(), BH, C);
			Text(E->DisplayName.ToString(), S.X, S.Y - 28 * U, 0.42f * U, FLinearColor(1.f, 1.f, 1.f, 0.9f), true);
			if (E->TimeSinceAggro() < 1.2f)
			{
				Text(TEXT("!"), S.X, S.Y - 70 * U, 1.1f * U, FLinearColor(1.f, 0.85f, 0.2f, 1.f), true);
			}
		}
		if (Alive > 0)
		{
			const FString Count = FString::Printf(TEXT("Врагов осталось: %d"), Alive);
			const float TW = TextWidth(Count, 0.6f * U);
			Rect(W - TW - 56 * U, 76 * U, TW + 32 * U, 40 * U, FLinearColor(0.02f, 0.02f, 0.04f, 0.6f));
			Text(Count, W - TW - 40 * U, 82 * U, 0.6f * U, FLinearColor(1.f, 0.8f, 0.8f, 1.f), false);
		}
	}

	// Final: глава, жизни и время прохождения (справа сверху).
	if (UGameRun* Run = UGameRun::Get(this))
	{
		const FString Chapter = FinalUI::ChapterTitle(this);
		const FString Info = FString::Printf(TEXT("%s     Жизни: %d / %d     %s"), *Chapter, Run->Lives, Run->MaxLives, *UGameRun::FormatTime(Run->GetElapsed()));
		const float TW = TextWidth(Info, 0.6f * U);
		Rect(W - TW - 56 * U, 24 * U, TW + 32 * U, 40 * U, FLinearColor(0.02f, 0.02f, 0.04f, 0.6f));
		Text(Info, W - TW - 40 * U, 30 * U, 0.6f * U, Run->Lives <= 1 ? FLinearColor(1.f, 0.45f, 0.4f, 1.f) : FLinearColor(0.9f, 0.85f, 1.f, 1.f), false);
	}

	// ---- Сообщения (сверху по центру, чтобы не перекрывать инвентарь)
	if (M)
	{
		float Y = H * 0.14f;
		for (int32 i = M->Messages.Num() - 1; i >= 0; --i)
		{
			const FReaperMessage& Msg = M->Messages[i];
			const float Age = Msg.Total - Msg.Life;
			const float A = FMath::Clamp(FMath::Min(Age * 5.f, Msg.Life * 2.f), 0.f, 1.f);
			const float TW = TextWidth(Msg.Text, 0.8f * U);
			Rect(W * 0.5f - TW * 0.5f - 22 * U, Y - 8 * U, TW + 44 * U, 56 * U, FLinearColor(0.02f, 0.02f, 0.04f, 0.6f * A));
			FLinearColor C = Msg.Color; C.A = A;
			Text(Msg.Text, W * 0.5f, Y, 0.8f * U, C, true);
			Y += 64 * U;
		}
	}

	// ---- Баннер (победа / смерть)
	if (M && M->BannerLife > 0.f)
	{
		const float Age = M->BannerTotal - M->BannerLife;
		const float A = FMath::Clamp(FMath::Min(Age * 2.f, M->BannerLife * 1.5f), 0.f, 1.f);
		Rect(0, H * 0.36f, W, H * 0.24f, FLinearColor(0.f, 0.f, 0.f, 0.65f * A));
		Text(M->BannerTitle, W * 0.5f, H * 0.39f, 2.4f * U, FLinearColor(1.f, 0.8f, 0.3f, A), true);
		Text(M->BannerSub, W * 0.5f, H * 0.39f + 110 * U, 1.0f * U, FLinearColor(1.f, 1.f, 1.f, A), true);
	}

	// ---- Подсказка управления (снизу справа)
	if (bShowControls)
	{
		const float S = 0.5f * U;
		const float TW = TextWidth(ControlsText, S);
		Rect(W - TW - 50 * U, H - 56 * U, TW + 30 * U, 42 * U, FLinearColor(0.02f, 0.02f, 0.04f, 0.45f));
		Text(ControlsText, W - TW - 35 * U, H - 48 * U, S, FLinearColor(0.85f, 0.85f, 0.85f, 0.85f));
	}
}
