// Ultimatum: память о выборах игрока.

#include "StoryState.h"

#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

UStoryState* UStoryState::Get(const UObject* WorldContext)
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContext);
	return GI ? GI->GetSubsystem<UStoryState>() : nullptr;
}

void UStoryState::SetFlag(FName Flag)
{
	if (!Flag.IsNone())
	{
		Flags.Add(Flag);
		UE_LOG(LogTemp, Log, TEXT("Story flag set: %s"), *Flag.ToString());
	}
}

bool UStoryState::HasFlag(FName Flag) const
{
	return Flag.IsNone() || Flags.Contains(Flag);
}
