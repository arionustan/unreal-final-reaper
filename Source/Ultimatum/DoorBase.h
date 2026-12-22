// HW2: elevator-style sliding door with a green/red status light.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Activatable.h"
#include "DoorBase.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API ADoorBase : public AActor, public IActivatable
{
	GENERATED_BODY()

public:
	ADoorBase();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Power from a generator unlocks the door. */
	virtual void SetPowered_Implementation(bool bPowered) override;

	/** Green = can open. Red = locked, does not open when the player comes close. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	bool bOpenable = true;

	/** Width of the opening (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "100"))
	float DoorWidth = 240.f;

	/** Height of the opening (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "100"))
	float DoorHeight = 300.f;

	/** Seconds the door needs to fully open. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "0.1"))
	float OpenTime = 0.8f;

	/** How far from the door the player triggers it (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "50"))
	float DetectDistance = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	FLinearColor DoorColor = FLinearColor(0.55f, 0.58f, 0.65f, 1.f);

	/** Lock or unlock the door (buttons call this). */
	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetOpenable(bool bNewOpenable);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void OnTriggerEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);

	void UpdateLight();
	void ApplyOpening();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PostL;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PostR;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Top;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PanelL;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PanelR;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LightFront;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LightBack;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> StatusLight;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Trigger;

private:
	int32 PlayersNear = 0;
	float Alpha = 0.f;   // 0 closed, 1 open
};
