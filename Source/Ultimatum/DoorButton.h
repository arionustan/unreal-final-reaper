// HW2: a button that unlocks (or toggles) a chosen door. Separate actor from the door.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DoorButton.generated.h"

class ADoorBase;
class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API ADoorButton : public AActor
{
	GENERATED_BODY()

public:
	ADoorButton();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** The door this button controls. Pick it in the Details panel (eyedropper works). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Button")
	TObjectPtr<ADoorBase> TargetDoor;

	/** If on, every press switches the door between locked and unlocked. If off, a press only unlocks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button")
	bool bToggle = false;

	/** How close the player must be to press (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button", meta = (ClampMin = "50"))
	float PressDistance = 180.f;

	UFUNCTION(BlueprintCallable, Category = "Button")
	void Press();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void OnTriggerEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);

	void RefreshVisuals();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Base;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Pad;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> PadLight;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Trigger;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> Prompt;

private:
	bool bBound = false;
	bool bPlayerNear = false;
};
