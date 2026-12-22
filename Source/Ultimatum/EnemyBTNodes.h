// Endterm: свои узлы для Behavior Tree врагов.
// BTService_EnemyUpdate  - обновляет цель (забыть, если давно не видел или игрок умер), слух вблизи, прыжок гуля.
// BTTask_EnemyAttack     - атака цели (ближняя или дальняя, решает сам враг), ждёт конца анимации.
// BTTask_FindPatrolPoint - случайная достижимая точка на NavMesh вокруг дома.
// BTTask_FindCombatPosition - для стрелка: точка на нужной дистанции (отступить, подойти или обойти сбоку).
#pragma once
#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "EnemyBTNodes.generated.h"

UCLASS(meta = (DisplayName = "Enemy: Update Target"))
class ULTIMATUM_API UBTService_EnemyUpdate : public UBTService
{
	GENERATED_BODY()
public:
	UBTService_EnemyUpdate();
protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};

UCLASS(meta = (DisplayName = "Enemy: Attack Target"))
class ULTIMATUM_API UBTTask_EnemyAttack : public UBTTaskNode
{
	GENERATED_BODY()
public:
	UBTTask_EnemyAttack();
	/** Сколько секунд ждать кулдаун атаки, прежде чем сдаться. */
	UPROPERTY(EditAnywhere, Category = "Attack") float MaxWaitTime = 3.f;
protected:
	// Узел создаётся отдельно для каждого врага (bCreateNodeInstance), поэтому состояние можно хранить в полях.
	bool bStarted = false;
	float Waited = 0.f;
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	EBTNodeResult::Type Step(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds);
};

UCLASS(meta = (DisplayName = "Enemy: Find Patrol Point"))
class ULTIMATUM_API UBTTask_FindPatrolPoint : public UBTTaskNode
{
	GENERATED_BODY()
public:
	UBTTask_FindPatrolPoint();
protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};

UCLASS(meta = (DisplayName = "Enemy: Find Combat Position"))
class ULTIMATUM_API UBTTask_FindCombatPosition : public UBTTaskNode
{
	GENERATED_BODY()
public:
	UBTTask_FindCombatPosition();
protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
