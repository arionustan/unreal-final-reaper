#include "EnemyAIController.h"
#include "EnemyBase.h"
#include "HeroCharacter.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

const FName AEnemyAIController::KeyTarget(TEXT("TargetActor"));
const FName AEnemyAIController::KeyHome(TEXT("HomeLocation"));
const FName AEnemyAIController::KeyMoveLocation(TEXT("MoveLocation"));
const FName AEnemyAIController::KeyDistance(TEXT("DistanceToTarget"));

AEnemyAIController::AEnemyAIController()
{
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1800.f;
	SightConfig->LoseSightRadius = 2400.f;
	SightConfig->PeripheralVisionAngleDegrees = 70.f;
	SightConfig->SetMaxAge(6.f);
	// У игрока нет команды, поэтому разрешаем видеть всех (враги, нейтралы, свои).
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	Perception->ConfigureSense(*SightConfig);
	Perception->SetDominantSense(SightConfig->GetSenseImplementation());
	SetPerceptionComponent(*Perception);
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Perception->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AEnemyAIController::OnTargetPerceptionUpdated);

	AEnemyBase* E = Cast<AEnemyBase>(InPawn);
	if (!E) return;

	// Радиус и угол зрения берём из конкретного врага (у заклинателя зрение дальше).
	SightConfig->SightRadius = E->SightRadius;
	SightConfig->LoseSightRadius = E->LoseSightRadius;
	SightConfig->PeripheralVisionAngleDegrees = E->SightHalfAngle;
	Perception->ConfigureSense(*SightConfig);

	if (E->BehaviorTree)
	{
		RunBehaviorTree(E->BehaviorTree);   // создаёт Blackboard из BB_Enemy и запускает дерево
		if (UBlackboardComponent* BB = GetBlackboardComponent())
		{
			BB->SetValueAsVector(KeyHome, E->GetActorLocation());
			BB->SetValueAsVector(KeyMoveLocation, E->GetActorLocation());
		}
	}
}

void AEnemyAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	AHeroCharacter* Hero = Cast<AHeroCharacter>(Actor);
	AEnemyBase* E = Cast<AEnemyBase>(GetPawn());
	if (!Hero || !E || E->IsDead() || Hero->bIsDead) return;
	if (Stimulus.WasSuccessfullySensed())
	{
		SetTarget(Hero);
	}
	// Если игрок пропал из виду, цель не сбрасываем сразу: сервис дерева забудет её через ForgetTime.
}

void AEnemyAIController::SetTarget(AActor* NewTarget)
{
	AEnemyBase* E = Cast<AEnemyBase>(GetPawn());
	if (!NewTarget || !E || E->IsDead()) return;
	MarkTargetSeen();
	if (UBlackboardComponent* BB = GetBlackboardComponent()) BB->SetValueAsObject(KeyTarget, NewTarget);
	E->SetCombatTarget(NewTarget);
}

void AEnemyAIController::ClearTarget()
{
	if (UBlackboardComponent* BB = GetBlackboardComponent()) BB->ClearValue(KeyTarget);
	if (AEnemyBase* E = Cast<AEnemyBase>(GetPawn())) E->SetCombatTarget(nullptr);
}

AActor* AEnemyAIController::GetTarget() const
{
	const UBlackboardComponent* BB = GetBlackboardComponent();
	return BB ? Cast<AActor>(BB->GetValueAsObject(KeyTarget)) : nullptr;
}

void AEnemyAIController::MarkTargetSeen()
{
	LastSeenTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

float AEnemyAIController::TimeSinceTargetSeen() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() - LastSeenTime : 0.f;
}

void AEnemyAIController::OnPawnDied()
{
	// Мёртвый враг ничего не решает: дерево остановлено, восприятие выключено.
	if (BrainComponent) BrainComponent->StopLogic(TEXT("Dead"));
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);
	if (UBlackboardComponent* BB = GetBlackboardComponent()) BB->ClearValue(KeyTarget);
	Perception->OnTargetPerceptionUpdated.RemoveAll(this);
	Perception->Deactivate();
}
