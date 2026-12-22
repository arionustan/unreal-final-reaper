// HW3: generator. Needs an item (the fuse) and the player pressing E. Powers a list of other actors.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PowerGenerator.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API APowerGenerator : public AActor
{
	GENERATED_BODY()

public:
	APowerGenerator();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Item needed to start it. Leave empty for no requirement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Generator")
	FName RequiredItem = TEXT("Fuse");

	/** Actors that get power when the generator starts (anything that implements Activatable). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Generator")
	TArray<TObjectPtr<AActor>> Targets;

	/** If on, pressing E again switches the power off and on. If off, it can be started only once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Generator")
	bool bToggle = false;

	/** Distance from which the player can use it (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Generator", meta = (ClampMin = "50"))
	float UseDistance = 220.f;

	UPROPERTY(BlueprintReadOnly, Category = "Generator")
	bool bPowered = false;

	UFUNCTION(BlueprintCallable, Category = "Generator")
	void Use();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void OnTriggerEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);

	void SetPower(bool bOn);
	void RefreshVisuals();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Lamp;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> LampLight;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Trigger;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> Prompt;

private:
	bool bBound = false;
	bool bPlayerNear = false;
	float Time = 0.f;
};
