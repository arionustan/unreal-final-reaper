// Ultimatum: осматриваемый предмет.
// Подходишь, появляется [E], нажимаешь, на экране мысль Аримы.
// Каждое нажатие показывает следующую мысль из списка Thoughts.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InspectableActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class ULTIMATUM_API AInspectableActor : public AActor
{
	GENERATED_BODY()

public:
	AInspectableActor();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Зона, в которой можно нажать E */
	UPROPERTY(VisibleAnywhere, Category = "Inspect")
	USphereComponent* Trigger;

	/** Модель предмета (можно поменять в Details или оставить пустой) */
	UPROPERTY(VisibleAnywhere, Category = "Inspect")
	UStaticMeshComponent* Mesh;

	/** Подсказка над предметом */
	UPROPERTY(VisibleAnywhere, Category = "Inspect")
	UTextRenderComponent* Prompt;

	/** Кто думает (например, Арима). Можно оставить пустым */
	UPROPERTY(EditAnywhere, Category = "Inspect")
	FText Speaker;

	/** Мысли Аримы. Показываются по очереди при каждом нажатии E */
	UPROPERTY(EditAnywhere, Category = "Inspect", meta = (MultiLine = true))
	TArray<FText> Thoughts;

	/** Сколько секунд мысль висит на экране */
	UPROPERTY(EditAnywhere, Category = "Inspect", meta = (ClampMin = "0.5"))
	float ThoughtDuration = 5.0f;

	/** Радиус зоны осмотра в сантиметрах */
	UPROPERTY(EditAnywhere, Category = "Inspect", meta = (ClampMin = "50"))
	float Radius = 200.0f;

	/** Высота подсказки [E] над предметом */
	UPROPERTY(EditAnywhere, Category = "Inspect")
	float PromptHeight = 80.0f;

private:
	UFUNCTION()
	void OnEnter(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnExit(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	void Inspect();
	bool IsPlayer(const AActor* Actor) const;

	bool bPlayerInside = false;
	int32 NextThought = 0;
};
