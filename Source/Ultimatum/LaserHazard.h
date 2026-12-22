// HW3: laser barrier. Sends the player back when touched. Can be switched off by power.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Activatable.h"
#include "LaserHazard.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API ALaserHazard : public AActor, public IActivatable
{
	GENERATED_BODY()

public:
	ALaserHazard();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void SetPowered_Implementation(bool bPowered) override;

	/** Width of the barrier (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laser", meta = (ClampMin = "100"))
	float Width = 700.f;

	/** Height of the barrier (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laser", meta = (ClampMin = "100"))
	float Height = 300.f;

	/** Is the laser dangerous right now. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laser")
	bool bLaserOn = true;

	/** If on, power turns the laser OFF (a generator powers the shield). If off, power turns it ON. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laser")
	bool bPowerDisablesLaser = true;

	/** Where the player is sent after touching the laser (relative to the laser). Drag the diamond in the viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laser", meta = (MakeEditWidget = true))
	FVector RespawnOffset = FVector(-500.f, 0.f, 20.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laser")
	FLinearColor BeamColor = FLinearColor(1.f, 0.05f, 0.05f, 1.f);

	UFUNCTION(BlueprintCallable, Category = "Laser")
	void SetLaserOn(bool bOn);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnHitBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	void UpdateVisuals();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PillarL;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PillarR;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Beam1;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Beam2;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Beam3;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> BeamLight;
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> HitBox;
};
