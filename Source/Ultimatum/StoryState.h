// Ultimatum: память о выборах игрока (флаги) на время игры.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StoryState.generated.h"

UCLASS()
class ULTIMATUM_API UStoryState : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UStoryState* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Story")
	void SetFlag(FName Flag);

	UFUNCTION(BlueprintPure, Category = "Story")
	bool HasFlag(FName Flag) const;

private:
	TSet<FName> Flags;
};
