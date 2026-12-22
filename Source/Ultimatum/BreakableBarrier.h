// Деревянный барьер: перекрывает путь, его нужно разрубить косой. Доски разлетаются по физике.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BreakableBarrier.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API ABreakableBarrier : public AActor
{
	GENERATED_BODY()
public:
	ABreakableBarrier();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier") float MaxHealth = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier", meta = (ClampMin = "100")) float Width = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier", meta = (ClampMin = "100")) float Height = 260.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier") FLinearColor WoodColor = FLinearColor(0.32f, 0.18f, 0.08f);
	UPROPERTY(BlueprintReadOnly, Category = "Barrier") bool bBroken = false;

protected:
	virtual void BeginPlay() override;
	void Build();
	void Break(const FVector& From);

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components") TArray<TObjectPtr<UStaticMeshComponent>> Planks;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UTextRenderComponent> Hint;

private:
	float Health = 60.f;
	float ShakeLeft = 0.f;
	float BrokenAge = 0.f;
	TArray<FVector> BaseLocations;
};
