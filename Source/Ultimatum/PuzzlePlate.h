// Midterm: floor plate for the sequence puzzle. Step on it to send its "press" to the SequenceLock.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzlePlate.generated.h"

class ASequenceLock;
class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API APuzzlePlate : public AActor
{
	GENERATED_BODY()
public:
	APuzzlePlate();
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Color of the plate. The clue lamps of the lock use the same colors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plate")
	FLinearColor PlateColor = FLinearColor(0.1f, 0.3f, 1.f, 1.f);

	/** Letter painted next to the plate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plate")
	FString Symbol = TEXT("A");

	/** The lock that checks the order. Pick it in Details. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Plate")
	TObjectPtr<ASequenceLock> Lock;

	/** 0 = dim, 1 = lit (accepted), 2 = wrong (red). */
	UFUNCTION(BlueprintCallable, Category = "Plate")
	void SetPlateState(int32 NewState);

protected:
	virtual void BeginPlay() override;
	UFUNCTION()
	void OnStep(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Plate;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UBoxComponent> Trigger;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UTextRenderComponent> Label;
};
