// Энергетические ворота: закрыты, пока живы все призраки из списка Enemies. Потом гаснут и пропускают.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KillGate.generated.h"

class AEnemyWraith;
class UStaticMeshComponent;
class UBoxComponent;
class UPointLightComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class ULTIMATUM_API AKillGate : public AActor
{
	GENERATED_BODY()
public:
	AKillGate();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Gate") TArray<TObjectPtr<AEnemyWraith>> Enemies;
	/** Кому сказать SetPowered(true), когда ворота откроются (необязательно). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Gate") TArray<TObjectPtr<AActor>> Targets;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gate") float Width = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gate") float Height = 320.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gate") FLinearColor GateColor = FLinearColor(0.6f, 0.15f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gate") FString OpenMessage = TEXT("Все призраки повержены. Путь свободен!");
	UPROPERTY(BlueprintReadOnly, Category = "Gate") bool bOpen = false;

protected:
	virtual void BeginPlay() override;
	int32 CountAlive() const;
	void Open();

	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<USceneComponent> RootScene;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> PostL;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> PostR;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UStaticMeshComponent> Field;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UBoxComponent> Blocker;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(VisibleAnywhere, Category = "Components") TObjectPtr<UTextRenderComponent> Label;

private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FieldMID;
	float Clock = 0.f;
	float OpenAlpha = 0.f;
	int32 LastAlive = -1;
};
