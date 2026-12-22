#include "GameMessages.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

UGameMessages* UGameMessages::Get(const UObject* WorldContext)
{
	UGameInstance* GI = WorldContext ? UGameplayStatics::GetGameInstance(WorldContext) : nullptr;
	return GI ? GI->GetSubsystem<UGameMessages>() : nullptr;
}

void UGameMessages::Post(const UObject* WorldContext, float Duration, const FColor& Color, const FString& Text)
{
	if (UGameMessages* M = Get(WorldContext))
	{
		FReaperMessage Msg;
		Msg.Text = Text;
		Msg.Color = FLinearColor(Color);
		Msg.Total = FMath::Max(0.5f, Duration);
		Msg.Life = Msg.Total;
		M->Messages.Add(Msg);
		if (M->Messages.Num() > 5) M->Messages.RemoveAt(0);
	}
}

void UGameMessages::SetObjective(const FString& Text)
{
	if (Text == Objective) return;
	Objective = Text;
	ObjectiveAge = 0.f;
}

void UGameMessages::ShowBanner(const FString& Title, const FString& Sub, float Duration)
{
	BannerTitle = Title;
	BannerSub = Sub;
	BannerTotal = FMath::Max(1.f, Duration);
	BannerLife = BannerTotal;
}

void UGameMessages::Advance(float DeltaSeconds)
{
	for (int32 i = Messages.Num() - 1; i >= 0; --i)
	{
		Messages[i].Life -= DeltaSeconds;
		if (Messages[i].Life <= 0.f) Messages.RemoveAt(i);
	}
	ObjectiveAge += DeltaSeconds;
	BannerLife = FMath::Max(0.f, BannerLife - DeltaSeconds);
	Flash = FMath::Max(0.f, Flash - DeltaSeconds * 2.5f);
}
