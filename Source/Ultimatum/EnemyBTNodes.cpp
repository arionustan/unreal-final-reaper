#include "EnemyBTNodes.h"
#include "EnemyAIController.h"
#include "EnemyBase.h"
#include "HeroCharacter.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"
#include "AI/NavigationSystemBase.h"
#include "NavigationSystem.h"

namespace
{
	void Resolve(UBehaviorTreeComponent& OwnerComp, AEnemyAIController*& C, AEnemyBase*& E)
	{
		C = Cast<AEnemyAIController>(OwnerComp.GetAIOwner());
		E = C ? Cast<AEnemyBase>(C->GetPawn()) : nullptr;
	}
}

// ------------------------------------------------------------ Service: цель

UBTService_EnemyUpdate::UBTService_EnemyUpdate()
{
	NodeName = TEXT("Enemy: Update Target");
	Interval = 0.25f;
	RandomDeviation = 0.05f;
	bNotifyTick = true;
}

void UBTService_EnemyUpdate::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	AEnemyAIController* C; AEnemyBase* E;
	Resolve(OwnerComp, C, E);
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!C || !E || !BB || E->IsDead()) return;

	AHeroCharacter* Hero = Cast<AHeroCharacter>(BB->GetValueAsObject(AEnemyAIController::KeyTarget));
	if (Hero)
	{
		// Игрок умер: враги перестают атаковать и возвращаются к патрулю.
		if (Hero->bIsDead) { C->ClearTarget(); return; }
		const float Dist = FVector::Dist(Hero->GetActorLocation(), E->GetActorLocation());
		if (C->LineOfSightTo(Hero)) C->MarkTargetSeen();
		if (Dist > E->LoseSightRadius || C->TimeSinceTargetSeen() > E->ForgetTime) { C->ClearTarget(); return; }
		BB->SetValueAsFloat(AEnemyAIController::KeyDistance, Dist);
		// Тактика гуля: прыжок на игрока со средней дистанции.
		E->TryLunge(Hero);
		return;
	}

	// Цели нет: игрок слишком близко "слышен" даже со спины.
	AHeroCharacter* Player = Cast<AHeroCharacter>(UGameplayStatics::GetPlayerPawn(E, 0));
	if (Player && !Player->bIsDead)
	{
		const FVector D = Player->GetActorLocation() - E->GetActorLocation();
		if (D.Size2D() < E->HearingRadius && FMath::Abs(D.Z) < 300.f) C->SetTarget(Player);
	}
}

// ------------------------------------------------------------ Task: атака

UBTTask_EnemyAttack::UBTTask_EnemyAttack()
{
	NodeName = TEXT("Enemy: Attack Target");
	bNotifyTick = true;
	bCreateNodeInstance = true;
}

EBTNodeResult::Type UBTTask_EnemyAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	bStarted = false;
	Waited = 0.f;
	return Step(OwnerComp, NodeMemory, 0.f);
}

void UBTTask_EnemyAttack::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	const EBTNodeResult::Type R = Step(OwnerComp, NodeMemory, DeltaSeconds);
	if (R != EBTNodeResult::InProgress) FinishLatentTask(OwnerComp, R);
}

EBTNodeResult::Type UBTTask_EnemyAttack::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// Начатый удар доигрывается сам (таймеры у врага), дерево просто идёт дальше.
	return EBTNodeResult::Aborted;
}

EBTNodeResult::Type UBTTask_EnemyAttack::Step(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AEnemyAIController* C; AEnemyBase* E;
	Resolve(OwnerComp, C, E);
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	AActor* Target = BB ? Cast<AActor>(BB->GetValueAsObject(AEnemyAIController::KeyTarget)) : nullptr;
	if (!E || E->IsDead()) return EBTNodeResult::Failed;

	if (bStarted)
	{
		// Ждём, пока враг закончит удар (или его собьют).
		return E->GetEnemyState() == EEnemyState::Attack ? EBTNodeResult::InProgress : EBTNodeResult::Succeeded;
	}
	if (!Target) return EBTNodeResult::Failed;

	const float Dist = FVector::Dist2D(Target->GetActorLocation(), E->GetActorLocation());
	if (Dist > E->GetEngageDistance() * 1.25f) return EBTNodeResult::Failed;   // убежал: дерево снова догонит

	E->FaceTowards(Target->GetActorLocation(), DeltaSeconds, 8.f);
	if (E->BeginAttack(Target))
	{
		bStarted = true;
		return EBTNodeResult::InProgress;
	}
	if (E->GetEnemyState() == EEnemyState::Attack) return EBTNodeResult::InProgress; // идёт прыжок
	Waited += DeltaSeconds;
	return Waited > MaxWaitTime ? EBTNodeResult::Failed : EBTNodeResult::InProgress;
}

// ------------------------------------------------------------ Task: патруль

UBTTask_FindPatrolPoint::UBTTask_FindPatrolPoint()
{
	NodeName = TEXT("Enemy: Find Patrol Point");
}

EBTNodeResult::Type UBTTask_FindPatrolPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AEnemyAIController* C; AEnemyBase* E;
	Resolve(OwnerComp, C, E);
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!E || !BB) return EBTNodeResult::Failed;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(E->GetWorld());
	if (!Nav) return EBTNodeResult::Failed;

	const FVector Home = BB->GetValueAsVector(AEnemyAIController::KeyHome);
	FNavLocation Out;
	if (Nav->GetRandomReachablePointInRadius(Home, E->PatrolRadius, Out))
	{
		BB->SetValueAsVector(AEnemyAIController::KeyMoveLocation, Out.Location);
		return EBTNodeResult::Succeeded;
	}
	return EBTNodeResult::Failed;
}

// ------------------------------------------------------------ Task: позиция стрелка

UBTTask_FindCombatPosition::UBTTask_FindCombatPosition()
{
	NodeName = TEXT("Enemy: Find Combat Position");
}

EBTNodeResult::Type UBTTask_FindCombatPosition::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AEnemyAIController* C; AEnemyBase* E;
	Resolve(OwnerComp, C, E);
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	AActor* Target = BB ? Cast<AActor>(BB->GetValueAsObject(AEnemyAIController::KeyTarget)) : nullptr;
	if (!E || !Target) return EBTNodeResult::Failed;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(E->GetWorld());
	if (!Nav) return EBTNodeResult::Failed;

	const FVector T = Target->GetActorLocation();
	const FVector S = E->GetActorLocation();
	FVector Away = S - T; Away.Z = 0.f;
	const float Dist = Away.Size();
	Away = Away.GetSafeNormal();
	if (Away.IsNearlyZero()) Away = -E->GetActorForwardVector();

	FVector Want;
	if (Dist < E->MinDistance)
	{
		// Игрок слишком близко: отступить по диагонали.
		Want = T + Away.RotateAngleAxis(FMath::FRandRange(-35.f, 35.f), FVector::UpVector) * E->PreferredDistance;
	}
	else if (Dist > E->PreferredDistance + 250.f)
	{
		// Слишком далеко: подойти на рабочую дистанцию.
		Want = T + Away * E->PreferredDistance;
	}
	else
	{
		// На нужной дистанции: обойти игрока сбоку, чтобы в него было сложнее попасть.
		const float Side = FMath::RandBool() ? 1.f : -1.f;
		Want = T + Away.RotateAngleAxis(Side * FMath::FRandRange(30.f, 55.f), FVector::UpVector) * Dist;
	}

	FNavLocation Out;
	if (!Nav->ProjectPointToNavigation(Want, Out, FVector(300.f, 300.f, 300.f))
		&& !Nav->GetRandomReachablePointInRadius(S, 400.f, Out))
	{
		return EBTNodeResult::Failed;
	}
	BB->SetValueAsVector(AEnemyAIController::KeyMoveLocation, Out.Location);
	return EBTNodeResult::Succeeded;
}
