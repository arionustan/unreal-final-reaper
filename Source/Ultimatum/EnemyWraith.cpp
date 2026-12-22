#include "EnemyWraith.h"
#include "GameRun.h"
#include "GameMessages.h"
#include "HeroCharacter.h"
#include "ReaperFX.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AEnemyWraith::AEnemyWraith()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("ScytheTarget"));
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
	// Враги не должны нажимать плиты, подбирать батарейку и т.д., поэтому без overlap-событий.
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);
	GetMesh()->SetGenerateOverlapEvents(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	GetCharacterMovement()->bRunPhysicsWithNoController = true;

	Aura = CreateDefaultSubobject<UPointLightComponent>(TEXT("Aura"));
	Aura->SetupAttachment(RootComponent);
	Aura->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Aura->SetAttenuationRadius(380.f);
	Aura->SetIntensity(3000.f);
	Aura->SetCastShadows(false);
}

void AEnemyWraith::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
	Aura->SetLightColor(GlowColor);
	PlayAnim(IdleAnim, true);
	Clock = FMath::FRand() * 10.f;
}

float AEnemyWraith::TimeSinceHit() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() - LastHit : 100.f;
}

void AEnemyWraith::PlayAnim(UAnimSequenceBase* Anim, bool bLoop)
{
	if (!Anim || (Anim == CurrentAnim && bLoop)) return;
	CurrentAnim = Anim;
	GetMesh()->PlayAnimation(Anim, bLoop);
}

void AEnemyWraith::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	if (bDead) return;

	// Аура мерцает, как у призрака.
	Aura->SetIntensity(2600.f + 900.f * FMath::Sin(Clock * 5.f) + (TimeSinceHit() < 0.15f ? 25000.f : 0.f));

	if (StunLeft > 0.f) { StunLeft -= DeltaSeconds; return; }
	if (bAttacking) return;

	AHeroCharacter* Player = Cast<AHeroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->bIsDead)
	{
		bAggro = false;
		PlayAnim(IdleAnim, true);
		return;
	}
	FVector To = Player->GetActorLocation() - GetActorLocation();
	const float Dist = To.Size2D();
	To.Z = 0.f;

	if (!bAggro && Dist < AggroRadius && FMath::Abs(Player->GetActorLocation().Z - GetActorLocation().Z) < 350.f)
	{
		bAggro = true;
		ReaperFX::PlayAt(this, TEXT("SW_EnemyGrowl"), GetActorLocation(), 1.f, FMath::FRandRange(0.85f, 1.1f));
	}
	if (!bAggro)
	{
		PlayAnim(IdleAnim, true);
		return;
	}
	if (Dist > AggroRadius * 1.6f) { bAggro = false; return; }

	GrowlTimer -= DeltaSeconds;
	if (GrowlTimer <= 0.f)
	{
		GrowlTimer = FMath::FRandRange(4.f, 7.f);
		ReaperFX::PlayAt(this, TEXT("SW_EnemyGrowl"), GetActorLocation(), 0.6f, FMath::FRandRange(0.8f, 1.2f));
	}

	if (Dist > AttackRange * 0.85f)
	{
		AddMovementInput(To.GetSafeNormal(), 1.f);
		PlayAnim(WalkAnim, true);
	}
	else
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), To.Rotation(), DeltaSeconds, 10.f));
		PlayAnim(IdleAnim, true);
		if (Clock - LastAttack > AttackCooldown) StartAttack();
	}
}

void AEnemyWraith::StartAttack()
{
	bAttacking = true;
	LastAttack = Clock;
	CurrentAnim = nullptr;
	PlayAnim(AttackAnim, false);
	ReaperFX::PlayAt(this, TEXT("SW_EnemyAttack"), GetActorLocation(), 0.9f, FMath::FRandRange(0.9f, 1.1f));
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AEnemyWraith::DealDamage, AttackHitDelay, false);
	const float Len = AttackAnim ? AttackAnim->GetPlayLength() : 1.f;
	GetWorldTimerManager().SetTimer(AttackEndTimer, this, &AEnemyWraith::FinishAttack, FMath::Max(Len, AttackHitDelay + 0.2f), false);
}

void AEnemyWraith::DealDamage()
{
	if (bDead) return;
	AHeroCharacter* Player = Cast<AHeroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player) return;
	const FVector To = Player->GetActorLocation() - GetActorLocation();
	const bool bInFront = FVector::DotProduct(GetActorForwardVector(), To.GetSafeNormal2D()) > 0.3f;
	if (To.Size2D() < AttackRange * 1.35f && bInFront)
	{
		UGameplayStatics::ApplyDamage(Player, Damage, GetController(), this, UDamageType::StaticClass());
		Player->LaunchCharacter(To.GetSafeNormal2D() * 500.f + FVector(0, 0, 200.f), true, true);
	}
}

void AEnemyWraith::FinishAttack()
{
	bAttacking = false;
	CurrentAnim = nullptr;
}

float AEnemyWraith::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.f) return 0.f;
	Health = FMath::Max(0.f, Health - DamageAmount);
	LastHit = GetWorld()->GetTimeSeconds();
	bAggro = true;

	const FVector Away = DamageCauser ? (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
	ReaperFX::PlayAt(this, TEXT("SW_Hit"), GetActorLocation(), 1.f, FMath::FRandRange(0.9f, 1.15f));
	ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 40), GlowColor * 4.f, 18, 500.f, 0.5f, 0.045f, -400.f, 15000.f);

	if (Health <= 0.f)
	{
		bDead = true;
		bAttacking = false;
		if (UGameRun* Run = UGameRun::Get(this)) Run->Kills++;
		GetWorldTimerManager().ClearTimer(AttackTimer);
		GetWorldTimerManager().ClearTimer(AttackEndTimer);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		CurrentAnim = nullptr;
		PlayAnim(DeathAnim, false);
		ReaperFX::PlayAt(this, TEXT("SW_EnemyDeath"), GetActorLocation());
		UGameMessages::Post(this, 2.f, FColor(200, 140, 255), TEXT("Призрак повержен"));
		const float Len = DeathAnim ? DeathAnim->GetPlayLength() : 1.f;
		GetWorldTimerManager().SetTimer(VanishTimer, this, &AEnemyWraith::Vanish, FMath::Clamp(Len, 0.8f, 3.f), false);
		return DamageAmount;
	}

	// Отброс и короткое оглушение.
	LaunchCharacter(Away * 650.f + FVector(0, 0, 180.f), true, true);
	StunLeft = 0.45f;
	if (!bAttacking)
	{
		CurrentAnim = nullptr;
		PlayAnim(HitAnim, false);
	}
	return DamageAmount;
}

void AEnemyWraith::Vanish()
{
	// Душа улетает вверх, тело исчезает.
	ReaperFX::Burst(GetWorld(), GetActorLocation(), GlowColor * 5.f, 40, 300.f, 1.4f, 0.06f, 500.f, 40000.f);
	ReaperFX::PlayAt(this, TEXT("SW_Soul"), GetActorLocation());
	Destroy();
}
