// Midterm: pit / trap volume. Falling in sends the player back to a checkpoint.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FallZone.generated.h"

class UBoxComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API AFallZone : public AActor
{
	GENERATED_BODY()
public:
	AFallZone();
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Size of the zone (half size, cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fall Zone") FVector Extent = FVector(400.f, 500.f, 100.f);
	/** Checkpoint, relative to the zone. Drag the diamond in the viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fall Zone", meta = (MakeEditWidget = true))
	FVector RespawnOffset = FVector(-600.f, 0.f, 500.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fall Zone")
	FString Message = TEXT("You fell! Back to the checkpoint. Try Jump + Q (Dash).");

protected:
	virtual void BeginPlay() override;
	UFUNCTION()
	void OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UBoxComponent> Box;
};
