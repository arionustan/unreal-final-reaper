// Final: портал в конце главы. Пока условие не выполнено (найти реликвию или убить всех врагов),
// он запечатан и светится красным. Когда открыт, он бирюзовый. Игрок входит:
// либо переход на следующую главу (NextLevel), либо экран победы (NextLevel пустой).
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChapterPortal.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class ULTIMATUM_API AChapterPortal : public AActor
{
	GENERATED_BODY()
public:
	AChapterPortal();
	virtual void Tick(float DeltaSeconds) override;

	/** Уровень, на который ведёт портал. Пусто = победа в игре. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal") FString NextLevel;
	/** Открывается, только когда на уровне не осталось живых врагов. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal") bool bRequireEnemiesCleared = false;
	/** Открывается, только когда найдена реликвия (AQuestGoal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal") bool bRequireQuest = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal") FString LockedHint = TEXT("Портал запечатан");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal") FString OpenedObjective = TEXT("Войди в портал");

	UFUNCTION(BlueprintPure, Category = "Portal") bool IsOpen() const { return bOpen; }

protected:
	virtual void BeginPlay() override;
	bool CheckConditions() const;
	void SetOpen(bool bNewOpen);
	void Enter();
	UFUNCTION() void OnEnter(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Frame;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Veil;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Base;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Trigger;

private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FrameMID;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> VeilMID;
	bool bOpen = false;
	bool bUsed = false;
	float Clock = 0.f;
	float FxTimer = 0.f;
	float CheckTimer = 0.f;
	float HintCooldown = 0.f;
	FTimerHandle EnterTimer;
};
