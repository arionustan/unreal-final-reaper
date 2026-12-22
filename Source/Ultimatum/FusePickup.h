// HW3: a collectible item. Walk into it to pick it up.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FusePickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API AFusePickup : public AActor
{
	GENERATED_BODY()

public:
	AFusePickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Name of the item that goes into the inventory. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FName ItemName = TEXT("Fuse");

	/** Message shown when picked up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FString PickupMessage = TEXT("Picked up: Fuse");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FLinearColor ItemColor = FLinearColor(1.f, 0.8f, 0.05f, 1.f);

	/** Spin speed in degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	float SpinSpeed = 90.f;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Glow;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Trigger;

private:
	float Time = 0.f;
};
