// Общие эффекты: звуки по имени и вспышки искр (AVfxBurst). Ассеты звуков лежат в /Game/Reaper/Audio.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReaperFX.generated.h"

class USoundBase;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

namespace ReaperFX
{
	ULTIMATUM_API USoundBase* Sound(const TCHAR* Name);
	/** Звук в точке мира (с затуханием по расстоянию). */
	ULTIMATUM_API void PlayAt(const UObject* Ctx, const TCHAR* Name, const FVector& Location, float Volume = 1.f, float Pitch = 1.f);
	/** Звук без позиции (интерфейс, победа). */
	ULTIMATUM_API void Play2D(const UObject* Ctx, const TCHAR* Name, float Volume = 1.f, float Pitch = 1.f);
	/** Вспышка светящихся частиц. Gravity < 0 тянет вниз, > 0 поднимает вверх (души). */
	ULTIMATUM_API void Burst(UWorld* World, const FVector& Location, const FLinearColor& Color, int32 Count = 16,
		float Speed = 500.f, float Life = 0.6f, float Size = 0.06f, float Gravity = -980.f, float LightIntensity = 20000.f);
	ULTIMATUM_API UMaterialInterface* GlowMaterial();
}

/** Короткоживущий актёр: светящиеся шарики разлетаются, уменьшаются и гаснут. */
UCLASS(NotBlueprintable)
class ULTIMATUM_API AVfxBurst : public AActor
{
	GENERATED_BODY()
public:
	AVfxBurst();
	void Init(const FLinearColor& Color, int32 Count, float Speed, float InLife, float InSize, float InGravity, float LightIntensity);
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Particles;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Flash;

private:
	TArray<FVector> Pos;
	TArray<FVector> Vel;
	TArray<float> Scale;
	float Life = 0.6f;
	float Age = 0.f;
	float Size = 0.06f;
	float Gravity = -980.f;
	float LightStart = 0.f;
};
