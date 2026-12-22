#include "GameRun.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"

UGameRun* UGameRun::Get(const UObject* WorldContext)
{
	UGameInstance* GI = WorldContext ? UGameplayStatics::GetGameInstance(WorldContext) : nullptr;
	return GI ? GI->GetSubsystem<UGameRun>() : nullptr;
}

void UGameRun::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	StartNewRun();
}

void UGameRun::StartNewRun()
{
	Lives = MaxLives;
	Deaths = 0;
	Kills = 0;
	RunStart = FPlatformTime::Seconds();
	FinishTime = -1.0;
}

void UGameRun::RestartChapter()
{
	Lives = MaxLives;
	FinishTime = -1.0;
}

void UGameRun::MarkVictory()
{
	if (FinishTime < 0.0) FinishTime = FPlatformTime::Seconds();
}

float UGameRun::GetElapsed() const
{
	const double End = FinishTime >= 0.0 ? FinishTime : FPlatformTime::Seconds();
	return float(End - RunStart);
}

FString UGameRun::FormatTime(float Seconds)
{
	const int32 S = FMath::Max(0, FMath::FloorToInt(Seconds));
	return FString::Printf(TEXT("%02d:%02d"), S / 60, S % 60);
}
