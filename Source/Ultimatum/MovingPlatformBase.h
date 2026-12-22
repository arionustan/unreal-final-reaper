// HW2: reusable moving platform. Starts moving when the player steps on it.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MovingPlatformBase.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API AMovingPlatformBase : public AActor
{
	GENERATED_BODY()

public:
	AMovingPlatformBase();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Where the platform ends up, relative to its start (cm). You can drag the diamond in the viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform", meta = (MakeEditWidget = true))
	FVector MoveOffset = FVector(0.f, 0.f, 400.f);

	/** Speed in cm per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform", meta = (ClampMin = "10"))
	float Speed = 200.f;

	/** Size of the platform (X, Y, thickness Z) in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform")
	FVector PlatformSize = FVector(300.f, 300.f, 40.f);

	/** Platform color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform")
	FLinearColor PlatformColor = FLinearColor(0.1f, 0.5f, 0.9f, 1.f);

	/** Go back to the start after the player leaves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform")
	bool bReturnWhenEmpty = true;

	/** Seconds to wait (empty platform) before going back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform", meta = (ClampMin = "0", EditCondition = "bReturnWhenEmpty"))
	float ReturnDelay = 2.f;

	/** Ease in and out (smooth start and stop). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Platform")
	bool bSmooth = true;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void OnTriggerEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);

	void ApplyPosition();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	/** This part moves. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Mover;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Trigger;

	/** Ghost showing the end point. Only visible in the editor. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TargetGhost;

private:
	int32 PlayersOn = 0;
	float Alpha = 0.f;       // 0 = start, 1 = target
	float EmptyTime = 0.f;
};
