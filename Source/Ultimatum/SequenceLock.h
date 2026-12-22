// Midterm: multi-step puzzle. Step on the plates in the order shown by the clue lamps.
// The clue lamps stay dark until the lock gets power (from the generator).
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Activatable.h"
#include "SequenceLock.generated.h"

class APuzzlePlate;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API ASequenceLock : public AActor, public IActivatable
{
	GENERATED_BODY()
public:
	ASequenceLock();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void SetPowered_Implementation(bool bPowered) override;

	/** Plates in the correct order (max 4). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Puzzle")
	TArray<TObjectPtr<APuzzlePlate>> CorrectOrder;

	/** Plates that belong to this puzzle (all of them, used to reset). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Puzzle")
	TArray<TObjectPtr<APuzzlePlate>> AllPlates;

	/** What opens when solved (anything with the Activatable interface, e.g. a door). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Puzzle")
	TArray<TObjectPtr<AActor>> Targets;

	/** If on, the puzzle works only after it gets power. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	bool bNeedsPower = true;

	/** Called by a plate when the player steps on it. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void PlateStepped(APuzzlePlate* Plate);

	UPROPERTY(BlueprintReadOnly, Category = "Puzzle") bool bPowered = false;
	UPROPERTY(BlueprintReadOnly, Category = "Puzzle") bool bSolved = false;
	UPROPERTY(BlueprintReadOnly, Category = "Puzzle") int32 Step = 0;

protected:
	void ShowClue(bool bShow);
	void ResetPlates();

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Board;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Lamp0;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Lamp1;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Lamp2;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Lamp3;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UTextRenderComponent> Title;

private:
	TArray<UStaticMeshComponent*> Lamps() const { return { Lamp0, Lamp1, Lamp2, Lamp3 }; }
	FTimerHandle ResetTimer;
};
