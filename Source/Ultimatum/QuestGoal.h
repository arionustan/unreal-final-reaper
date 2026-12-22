// Midterm: quest start/end. Shows the objective at the start, gives the player the Dash ability,
// and finishes the quest when the player reaches the secret chamber.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuestGoal.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class ULTIMATUM_API AQuestGoal : public AActor
{
	GENERATED_BODY()
public:
	AQuestGoal();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FString Objective = TEXT("QUEST: find the hidden secret chamber.   Q = Dash");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	bool bGiveDash = true;

	UPROPERTY(BlueprintReadOnly, Category = "Quest") bool bCompleted = false;

protected:
	virtual void BeginPlay() override;
	void GiveDash();
	UFUNCTION()
	void OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Pedestal;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Relic;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UBoxComponent> Trigger;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UTextRenderComponent> Label;
private:
	FTimerHandle DashTimer;
};
