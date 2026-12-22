// Endterm: AI Controller врага. Видит игрока через AI Perception (зрение), записывает цель в Blackboard
// и запускает Behavior Tree, которое указано у врага (у каждого типа врага своё дерево).
#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "EnemyAIController.generated.h"

class UAISenseConfig_Sight;
class UAIPerceptionComponent;

UCLASS()
class ULTIMATUM_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()
public:
	AEnemyAIController();

	// Имена ключей Blackboard (BB_Enemy).
	static const FName KeyTarget;      // Object (Actor): кого атакуем
	static const FName KeyHome;        // Vector: точка, где враг появился
	static const FName KeyMoveLocation;// Vector: куда идти (патруль или позиция для стрельбы)
	static const FName KeyDistance;    // Float: дистанция до цели

	void SetTarget(AActor* NewTarget);
	void ClearTarget();
	AActor* GetTarget() const;
	void MarkTargetSeen();
	float TimeSinceTargetSeen() const;
	void OnPawnDied();

protected:
	virtual void OnPossess(APawn* InPawn) override;

	UFUNCTION() void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, Category = "AI") TObjectPtr<UAIPerceptionComponent> Perception;
	UPROPERTY(VisibleAnywhere, Category = "AI") TObjectPtr<UAISenseConfig_Sight> SightConfig;

private:
	float LastSeenTime = -100.f;
};
