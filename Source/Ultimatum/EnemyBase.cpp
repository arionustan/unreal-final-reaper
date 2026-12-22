#include "EnemyBase.h"
#include "EnemyAIController.h"
#include "GameRun.h"
#include "GameMessages.h"
#include "HeroCharacter.h"
#include "ReaperFX.h"

#include "AIController.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UMaterialInstanceDynamic* MakeGlow(UObject* Outer, UMaterialInterface* Base, const FLinearColor& Color, float Intensity)
	{
		if (!Base) return nullptr;
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Outer);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Intensity"), Intensity);
		return MID;
	}
}

// ============================================================ AEnemyBase

AEnemyBase::AEnemyBase()
{
	PrimaryActorTick.bCanEverTick = true;
	// По этому тегу коса и магия игрока понимают, что сюда можно бить.
	Tags.Add(TEXT("ScytheTarget"));
	Tags.Add(TEXT("Enemy"));

	// Врагом управляет наш AI Controller, он запускает Behavior Tree.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AEnemyAIController::StaticClass();

	GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);
	GetMesh()->SetGenerateOverlapEvents(false);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -92.f), FRotator(0.f, -90.f, 0.f));

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 540.f, 0.f);
	Move->MaxWalkSpeed = WalkSpeed;
	// Враги обходят друг друга, а не толкаются.
	Move->bUseRVOAvoidance = true;
	Move->AvoidanceConsiderationRadius = 250.f;

	// Коллизия удара: сфера перед врагом. Пока враг не бьёт, она выключена.
	AttackHitbox = CreateDefaultSubobject<USphereComponent>(TEXT("AttackHitbox"));
	AttackHitbox->SetupAttachment(RootComponent);
	AttackHitbox->SetRelativeLocation(FVector(95.f, 0.f, 0.f));
	AttackHitbox->InitSphereRadius(80.f);
	AttackHitbox->SetCollisionObjectType(ECC_WorldDynamic);
	AttackHitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	AttackHitbox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	AttackHitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttackHitbox->SetGenerateOverlapEvents(true);
	AttackHitbox->ShapeColor = FColor::Red;

	Aura = CreateDefaultSubobject<UPointLightComponent>(TEXT("Aura"));
	Aura->SetupAttachment(RootComponent);
	Aura->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Aura->SetAttenuationRadius(420.f);
	Aura->SetIntensity(3000.f);
	Aura->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	EyeGlow = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EyeGlow"));
	EyeGlow->SetupAttachment(GetMesh());
	EyeGlow->SetStaticMesh(Sphere.Object);
	EyeGlow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EyeGlow->SetCastShadow(false);
	EyeGlow->SetRelativeScale3D(FVector(0.12f));
}

void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	Clock = FMath::FRand() * 5.f;
	State = EEnemyState::Patrol;
	UpdateMoveSpeed();
	Aura->SetLightColor(GlowColor);

	AttackHitbox->OnComponentBeginOverlap.AddDynamic(this, &AEnemyBase::OnHitboxOverlap);

	// Светящееся "ядро" на голове.
	if (GetMesh()->DoesSocketExist(EyeBone))
	{
		EyeGlow->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, EyeBone);
		EyeGlow->SetRelativeLocation(FVector(0.f, 8.f, 6.f));
	}
	EyeGlow->SetRelativeScale3D(FVector(EyeSize));
	if (UMaterialInstanceDynamic* MID = MakeGlow(this, ReaperFX::GlowMaterial(), GlowColor, 25.f)) EyeGlow->SetMaterial(0, MID);

	// Перекраска тела (у заклинателя тело из светящейся "души").
	if (BodyMaterial)
	{
		UMaterialInstanceDynamic* MID = MakeGlow(this, BodyMaterial, BodyColor, BodyGlow);
		if (MID)
		{
			// Для M_ReaperLit: тёмное тело и светящиеся "прожилки" цвета ауры.
			MID->SetVectorParameterValue(TEXT("BaseColor"), BodyColor);
			MID->SetVectorParameterValue(TEXT("Emissive"), GlowColor * BodyGlow);
		}
		for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i) GetMesh()->SetMaterial(i, MID);
	}
	UpdateLocomotion();
}

float AEnemyBase::GetEngageDistance() const
{
	return AttackRange;
}

void AEnemyBase::UpdateMoveSpeed()
{
	float Speed = (Target.IsValid() ? ChaseSpeed : WalkSpeed);
	if (bEnraged && Target.IsValid()) Speed *= EnrageSpeedMultiplier;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void AEnemyBase::SetCombatTarget(AActor* InTarget)
{
	if (State == EEnemyState::Dead) return;
	const bool bNew = InTarget && Target.Get() != InTarget;
	Target = InTarget;
	if (!IsBusy()) State = InTarget ? EEnemyState::Chase : EEnemyState::Patrol;
	UpdateMoveSpeed();
	if (bNew)
	{
		AggroTime = Clock;
		ReaperFX::PlayAt(this, TEXT("SW_EnemyGrowl"), GetActorLocation(), 1.f, AttackStyle == EEnemyAttackStyle::Ranged ? 1.35f : 0.85f);
	}
}

void AEnemyBase::FaceTowards(const FVector& Point, float DeltaSeconds, float Speed)
{
	FVector To = Point - GetActorLocation();
	To.Z = 0.f;
	if (To.IsNearlyZero()) return;
	const FRotator Want = To.Rotation();
	SetActorRotation(DeltaSeconds <= 0.f ? Want : FMath::RInterpTo(GetActorRotation(), Want, DeltaSeconds, Speed));
}

// ------------------------------------------------------------ Анимации

float AEnemyBase::PlayOneShot(UAnimSequenceBase* Anim, float Rate)
{
	if (!Anim) return 0.f;
	GetMesh()->PlayAnimation(Anim, false);
	GetMesh()->SetPosition(0.f, false);
	GetMesh()->SetPlayRate(Rate);
	CurrentAsset = Anim;
	bOneShot = true;
	OneShotLeft = Anim->GetPlayLength() / FMath::Max(Rate, 0.05f);
	return OneShotLeft;
}

void AEnemyBase::UpdateLocomotion()
{
	if (!LocomotionSpace)
	{
		// Без Blend Space: стойка или ходьба, скорость ходьбы подгоняется под скорость движения.
		const float Speed = GetVelocity().Size2D();
		UAnimSequenceBase* Want = (Speed > 25.f && WalkAnim) ? WalkAnim.Get() : IdleAnim.Get();
		if (!Want) return;
		if (CurrentAsset != Want)
		{
			GetMesh()->PlayAnimation(Want, true);
			CurrentAsset = Want;
		}
		GetMesh()->SetPlayRate(Want == WalkAnim ? FMath::Clamp(Speed / FMath::Max(WalkAnimSpeed, 1.f), 0.5f, 2.2f) : 1.f);
		return;
	}
	if (CurrentAsset != LocomotionSpace)
	{
		GetMesh()->PlayAnimation(LocomotionSpace, true);
		CurrentAsset = LocomotionSpace;
	}
	if (UAnimSingleNodeInstance* SI = GetMesh()->GetSingleNodeInstance())
	{
		const float Speed = GetVelocity().Size2D();
		SI->SetBlendSpacePosition(FVector(FMath::Min(Speed, LocomotionMaxSpeed), 0.f, 0.f));
		SI->SetPlayRate(Speed > LocomotionMaxSpeed ? Speed / LocomotionMaxSpeed : 1.f);
	}
}

void AEnemyBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	if (State == EEnemyState::Dead) return;

	// Аура мерцает, при попадании вспыхивает.
	const float Flash = TimeSinceHit() < 0.15f ? 25000.f : 0.f;
	const float Rage = bEnraged ? 3000.f + 2000.f * FMath::Sin(Clock * 14.f) : 0.f;
	Aura->SetIntensity(2600.f + 900.f * FMath::Sin(Clock * 5.f) + Flash + Rage);

	if (bOneShot)
	{
		OneShotLeft -= DeltaSeconds;
		if (OneShotLeft <= 0.f) bOneShot = false;
	}
	if (!bOneShot) UpdateLocomotion();

	// До момента удара враг доворачивается к цели.
	if (State == EEnemyState::Attack && !bLunging && Target.IsValid() && GetWorldTimerManager().IsTimerActive(AttackHitTimer))
	{
		FaceTowards(Target->GetActorLocation(), DeltaSeconds, 10.f);
	}

	// Ярость: тяжёлый враг ускоряется, когда у него мало здоровья.
	if (!bEnraged && EnrageBelow > 0.f && GetHealthPercent() <= EnrageBelow)
	{
		bEnraged = true;
		UpdateMoveSpeed();
		Aura->SetLightColor(FLinearColor(1.f, 0.1f, 0.05f));
		ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 60), FLinearColor(4.f, 0.3f, 0.1f), 30, 600.f, 0.7f, 0.05f, 300.f, 30000.f);
		ReaperFX::PlayAt(this, TEXT("SW_EnemyGrowl"), GetActorLocation(), 1.4f, 0.65f);
		UGameMessages::Post(this, 2.f, FColor(255, 90, 60), FString::Printf(TEXT("%s в ярости!"), *DisplayName.ToString()));
	}
}

// ------------------------------------------------------------ Атака

bool AEnemyBase::BeginAttack(AActor* InTarget)
{
	if (!InTarget || IsBusy() || !IsCooldownReady()) return false;
	Target = InTarget;
	State = EEnemyState::Attack;
	HitThisAttack.Reset();
	bLunging = false;
	if (AAIController* C = Cast<AAIController>(GetController())) C->StopMovement();

	const float Dist = FVector::Dist2D(InTarget->GetActorLocation(), GetActorLocation());
	bRepelAttack = AttackStyle == EEnemyAttackStyle::Ranged && Dist < MinDistance && RepelAnim;

	UAnimSequenceBase* Anim = nullptr;
	if (bRepelAttack) Anim = RepelAnim;
	else if (AttackAnims.Num() > 0) Anim = AttackAnims[FMath::RandRange(0, AttackAnims.Num() - 1)];

	const float Rate = AttackPlayRate * (bEnraged ? 1.25f : 1.f);
	float Len = PlayOneShot(Anim, Rate);
	if (Len <= 0.f) Len = 1.f;
	const float HitT = FMath::Max(Len * AttackHitFraction, 0.05f);
	GetWorldTimerManager().SetTimer(AttackHitTimer, this, &AEnemyBase::AttackHit, HitT, false);
	GetWorldTimerManager().SetTimer(AttackEndTimer, this, &AEnemyBase::AttackEnd, FMath::Max(Len, HitT + 0.15f), false);

	if (AttackStyle == EEnemyAttackStyle::Ranged && !bRepelAttack)
	{
		// Замах заклинателя: в руке собирается свет.
		ReaperFX::PlayAt(this, TEXT("SW_Cast"), GetActorLocation(), 0.9f, 0.8f);
		ReaperFX::Burst(GetWorld(), GetMuzzleLocation(), GlowColor * 3.f, 14, 120.f, HitT, 0.04f, 200.f, 8000.f);
	}
	else
	{
		ReaperFX::PlayAt(this, TEXT("SW_EnemyAttack"), GetActorLocation(), 0.9f, FMath::FRandRange(0.9f, 1.1f));
	}
	return true;
}

bool AEnemyBase::TryLunge(AActor* InTarget)
{
	if (!bCanLunge || !InTarget || IsBusy() || Clock - LastLungeTime < LungeCooldown) return false;
	const FVector To = InTarget->GetActorLocation() - GetActorLocation();
	const float Dist = To.Size2D();
	if (Dist < LungeMinDistance || Dist > LungeMaxDistance || FMath::Abs(To.Z) > 150.f) return false;

	Target = InTarget;
	State = EEnemyState::Attack;
	LastLungeTime = Clock;
	bLunging = true;
	HitThisAttack.Reset();
	if (AAIController* C = Cast<AAIController>(GetController())) C->StopMovement();
	FaceTowards(InTarget->GetActorLocation(), 0.f);

	UAnimSequenceBase* Anim = LungeAnim ? LungeAnim.Get() : (AttackAnims.Num() > 0 ? AttackAnims[0].Get() : nullptr);
	float Len = PlayOneShot(Anim, 1.15f);
	if (Len <= 0.f) Len = 1.f;

	// Прыжок по дуге: время полёта около 0.85 с, поэтому горизонтальная скорость примерно равна дистанции.
	const FVector Dir = To.GetSafeNormal2D();
	LaunchCharacter(Dir * (Dist - 120.f) * 1.15f + FVector(0.f, 0.f, 420.f), true, true);
	SetHitboxActive(true);
	GetWorldTimerManager().SetTimer(HitboxTimer, this, &AEnemyBase::HitboxOff, 0.95f, false);
	GetWorldTimerManager().SetTimer(AttackEndTimer, this, &AEnemyBase::AttackEnd, FMath::Max(Len, 1.05f), false);
	ReaperFX::PlayAt(this, TEXT("SW_EnemyGrowl"), GetActorLocation(), 1.3f, 0.7f);
	ReaperFX::Burst(GetWorld(), GetActorLocation() - FVector(0, 0, 80), FLinearColor(1.f, 0.4f, 0.3f), 16, 400.f, 0.5f, 0.05f, -800.f, 0.f);
	return true;
}

void AEnemyBase::AttackHit()
{
	if (State != EEnemyState::Attack) return;
	if (bRepelAttack)
	{
		DoRepel();
	}
	else if (AttackStyle == EEnemyAttackStyle::Ranged)
	{
		SpawnVolley();
	}
	else
	{
		// Короткий шаг вперёд и включение коллизии удара на четверть секунды.
		LaunchCharacter(GetActorForwardVector() * 380.f, true, false);
		SetHitboxActive(true);
		GetWorldTimerManager().SetTimer(HitboxTimer, this, &AEnemyBase::HitboxOff, 0.25f, false);
		ReaperFX::PlayAt(this, TEXT("SW_Swing"), GetActorLocation(), 0.8f, 0.7f);
	}
}

void AEnemyBase::AttackEnd()
{
	SetHitboxActive(false);
	bLunging = false;
	bOneShot = false;
	LastAttackTime = Clock;
	if (State == EEnemyState::Attack) State = Target.IsValid() ? EEnemyState::Chase : EEnemyState::Patrol;
}

void AEnemyBase::SetHitboxActive(bool bActive)
{
	if (bActive && State == EEnemyState::Dead) return;
	AttackHitbox->SetCollisionEnabled(bActive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	if (bActive)
	{
		// Если игрок уже стоит внутри сферы, событие входа не придёт, поэтому проверяем вручную.
		TArray<AActor*> Overlaps;
		AttackHitbox->UpdateOverlaps();
		AttackHitbox->GetOverlappingActors(Overlaps, AHeroCharacter::StaticClass());
		for (AActor* A : Overlaps) DamageVictim(A, bLunging ? AttackDamage * 1.3f : AttackDamage, Knockback);
	}
}

void AEnemyBase::OnHitboxOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	DamageVictim(OtherActor, bLunging ? AttackDamage * 1.3f : AttackDamage, Knockback);
}

void AEnemyBase::DamageVictim(AActor* Victim, float Amount, float Push)
{
	AHeroCharacter* Hero = Cast<AHeroCharacter>(Victim);
	if (!Hero || Hero->bIsDead || State == EEnemyState::Dead || HitThisAttack.Contains(Hero)) return;
	HitThisAttack.Add(Hero);
	UGameplayStatics::ApplyDamage(Hero, Amount, GetController(), this, UDamageType::StaticClass());
	const FVector Dir = (Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	Hero->LaunchCharacter(Dir * Push + FVector(0.f, 0.f, 220.f), true, true);
	ReaperFX::Burst(GetWorld(), Hero->GetActorLocation() + FVector(0, 0, 40), GlowColor * 3.f, 16, 450.f, 0.4f, 0.045f, -500.f, 12000.f);
}

FVector AEnemyBase::GetMuzzleLocation() const
{
	if (GetMesh()->DoesSocketExist(TEXT("hand_r"))) return GetMesh()->GetSocketLocation(TEXT("hand_r"));
	return GetActorLocation() + GetActorForwardVector() * 70.f + FVector(0.f, 0.f, 40.f);
}

void AEnemyBase::SpawnVolley()
{
	AActor* T = Target.Get();
	if (!T) return;
	const FVector From = GetMuzzleLocation();
	const FVector Aim = (T->GetActorLocation() + FVector(0.f, 0.f, 20.f) - From).GetSafeNormal();
	const int32 N = FMath::Max(1, ProjectilesPerVolley);
	for (int32 i = 0; i < N; ++i)
	{
		const float Yaw = N == 1 ? 0.f : FMath::Lerp(-ProjectileSpread, ProjectileSpread, float(i) / float(N - 1));
		const FVector Dir = Aim.RotateAngleAxis(Yaw, FVector::UpVector);
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AEnemySoulOrb* Orb = GetWorld()->SpawnActor<AEnemySoulOrb>(From + Dir * 30.f, Dir.Rotation(), P))
		{
			// Только центральный шар доворачивает на игрока, боковые летят прямо.
			Orb->Launch(Dir, this, i == N / 2 ? T : nullptr, AttackDamage, ProjectileSpeed, GlowColor);
		}
	}
	ReaperFX::PlayAt(this, TEXT("SW_SoulShot"), From, 1.f, 0.75f);
	ReaperFX::Burst(GetWorld(), From, GlowColor * 4.f, 20, 400.f, 0.35f, 0.05f, 0.f, 20000.f);
}

void AEnemyBase::DoRepel()
{
	// Волна вокруг заклинателя отбрасывает игрока, чтобы снова разорвать дистанцию.
	const FVector C = GetActorLocation();
	ReaperFX::Burst(GetWorld(), C, GlowColor * 4.f, 46, 1100.f, 0.45f, 0.05f, 0.f, 40000.f);
	ReaperFX::PlayAt(this, TEXT("SW_Zap"), C, 1.2f, 0.6f);
	AHeroCharacter* Hero = Cast<AHeroCharacter>(Target.Get());
	if (Hero && FVector::Dist2D(Hero->GetActorLocation(), C) < MinDistance + 120.f)
	{
		DamageVictim(Hero, RepelDamage, 1100.f);
	}
}

// ------------------------------------------------------------ Урон и смерть

float AEnemyBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (State == EEnemyState::Dead || DamageAmount <= 0.f) return 0.f;
	Health = FMath::Max(0.f, Health - DamageAmount);
	LastHitTime = Clock;

	const FVector Away = DamageCauser ? (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
	ReaperFX::PlayAt(this, TEXT("SW_Hit"), GetActorLocation(), 1.f, FMath::FRandRange(0.9f, 1.15f));
	ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 40), GlowColor * 4.f, 18, 500.f, 0.5f, 0.045f, -400.f, 15000.f);

	// Кто ударил, тот и цель: враг сразу агрится, даже если не видел игрока.
	AActor* Attacker = EventInstigator ? EventInstigator->GetPawn() : DamageCauser;
	if (AEnemyAIController* AI = Cast<AEnemyAIController>(GetController()))
	{
		if (Cast<AHeroCharacter>(Attacker)) AI->SetTarget(Attacker);
	}

	if (Health <= 0.f)
	{
		Die(Attacker);
		return DamageAmount;
	}

	// Тяжёлого врага нельзя сбить во время его атаки.
	if (State == EEnemyState::Attack && bSuperArmorWhileAttacking) return DamageAmount;

	// Прерываем атаку, играем анимацию боли.
	GetWorldTimerManager().ClearTimer(AttackHitTimer);
	GetWorldTimerManager().ClearTimer(AttackEndTimer);
	SetHitboxActive(false);
	if (State == EEnemyState::Attack) LastAttackTime = Clock;
	bLunging = false;
	State = EEnemyState::Hurt;
	if (AAIController* C = Cast<AAIController>(GetController())) C->StopMovement();
	LaunchCharacter(Away * 320.f + FVector(0.f, 0.f, 120.f), true, true);
	if (HitAnims.Num() > 0) PlayOneShot(HitAnims[FMath::RandRange(0, HitAnims.Num() - 1)], 1.f);
	GetWorldTimerManager().SetTimer(HurtTimer, this, &AEnemyBase::HurtEnd, HurtTime, false);
	return DamageAmount;
}

void AEnemyBase::HurtEnd()
{
	if (State != EEnemyState::Hurt) return;
	State = Target.IsValid() ? EEnemyState::Chase : EEnemyState::Patrol;
	bOneShot = false;
}

void AEnemyBase::Die(AActor* Killer)
{
	State = EEnemyState::Dead;
	if (UGameRun* Run = UGameRun::Get(this)) Run->Kills++;
	GetWorldTimerManager().ClearTimer(AttackHitTimer);
	GetWorldTimerManager().ClearTimer(AttackEndTimer);
	GetWorldTimerManager().ClearTimer(HitboxTimer);
	GetWorldTimerManager().ClearTimer(HurtTimer);

	// 1) Больше не наносит урон: коллизия удара выключена навсегда.
	AttackHitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttackHitbox->SetGenerateOverlapEvents(false);
	// 2) Больше не цель для косы и магии.
	Tags.Remove(TEXT("ScytheTarget"));
	// 3) ИИ остановлен: дерево поведения и восприятие выключены.
	if (AEnemyAIController* AI = Cast<AEnemyAIController>(GetController())) AI->OnPawnDied();
	// 4) Движение остановлено, капсула не мешает игроку.
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 5) Рэгдолл или анимация смерти.
	const FVector Away = Killer ? (GetActorLocation() - Killer->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
	if (bRagdollOnDeath && GetMesh()->GetPhysicsAsset())
	{
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GetMesh()->SetAllBodiesSimulatePhysics(true);
		GetMesh()->SetSimulatePhysics(true);
		GetMesh()->WakeAllRigidBodies();
		GetMesh()->AddImpulse(Away * 6000.f + FVector(0.f, 0.f, 2500.f), NAME_None, true);
	}
	else
	{
		PlayOneShot(DeathAnim, 1.f);
	}

	Aura->SetIntensity(1200.f);
	ReaperFX::PlayAt(this, TEXT("SW_EnemyDeath"), GetActorLocation());
	ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 50), GlowColor * 5.f, 36, 700.f, 0.8f, 0.05f, 200.f, 40000.f);
	UGameMessages::Post(this, 2.5f, FColor(200, 160, 255), FString::Printf(TEXT("%s повержен"), *DisplayName.ToString()));
	GetWorldTimerManager().SetTimer(VanishTimer, this, &AEnemyBase::Vanish, CorpseTime, false);

	if (CountAlive(GetWorld()) == 0)
	{
		if (UGameMessages* M = UGameMessages::Get(this)) M->ShowBanner(TEXT("АРЕНА ОЧИЩЕНА"), TEXT("Все враги повержены"), 4.f);
		ReaperFX::Play2D(this, TEXT("SW_Victory"));
	}
}

void AEnemyBase::Vanish()
{
	// Душа улетает вверх, тело исчезает.
	const FVector P = GetMesh()->GetComponentLocation() + FVector(0, 0, 60);
	ReaperFX::Burst(GetWorld(), P, GlowColor * 5.f, 40, 300.f, 1.4f, 0.06f, 500.f, 40000.f);
	ReaperFX::PlayAt(this, TEXT("SW_Soul"), P);
	Destroy();
}

int32 AEnemyBase::CountAlive(const UWorld* World)
{
	int32 N = 0;
	if (!World) return 0;
	for (TActorIterator<AEnemyBase> It(const_cast<UWorld*>(World)); It; ++It)
	{
		if (!It->IsDead()) ++N;
	}
	return N;
}

// ============================================================ AEnemySoulOrb

AEnemySoulOrb::AEnemySoulOrb()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
	Core->SetupAttachment(Root);
	Core->SetStaticMesh(Sphere.Object);
	Core->SetRelativeScale3D(FVector(0.22f));
	Core->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Core->SetCastShadow(false);
	Glow = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetStaticMesh(Sphere.Object);
	Glow->SetRelativeScale3D(FVector(0.5f));
	Glow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glow->SetCastShadow(false);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetIntensity(7000.f);
	Light->SetAttenuationRadius(500.f);
	Light->SetCastShadows(false);
	InitialLifeSpan = 5.f;
}

void AEnemySoulOrb::Launch(const FVector& Direction, AActor* InShooter, AActor* InHomingTarget, float InDamage, float InSpeed, const FLinearColor& InColor)
{
	Shooter = InShooter;
	HomingTarget = InHomingTarget;
	Damage = InDamage;
	Color = InColor;
	Velocity = Direction.GetSafeNormal() * InSpeed;
	if (UMaterialInstanceDynamic* M = MakeGlow(this, ReaperFX::GlowMaterial(), FLinearColor(0.9f, 1.f, 1.f), 14.f)) Core->SetMaterial(0, M);
	if (UMaterialInstanceDynamic* M = MakeGlow(this, ReaperFX::GlowMaterial(), Color, 5.f)) Glow->SetMaterial(0, M);
	Light->SetLightColor(Color);
}

void AEnemySoulOrb::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDone) return;
	Age += DeltaSeconds;
	if (Age > 3.5f) { Explode(GetActorLocation(), nullptr); return; }

	// Слабое самонаведение в первую секунду: от снаряда можно увернуться рывком или в сторону.
	if (HomingTarget.IsValid() && Age < 1.f)
	{
		const FVector Want = (HomingTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal();
		const FVector Cur = Velocity.GetSafeNormal();
		const float MaxTurn = FMath::DegreesToRadians(55.f) * DeltaSeconds;
		const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Cur, Want), -1.f, 1.f));
		if (Angle > KINDA_SMALL_NUMBER)
		{
			const FVector NewDir = FMath::Lerp(Cur, Want, FMath::Min(1.f, MaxTurn / Angle)).GetSafeNormal();
			Velocity = NewDir * Velocity.Size();
		}
	}

	const FVector From = GetActorLocation();
	const FVector To = From + Velocity * DeltaSeconds;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyOrb), false, this);
	if (Shooter.IsValid()) Params.AddIgnoredActor(Shooter.Get());

	// Попадание в игрока.
	TArray<FHitResult> Hits;
	FCollisionObjectQueryParams Obj;
	Obj.AddObjectTypesToQuery(ECC_Pawn);
	GetWorld()->SweepMultiByObjectType(Hits, From, To, FQuat::Identity, Obj, FCollisionShape::MakeSphere(28.f), Params);
	for (const FHitResult& H : Hits)
	{
		if (AHeroCharacter* Hero = Cast<AHeroCharacter>(H.GetActor()))
		{
			Explode(H.ImpactPoint, Hero);
			return;
		}
	}
	// Стены и пол.
	FHitResult Wall;
	if (GetWorld()->SweepSingleByChannel(Wall, From, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(12.f), Params)
		&& !Cast<AEnemyBase>(Wall.GetActor()))
	{
		Explode(Wall.ImpactPoint, nullptr);
		return;
	}
	SetActorLocation(To);

	TrailTimer -= DeltaSeconds;
	if (TrailTimer <= 0.f)
	{
		TrailTimer = 0.035f;
		ReaperFX::Burst(GetWorld(), From, Color * 3.f, 4, 80.f, 0.4f, 0.045f, 100.f, 0.f);
	}
	Glow->SetRelativeScale3D(FVector(0.5f * (1.f + 0.15f * FMath::Sin(Age * 35.f))));
}

void AEnemySoulOrb::Explode(const FVector& At, AActor* Victim)
{
	bDone = true;
	if (AHeroCharacter* Hero = Cast<AHeroCharacter>(Victim))
	{
		if (!Hero->bIsDead)
		{
			AController* Inst = nullptr;
			if (APawn* P = Cast<APawn>(Shooter.Get())) Inst = P->GetController();
			UGameplayStatics::ApplyDamage(Hero, Damage, Inst, this, UDamageType::StaticClass());
			Hero->LaunchCharacter(Velocity.GetSafeNormal2D() * 350.f + FVector(0, 0, 150.f), true, false);
		}
	}
	ReaperFX::Burst(GetWorld(), At, Color * 4.f, 28, 550.f, 0.5f, 0.05f, 200.f, 30000.f);
	ReaperFX::PlayAt(this, TEXT("SW_SoulHit"), At, 0.9f, 0.8f);
	Destroy();
}
