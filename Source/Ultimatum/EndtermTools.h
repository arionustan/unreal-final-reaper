// Endterm: помощники для редактора (вызываются из Python), чтобы настроить ассеты ИИ.
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EndtermTools.generated.h"

class UBlackboardData;
class UBehaviorTree;

UCLASS()
class ULTIMATUM_API UEndtermTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Добавляет в Blackboard ключи врага: TargetActor, HomeLocation, MoveLocation, DistanceToTarget. */
	UFUNCTION(BlueprintCallable, Category = "Endterm") static int32 SetupEnemyBlackboard(UBlackboardData* BB);
	/** Привязывает Blackboard к дереву поведения. */
	UFUNCTION(BlueprintCallable, Category = "Endterm") static bool AssignBlackboard(UBehaviorTree* BT, UBlackboardData* BB);
	/** Описание дерева (для проверки из Python). */
	UFUNCTION(BlueprintCallable, Category = "Endterm") static FString DescribeTree(UBehaviorTree* BT);
};
