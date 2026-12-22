#include "HeroCharacter.h"
#include "DashAbilityComponent.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "ScytheWeapon.h"
#include "SoulMagic.h"
#include "InventoryComponent.h"
#include "ItemPickup.h"
#include "FinalUI.h"
#include "GameRun.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AHeroCharacter::AHeroCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	// Free по умолчанию: персонаж поворачивается туда, куда идёт, камера крутится свободно.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 600.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->JumpZVelocity = 520.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1600.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = FreeArmLength;
	CameraBoom->SocketOffset = FreeSocketOffset;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(FreeFOV);

	AimTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("AimTimeline"));
	AimCurve = CreateDefaultSubobject<UCurveFloat>(TEXT("AimCurve"));
	AimCurve->FloatCurve.AddKey(0.f, 0.f);
	AimCurve->FloatCurve.AddKey(0.5f, 1.f);

	DashAbility = CreateDefaultSubobject<UDashAbilityComponent>(TEXT("DashAbility"));
	DashAbility->bBindQKey = false;

	// Task 07: инвентарь и фонарь (свет включается предметом "Фонарь душ").
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	Inventory->StartingItems = { {EItemType::Scythe, 1}, {EItemType::SoulTome, 1}, {EItemType::HealthPotion, 2} };
	LanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LanternLight"));
	LanternLight->SetupAttachment(RootComponent);
	LanternLight->SetRelativeLocation(FVector(30.f, 30.f, 40.f));
	LanternLight->SetLightColor(FLinearColor(1.f, 0.8f, 0.45f));
	LanternLight->SetIntensity(9000.f);
	LanternLight->SetAttenuationRadius(1200.f);
	LanternLight->SetCastShadows(false);
	LanternLight->SetVisibility(false);

	WeaponClass = AScytheWeapon::StaticClass();
	FocusClass = ASoulFocus::StaticClass();
	BoltClass = ASoulBolt::StaticClass();
	// Первыми идут сокеты, созданные на скелете SKEL_Hero (Task 06), остальные это запасные кости.
	MagicSockets = { TEXT("MagicSocket"), TEXT("LeftHand"), TEXT("mixamorig_LeftHand"), TEXT("hand_l") };
	HandSockets = { TEXT("ScytheSocket"), TEXT("mixamorig_RightHand"), TEXT("mixamorig:RightHand"), TEXT("RightHand"), TEXT("hand_r") };
	BackSockets = { TEXT("ScytheBackSocket"), TEXT("mixamorig_Spine2"), TEXT("mixamorig:Spine2"), TEXT("Spine2"), TEXT("spine_04"), TEXT("spine_03") };
}

void AHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	NotifyControllerChanged();

	// Timeline 0.5 c: вперёд при входе в стойку, назад при выходе.
	FOnTimelineFloat Update;
	Update.BindUFunction(this, FName("OnAimTimeline"));
	AimTimeline->AddInterpFloat(AimCurve, Update);
	AimTimeline->SetTimelineLength(0.5f);
	AimTimeline->SetLooping(false);
	OnAimTimeline(0.f);

	Health = MaxHealth;
	CheckpointLocation = GetActorLocation();
	CheckpointRotation = GetActorRotation();

	Charges = MaxCharges;
	Stamina = GetMaxStaminaTotal();
	Mana = MaxMana;
	// Task 07: в руки берём то оружие, которое есть в инвентаре.
	if (Inventory) Inventory->OnChanged.AddUObject(this, &AHeroCharacter::OnInventoryChanged);
	CurrentWeapon = HasWeaponItem(EHeroWeapon::Scythe) ? EHeroWeapon::Scythe : (HasWeaponItem(EHeroWeapon::Magic) ? EHeroWeapon::Magic : EHeroWeapon::None);
	SpawnWeaponActor();
	ApplySpeed();

	// Final: на старте главы управление у игры, камера за спиной героя,
	// название главы крупно на экране и задание главы слева сверху.
	FTimerHandle StartTimer;
	GetWorldTimerManager().SetTimer(StartTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			FinalUI::Close(PC);
			PC->SetControlRotation(FRotator(-12.f, GetActorRotation().Yaw, 0.f));
		}
	}), 0.05f, false);
	const FString Chapter = FinalUI::ChapterTitle(this);
	if (!Chapter.IsEmpty())
	{
		if (UGameMessages* M = UGameMessages::Get(this))
		{
			const bool bArena = Chapter.Contains(TEXT("2"));
			M->ShowBanner(Chapter.ToUpper(), bArena ? TEXT("Очисти арену, чтобы открыть портал") : TEXT("Найди реликвию Жнеца в тайной комнате"), 3.5f);
			M->SetObjective(bArena ? TEXT("Очисти арену: победи гулей и заклинателей") : TEXT("Найди реликвию Жнеца в тайной комнате"));
		}
	}
}

void AHeroCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	// Контексты ввода добавляются, когда у персонажа появился контроллер игрока.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			for (UInputMappingContext* IMC : MappingContexts)
			{
				if (IMC && !Sub->HasMappingContext(IMC)) Sub->AddMappingContext(IMC, 1);
			}
		}
	}
}

void AHeroCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Weapon) Weapon->Destroy();
	if (Focus) Focus->Destroy();
	Super::EndPlay(Reason);
}

void AHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC) return;
	if (MoveAction) EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHeroCharacter::Move);
	if (LookAction) EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AHeroCharacter::Look);
	if (JumpAction)
	{
		EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	if (SprintAction)
	{
		EIC->BindAction(SprintAction, ETriggerEvent::Started, this, &AHeroCharacter::SprintStart);
		EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &AHeroCharacter::SprintStop);
	}
	if (AimAction)
	{
		EIC->BindAction(AimAction, ETriggerEvent::Started, this, &AHeroCharacter::AimStart);
		EIC->BindAction(AimAction, ETriggerEvent::Completed, this, &AHeroCharacter::AimStop);
	}
	if (AttackAction)
	{
		EIC->BindAction(AttackAction, ETriggerEvent::Started, this, &AHeroCharacter::AttackPressed);
	}
	if (DashAction)
	{
		EIC->BindAction(DashAction, ETriggerEvent::Started, this, &AHeroCharacter::DashPressed);
	}
	// Task 06: смена оружия и перезарядка
	if (Weapon1Action) EIC->BindAction(Weapon1Action, ETriggerEvent::Started, this, &AHeroCharacter::Weapon1Pressed);
	if (Weapon2Action) EIC->BindAction(Weapon2Action, ETriggerEvent::Started, this, &AHeroCharacter::Weapon2Pressed);
	if (WeaponWheelAction) EIC->BindAction(WeaponWheelAction, ETriggerEvent::Triggered, this, &AHeroCharacter::WeaponWheel);
	if (ReloadAction) EIC->BindAction(ReloadAction, ETriggerEvent::Started, this, &AHeroCharacter::ReloadPressed);
	// Task 07: инвентарь
	if (InteractAction) EIC->BindAction(InteractAction, ETriggerEvent::Started, this, &AHeroCharacter::InteractPressed);
	if (UseItemAction) EIC->BindAction(UseItemAction, ETriggerEvent::Started, this, &AHeroCharacter::UseItemPressed);
	if (DropItemAction) EIC->BindAction(DropItemAction, ETriggerEvent::Started, this, &AHeroCharacter::DropItemPressed);
	if (InventoryAction) EIC->BindAction(InventoryAction, ETriggerEvent::Started, this, &AHeroCharacter::InventoryPressed);
	if (SlotPrevAction) EIC->BindAction(SlotPrevAction, ETriggerEvent::Started, this, &AHeroCharacter::SlotPrevPressed);
	if (SlotNextAction) EIC->BindAction(SlotNextAction, ETriggerEvent::Started, this, &AHeroCharacter::SlotNextPressed);
}

void AHeroCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D In = Value.Get<FVector2D>();
	if (!Controller || bIsDead) return;
	const FRotator Yaw(0.f, Controller->GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), In.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), In.X);
}

void AHeroCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D In = Value.Get<FVector2D>();
	AddControllerYawInput(In.X);
	AddControllerPitchInput(In.Y);
}

void AHeroCharacter::SprintStart()
{
	// Task 07: без выносливости бежать нельзя.
	if (Stamina < 10.f)
	{
		UGameMessages::Post(this, 1.3f, FColor(255, 220, 120), TEXT("Мало выносливости для бега"));
		return;
	}
	bIsSprinting = true;
	ApplySpeed();
}
void AHeroCharacter::SprintStop()  { bIsSprinting = false; ApplySpeed(); }

void AHeroCharacter::AimStart()
{
	if (bIsDead) return;
	bIsAiming = true;
	// Режим Aiming (боевая стойка): персонаж всегда смотрит туда же, куда камера.
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetWorldTimerManager().ClearTimer(SheatheTimer);
	if (CurrentWeapon == EHeroWeapon::Scythe) AttachWeapon(true);
	UpdateMagicState();
	ApplySpeed();
	AimTimeline->Play();   // продолжает с текущей точки, поэтому быстрое переключение плавное
}

void AHeroCharacter::AimStop()
{
	bIsAiming = false;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	ApplySpeed();
	AimTimeline->Reverse();
	if (!bIsAttacking && CurrentWeapon == EHeroWeapon::Scythe)
	{
		GetWorldTimerManager().SetTimer(SheatheTimer, [this]() { if (!bIsAiming && !bIsAttacking) AttachWeapon(false); }, 0.35f, false);
	}
	UpdateMagicState();
}

void AHeroCharacter::ApplySpeed()
{
	// Бег отключён в стойке и во время удара: стойка проверяется раньше бега.
	float Speed = WalkSpeed;
	if (bIsAttacking) Speed = AttackMoveSpeed;
	else if (bIsCasting || bIsReloading || bIsSwitching) Speed = AimWalkSpeed;
	else if (bIsAiming) Speed = AimWalkSpeed;
	else if (bIsSprinting) Speed = SprintSpeed;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void AHeroCharacter::OnAimTimeline(float Alpha)
{
	CameraBoom->TargetArmLength = FMath::Lerp(FreeArmLength, AimArmLength, Alpha);
	CameraBoom->SocketOffset = FMath::Lerp(FreeSocketOffset, AimSocketOffset, Alpha);
	FollowCamera->SetFieldOfView(FMath::Lerp(FreeFOV, AimFOV, Alpha));
}

// ---------------------------------------------------------------- Коса

FName AHeroCharacter::FindSocket(const TArray<FName>& Candidates) const
{
	for (const FName& N : Candidates)
	{
		if (GetMesh() && GetMesh()->DoesSocketExist(N)) return N;
	}
	return NAME_None;
}

void AHeroCharacter::AttachWeapon(bool bToHand)
{
	// bWeaponInHand = коса в руках, по нему ABP переходит в состояние Combat.
	if (CurrentWeapon != EHeroWeapon::Scythe || !Weapon)
	{
		bWeaponInHand = false;
		return;
	}
	bWeaponInHand = bToHand;
	// На спине крепим прямо к кости Spine2 с подобранным смещением: древко вдоль спины, лезвие над правым плечом.
	if (!bToHand && GetMesh()->DoesSocketExist(TEXT("Spine2")))
	{
		Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("Spine2"));
		Weapon->SetActorRelativeLocation(SpineOffset);
		Weapon->SetActorRelativeRotation(SpineRotation);
		return;
	}
	const FName Socket = FindSocket(bToHand ? HandSockets : BackSockets);
	Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	// Сокет на скелете уже хранит нужное смещение и поворот, для запасной кости берём смещение из настроек.
	const bool bCustomSocket = Socket.ToString().StartsWith(TEXT("Scythe"));
	Weapon->SetActorRelativeLocation(bCustomSocket ? FVector::ZeroVector : (bToHand ? HandOffset : BackOffset));
	Weapon->SetActorRelativeRotation(bCustomSocket ? FRotator::ZeroRotator : (bToHand ? HandRotation : BackRotation));
}

void AHeroCharacter::AttackPressed()
{
	if (bIsDead || bIsSwitching || bIsReloading) return;
	if (CurrentWeapon == EHeroWeapon::None)
	{
		UGameMessages::Post(this, 1.5f, FColor(255, 200, 150), TEXT("Нет оружия. Подбери косу или книгу душ (E)"));
		return;
	}
	if (CurrentWeapon == EHeroWeapon::Magic)
	{
		CastSpell();
		return;
	}
	if (GetCharacterMovement()->IsFalling()) return;
	if (bIsAttacking)
	{
		// Нажал во время удара: следующий удар комбо начнётся, когда этот почти закончится.
		if (AttackLength > 0.f && AttackElapsed > AttackLength * 0.3f) bComboQueued = true;
		return;
	}
	StartAttack(0);
}

void AHeroCharacter::DashPressed()
{
	if (bIsDead || !DashAbility) return;
	if (bIsAttacking) EndAttack();
	if (bIsCasting) EndCast();
	if (bIsReloading)
	{
		GetWorldTimerManager().ClearTimer(ReloadTimer);
		bIsReloading = false;
		if (Focus) Focus->SetReloading(false);
	}
	DashAbility->Dash();
}

void AHeroCharacter::StartAttack(int32 Index)
{
	// Task 07: каждый удар косой тратит выносливость. Если её мало, удара не будет.
	if (Stamina < MeleeStaminaCost)
	{
		if (bIsAttacking) EndAttack();
		ReaperFX::PlayAt(this, TEXT("SW_Error"), GetActorLocation(), 0.6f);
		UGameMessages::Post(this, 1.5f, FColor(255, 220, 120), TEXT("Мало выносливости! Отдохни или выпей эликсир"));
		return;
	}
	Stamina -= MeleeStaminaCost;
	LastStaminaUse = GetWorld()->GetTimeSeconds();
	const int32 Num = AttackAnims.Num() > 0 ? AttackAnims.Num() : 3;
	AttackIndex = Index % Num;
	bIsAttacking = true;
	bComboQueued = false;
	bDamageActive = false;
	AttackElapsed = 0.f;
	HitThisSwing.Reset();
	GetWorldTimerManager().ClearTimer(SheatheTimer);
	AttachWeapon(true);

	if (Controller)
	{
		SetActorRotation(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
	}
	LaunchCharacter(GetActorForwardVector() * 320.f, true, false);   // короткий шаг вперёд

	AttackLength = 0.6f;
	if (AttackAnims.IsValidIndex(AttackIndex) && AttackAnims[AttackIndex])
	{
		UAnimSequenceBase* Anim = AttackAnims[AttackIndex];
		AttackLength = Anim->GetPlayLength() / FMath::Max(0.1f, AttackPlayRate);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			AI->PlaySlotAnimationAsDynamicMontage(Anim, TEXT("DefaultSlot"), 0.06f, 0.2f, AttackPlayRate);
		}
	}
	ApplySpeed();
}

void AHeroCharacter::EndAttack()
{
	bIsAttacking = false;
	bDamageActive = false;
	bComboQueued = false;
	if (Weapon) Weapon->SetTrailActive(false);
	ApplySpeed();
	if (!bIsAiming)
	{
		GetWorldTimerManager().SetTimer(SheatheTimer, [this]() { if (!bIsAiming && !bIsAttacking) AttachWeapon(false); }, 1.2f, false);
	}
}

void AHeroCharacter::TraceBlade()
{
	if (!Weapon) return;
	FVector Base, Tip;
	Weapon->GetBladeSegment(Base, Tip);

	FCollisionObjectQueryParams Obj;
	Obj.AddObjectTypesToQuery(ECC_Pawn);
	Obj.AddObjectTypesToQuery(ECC_WorldDynamic);
	Obj.AddObjectTypesToQuery(ECC_PhysicsBody);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ScytheTrace), false, this);
	Params.AddIgnoredActor(Weapon);

	TArray<FHitResult> Hits, Hits2;
	const FCollisionShape Shape = FCollisionShape::MakeSphere(BladeRadius);
	GetWorld()->SweepMultiByObjectType(Hits, Base, Tip, FQuat::Identity, Obj, Shape, Params);
	if (!PrevTip.IsNearlyZero())
	{
		GetWorld()->SweepMultiByObjectType(Hits2, PrevTip, Tip, FQuat::Identity, Obj, Shape, Params);
		Hits.Append(Hits2);
	}
	PrevTip = Tip;

	const float Damage = AttackDamage.IsValidIndex(AttackIndex) ? AttackDamage[AttackIndex] : 25.f;
	for (const FHitResult& H : Hits)
	{
		AActor* A = H.GetActor();
		if (!A || A == this || !A->ActorHasTag(TEXT("ScytheTarget")) || HitThisSwing.Contains(A)) continue;
		HitThisSwing.Add(A);
		UGameplayStatics::ApplyDamage(A, Damage, GetController(), this, UDamageType::StaticClass());
		const FVector P = H.bBlockingHit || !H.ImpactPoint.IsNearlyZero() ? FVector(H.ImpactPoint) : A->GetActorLocation();
		ReaperFX::Burst(GetWorld(), P, Weapon->TrailColor * 3.f, 22, 700.f, 0.45f, 0.05f, -600.f, 30000.f);
		Weapon->Pulse(1.f);
		AddCameraShake(7.f, 0.18f);
		HitStop(A);
	}
}

void AHeroCharacter::HitStop(AActor* Victim)
{
	// Короткая "заморозка" при попадании, чтобы удар ощущался тяжёлым.
	CustomTimeDilation = 0.05f;
	FrozenActors.Add(this);
	if (Victim) { Victim->CustomTimeDilation = 0.05f; FrozenActors.Add(Victim); }
	GetWorldTimerManager().SetTimer(HitStopTimer, this, &AHeroCharacter::RestoreTime, 0.07f, false);
}

void AHeroCharacter::RestoreTime()
{
	for (TWeakObjectPtr<AActor>& A : FrozenActors)
	{
		if (A.IsValid()) A->CustomTimeDilation = 1.f;
	}
	FrozenActors.Reset();
}

// ---------------------------------------------------------------- Здоровье

float AHeroCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead || DamageAmount <= 0.f) return 0.f;
	if (DashAbility && DashAbility->IsDashing()) return 0.f;   // рывок даёт неуязвимость
	Health = FMath::Max(0.f, Health - DamageAmount);
	LastHurtTime = GetWorld()->GetTimeSeconds();
	if (UGameMessages* M = UGameMessages::Get(this)) M->DamageFlash(1.f);
	AddCameraShake(12.f, 0.3f);
	ReaperFX::PlayAt(this, TEXT("SW_PlayerHurt"), GetActorLocation(), 1.f, FMath::FRandRange(0.9f, 1.1f));
	ReaperFX::Burst(GetWorld(), GetActorLocation() + FVector(0, 0, 40), FLinearColor(3.f, 0.1f, 0.1f), 14, 400.f, 0.5f, 0.04f);
	if (Health <= 0.f)
	{
		Die();
	}
	else if (HitAnim && !bIsAttacking)
	{
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			AI->PlaySlotAnimationAsDynamicMontage(HitAnim, TEXT("DefaultSlot"), 0.05f, 0.2f, 1.2f);
		}
	}
	return DamageAmount;
}

void AHeroCharacter::Die()
{
	bIsDead = true;
	if (bIsAttacking) EndAttack();
	if (bIsCasting) EndCast();
	GetWorldTimerManager().ClearTimer(ReloadTimer);
	bIsReloading = false;
	bMagicReady = false;
	if (APlayerController* PC = Cast<APlayerController>(GetController())) DisableInput(PC);
	GetCharacterMovement()->DisableMovement();
	if (DeathAnim)
	{
		GetMesh()->PlayAnimation(DeathAnim, false);
	}
	ReaperFX::Play2D(this, TEXT("SW_Death"));

	// Final: у игрока 3 жизни на главу. Пока они есть, возрождаемся у чекпоинта, иначе экран поражения.
	UGameRun* Run = UGameRun::Get(this);
	if (Run)
	{
		Run->Deaths++;
		Run->Lives = FMath::Max(0, Run->Lives - 1);
	}
	if (Run && Run->Lives <= 0)
	{
		if (UGameMessages* M = UGameMessages::Get(this)) M->ShowBanner(TEXT("ТЫ ПАЛ"), TEXT("Жизни закончились"), 2.4f);
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &AHeroCharacter::ShowGameOverScreen, 2.4f, false);
		return;
	}
	const FString Sub = Run ? FString::Printf(TEXT("Осталось жизней: %d. Возвращаемся к чекпоинту..."), Run->Lives) : FString(TEXT("Возвращаемся к чекпоинту..."));
	if (UGameMessages* M = UGameMessages::Get(this)) M->ShowBanner(TEXT("ТЫ ПОГИБ"), Sub, 2.8f);
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AHeroCharacter::Respawn, 2.8f, false);
}

void AHeroCharacter::ShowGameOverScreen()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController())) FinalUI::ShowGameOver(PC);
}

void AHeroCharacter::Respawn()
{
	if (UClass* AnimClass = GetMesh()->GetAnimClass())
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		GetMesh()->SetAnimInstanceClass(AnimClass);
	}
	TeleportTo(CheckpointLocation, CheckpointRotation);
	if (Controller) Controller->SetControlRotation(CheckpointRotation);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Health = MaxHealth;
	Stamina = GetMaxStaminaTotal();
	Mana = MaxMana;
	bIsDead = false;
	if (APlayerController* PC = Cast<APlayerController>(GetController())) EnableInput(PC);
	AttachWeapon(bIsAiming);
	ReaperFX::Burst(GetWorld(), GetActorLocation(), FLinearColor(0.2f, 1.f, 1.5f), 30, 350.f, 0.9f, 0.05f, 400.f);
	ReaperFX::PlayAt(this, TEXT("SW_Checkpoint"), GetActorLocation());
}

void AHeroCharacter::SetCheckpoint(const FVector& Location, const FRotator& Rotation)
{
	CheckpointLocation = Location;
	CheckpointRotation = Rotation;
}

float AHeroCharacter::GetDashCooldownPercent() const
{
	return DashAbility ? DashAbility->GetCooldownPercent() : 1.f;
}

// ---------------------------------------------------------------- Tick

void AHeroCharacter::AddCameraShake(float Strength, float Duration)
{
	ShakeStrength = FMath::Max(ShakeStrength * (ShakeTime > 0.f ? 1.f : 0.f), Strength);
	ShakeTotal = FMath::Max(Duration, 0.01f);
	ShakeTime = ShakeTotal;
}

void AHeroCharacter::UpdateShake(float DeltaSeconds)
{
	if (ShakeTime > 0.f)
	{
		ShakeTime -= DeltaSeconds;
		const float K = FMath::Clamp(ShakeTime / ShakeTotal, 0.f, 1.f);
		FollowCamera->SetRelativeLocation(FMath::VRand() * ShakeStrength * K);
	}
	else if (!FollowCamera->GetRelativeLocation().IsNearlyZero())
	{
		FollowCamera->SetRelativeLocation(FVector::ZeroVector);
	}
}

void AHeroCharacter::UpdateFootsteps(float DeltaSeconds)
{
	const float Speed = GetVelocity().Size2D();
	if (!GetCharacterMovement()->IsMovingOnGround() || Speed < 60.f)
	{
		StepDistance = 0.f;
		return;
	}
	StepDistance += Speed * DeltaSeconds;
	const float Stride = Speed > 450.f ? 165.f : 115.f;
	if (StepDistance >= Stride)
	{
		StepDistance = 0.f;
		ReaperFX::PlayAt(this, TEXT("SW_Step"), GetActorLocation() - FVector(0, 0, 90), 0.45f, FMath::FRandRange(0.85f, 1.15f));
	}
}

void AHeroCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateShake(DeltaSeconds);
	UpdateMagicState();
	UpdateStats(DeltaSeconds);
	FocusTimer -= DeltaSeconds;
	if (FocusTimer <= 0.f)
	{
		FocusTimer = 0.1f;
		UpdateFocusedPickup();
	}
	if (!bIsDead) UpdateFootsteps(DeltaSeconds);

	// Final: пауза. M работает везде, Esc в собранной игре (в редакторе Esc останавливает Play).
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (!bIsDead && !FinalUI::IsOpen() && (PC->WasInputKeyJustPressed(EKeys::M) || PC->WasInputKeyJustPressed(EKeys::Escape)))
		{
			FinalUI::ShowPause(PC);
		}
	}

	if (!bIsAttacking) return;
	AttackElapsed += DeltaSeconds;
	const float F = AttackLength > 0.f ? AttackElapsed / AttackLength : 1.f;

	if (F >= DamageWindow.X && F <= DamageWindow.Y)
	{
		if (!bDamageActive)
		{
			bDamageActive = true;
			PrevTip = FVector::ZeroVector;
			if (Weapon)
			{
				Weapon->SetTrailActive(true);
				ReaperFX::PlayAt(this, TEXT("SW_Swing"), Weapon->GetActorLocation(), 0.9f, FMath::FRandRange(0.9f, 1.15f) + AttackIndex * 0.05f);
			}
		}
		TraceBlade();
	}
	else if (bDamageActive && F > DamageWindow.Y)
	{
		bDamageActive = false;
		if (Weapon) Weapon->SetTrailActive(false);
	}

	if (bComboQueued && F >= 0.72f)
	{
		const int32 Num = AttackAnims.Num() > 0 ? AttackAnims.Num() : 3;
		StartAttack((AttackIndex + 1) % Num);
		return;
	}
	if (F >= 1.f) EndAttack();
}

// ================================================================ Task 06: оружие

float AHeroCharacter::PlaySlot(UAnimSequenceBase* Anim, float Rate, float BlendIn, float BlendOut)
{
	if (!Anim) return 0.f;
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
	{
		AI->PlaySlotAnimationAsDynamicMontage(Anim, TEXT("DefaultSlot"), BlendIn, BlendOut, Rate);
	}
	return Anim->GetPlayLength() / FMath::Max(0.1f, Rate);
}

FString AHeroCharacter::GetWeaponName() const
{
	if (CurrentWeapon == EHeroWeapon::None) return TEXT("Без оружия");
	return CurrentWeapon == EHeroWeapon::Scythe ? TEXT("Коса жнеца") : TEXT("Магия душ");
}

void AHeroCharacter::UpdateMagicState()
{
	bMagicReady = !bIsDead && CurrentWeapon == EHeroWeapon::Magic && (bIsAiming || bIsCasting || bIsReloading);
	if (CurrentWeapon != EHeroWeapon::Scythe) bWeaponInHand = false;
	if (Focus) Focus->SetChargeLevel(GetManaPercent());
}

void AHeroCharacter::Weapon1Pressed() { EquipWeapon(EHeroWeapon::Scythe); }
void AHeroCharacter::Weapon2Pressed() { EquipWeapon(EHeroWeapon::Magic); }

void AHeroCharacter::WeaponWheel(const FInputActionValue& Value)
{
	const float V = Value.Get<float>();
	const float Now = GetWorld()->GetTimeSeconds();
	if (FMath::Abs(V) < 0.1f || Now - LastWheelTime < 0.3f) return;
	LastWheelTime = Now;
	// Открыт инвентарь: колесо выбирает ячейку.
	if (bInventoryOpen && Inventory)
	{
		Inventory->SelectNext(V > 0.f ? -1 : 1);
		return;
	}
	// Оружия всего два, поэтому колесо в любую сторону переключает на другое.
	EquipWeapon(CurrentWeapon == EHeroWeapon::Scythe ? EHeroWeapon::Magic : EHeroWeapon::Scythe);
}

void AHeroCharacter::EquipWeapon(EHeroWeapon NewWeapon)
{
	if (bIsDead || bIsSwitching || NewWeapon == CurrentWeapon) return;
	// Task 07: взять можно только оружие, которое лежит в инвентаре.
	if (NewWeapon != EHeroWeapon::None && !HasWeaponItem(NewWeapon))
	{
		UGameMessages::Post(this, 1.6f, FColor(255, 200, 150), FString::Printf(TEXT("В инвентаре нет: %s"), NewWeapon == EHeroWeapon::Scythe ? TEXT("Коса жнеца") : TEXT("Книга душ")));
		return;
	}
	if (bIsAttacking) EndAttack();
	if (bIsCasting) EndCast();
	if (bIsReloading)
	{
		GetWorldTimerManager().ClearTimer(ReloadTimer);
		bIsReloading = false;
	}
	GetWorldTimerManager().ClearTimer(SheatheTimer);

	PendingWeapon = NewWeapon;
	bIsSwitching = true;
	ApplySpeed();
	float Len = PlaySlot(EquipAnim, EquipPlayRate, 0.1f, 0.25f);
	if (Len <= 0.f) Len = 0.6f;
	ReaperFX::PlayAt(this, TEXT("SW_Equip"), GetActorLocation(), 0.9f, NewWeapon == EHeroWeapon::Magic ? 1.15f : 0.9f);

	// В середине анимации старое оружие исчезает, новое появляется в руке.
	GetWorldTimerManager().SetTimer(SwitchSpawnTimer, [this]()
	{
		DespawnWeaponActor();
		CurrentWeapon = PendingWeapon;
		SpawnWeaponActor();
		UGameMessages::Post(this, 1.6f, CurrentWeapon == EHeroWeapon::Magic ? FColor(190, 140, 255) : FColor(140, 220, 255), FString::Printf(TEXT("Оружие: %s"), *GetWeaponName()));
	}, Len * 0.45f, false);
	GetWorldTimerManager().SetTimer(SwitchEndTimer, this, &AHeroCharacter::FinishSwitch, Len, false);
}

void AHeroCharacter::FinishSwitch()
{
	bIsSwitching = false;
	ApplySpeed();
}

void AHeroCharacter::DespawnWeaponActor()
{
	if (Weapon)
	{
		ReaperFX::Burst(GetWorld(), Weapon->GetActorLocation(), Weapon->TrailColor * 2.f, 20, 250.f, 0.6f, 0.04f, 300.f, 8000.f);
		Weapon->Destroy();
		Weapon = nullptr;
	}
	if (Focus)
	{
		ReaperFX::Burst(GetWorld(), Focus->GetActorLocation(), Focus->Color * 2.f, 20, 250.f, 0.6f, 0.04f, 300.f, 8000.f);
		Focus->Destroy();
		Focus = nullptr;
	}
	bWeaponInHand = false;
}

void AHeroCharacter::SpawnWeaponActor()
{
	FActorSpawnParameters P;
	P.Owner = this;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (CurrentWeapon == EHeroWeapon::None)
	{
		bWeaponInHand = false;
	}
	else if (CurrentWeapon == EHeroWeapon::Scythe)
	{
		if (WeaponClass) Weapon = GetWorld()->SpawnActor<AScytheWeapon>(WeaponClass, GetActorTransform(), P);
		AttachWeapon(bIsAiming);
		if (Weapon) ReaperFX::Burst(GetWorld(), Weapon->GetActorLocation(), Weapon->TrailColor * 3.f, 24, 300.f, 0.5f, 0.04f, 0.f, 12000.f);
	}
	else
	{
		if (FocusClass) Focus = GetWorld()->SpawnActor<ASoulFocus>(FocusClass, GetActorTransform(), P);
		if (Focus)
		{
			const FName Socket = FindSocket(MagicSockets);
			Focus->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
			if (Socket != TEXT("MagicSocket")) Focus->SetActorRelativeLocation(FVector(0.f, 12.f, 0.f));
			ReaperFX::Burst(GetWorld(), Focus->GetActorLocation(), Focus->Color * 3.f, 24, 300.f, 0.5f, 0.04f, 0.f, 12000.f);
		}
		bWeaponInHand = false;
	}
	UpdateMagicState();
}

void AHeroCharacter::CastSpell()
{
	if (bIsCasting || !Focus) return;
	// Task 07: каждый снаряд тратит ману.
	if (Mana < ManaPerCast)
	{
		ReaperFX::PlayAt(this, TEXT("SW_Error"), GetActorLocation(), 0.7f);
		UGameMessages::Post(this, 1.8f, FColor(150, 170, 255), TEXT("Не хватает маны! R = медитация, F = зелье маны"));
		return;
	}
	bIsCasting = true;
	if (Controller) SetActorRotation(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
	UAnimSequenceBase* Anim = CastAnims.Num() > 0 ? CastAnims[CastIndex % CastAnims.Num()].Get() : nullptr;
	++CastIndex;
	float Len = PlaySlot(Anim, CastPlayRate, 0.06f, 0.2f);
	if (Len <= 0.f) Len = 0.6f;
	ReaperFX::PlayAt(this, TEXT("SW_Cast"), GetActorLocation(), 0.8f, FMath::FRandRange(0.95f, 1.1f));
	if (Focus) Focus->Flash(0.4f);
	UpdateMagicState();
	ApplySpeed();
	GetWorldTimerManager().SetTimer(CastReleaseTimer, this, &AHeroCharacter::ReleaseBolt, FMath::Max(0.05f, Len * CastReleaseAt), false);
	// Следующий каст можно начинать чуть раньше конца анимации.
	GetWorldTimerManager().SetTimer(CastEndTimer, this, &AHeroCharacter::EndCast, Len * 0.75f, false);
}

void AHeroCharacter::ReleaseBolt()
{
	if (!bIsCasting || !Focus || !BoltClass) return;
	const FVector Muzzle = Focus->GetMuzzleLocation();

	// Целимся туда, куда смотрит камера (центр экрана).
	FVector Target = Muzzle + GetActorForwardVector() * 3000.f;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			const FVector CamLoc = PC->PlayerCameraManager->GetCameraLocation();
			const FVector CamDir = PC->PlayerCameraManager->GetCameraRotation().Vector();
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(SoulAim), false, this);
			Params.AddIgnoredActor(Focus);
			const FVector End = CamLoc + CamDir * 8000.f;
			Target = GetWorld()->LineTraceSingleByChannel(Hit, CamLoc + CamDir * 300.f, End, ECC_Visibility, Params) ? FVector(Hit.ImpactPoint) : End;
		}
	}
	FVector Dir = (Target - Muzzle).GetSafeNormal();
	if (FVector::DotProduct(Dir, GetActorForwardVector()) < 0.2f) Dir = GetActorForwardVector();

	FActorSpawnParameters P;
	P.Owner = this;
	P.Instigator = this;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ASoulBolt* Bolt = GetWorld()->SpawnActor<ASoulBolt>(BoltClass, Muzzle, Dir.Rotation(), P))
	{
		Bolt->Launch(Dir, this, CastDamage);
	}
	Mana = FMath::Max(0.f, Mana - ManaPerCast);
	Charges = FMath::FloorToInt(Mana / FMath::Max(1.f, ManaPerCast));
	Focus->Flash(1.f);
	ReaperFX::Burst(GetWorld(), Muzzle, Focus->Color * 3.f, 14, 350.f, 0.35f, 0.04f, 0.f, 20000.f);
	ReaperFX::PlayAt(this, TEXT("SW_SoulShot"), Muzzle, 1.f, FMath::FRandRange(0.92f, 1.08f));
	AddCameraShake(4.f, 0.12f);
	if (Mana < ManaPerCast) UGameMessages::Post(this, 2.f, FColor(150, 170, 255), TEXT("Мана кончилась. R = медитация, F = зелье маны"));
	UpdateMagicState();
}

void AHeroCharacter::EndCast()
{
	GetWorldTimerManager().ClearTimer(CastReleaseTimer);
	GetWorldTimerManager().ClearTimer(CastEndTimer);
	bIsCasting = false;
	UpdateMagicState();
	ApplySpeed();
}

void AHeroCharacter::ReloadPressed()
{
	if (bIsDead || bIsSwitching || bIsReloading) return;
	if (CurrentWeapon != EHeroWeapon::Magic)
	{
		UGameMessages::Post(this, 1.6f, FColor(180, 220, 255), TEXT("Коса тратит выносливость: она восстанавливается сама или от эликсира"));
		return;
	}
	if (Mana >= MaxMana)
	{
		UGameMessages::Post(this, 1.2f, FColor(150, 170, 255), TEXT("Мана уже полная"));
		return;
	}
	if (bIsCasting) EndCast();
	bIsReloading = true;
	float Len = PlaySlot(ReloadAnim, ReloadPlayRate, 0.1f, 0.25f);
	if (Len <= 0.f) Len = 1.2f;
	if (Focus)
	{
		Focus->SetReloading(true);
		ReaperFX::Burst(GetWorld(), Focus->GetActorLocation(), Focus->Color * 2.f, 30, 500.f, 0.8f, 0.035f, 500.f, 6000.f);
	}
	ReaperFX::PlayAt(this, TEXT("SW_Reload"), GetActorLocation(), 0.9f);
	UpdateMagicState();
	ApplySpeed();
	GetWorldTimerManager().SetTimer(ReloadTimer, this, &AHeroCharacter::FinishReload, Len * 0.85f, false);
}

void AHeroCharacter::FinishReload()
{
	Mana = FMath::Min(MaxMana, Mana + ManaPerChannel);
	Charges = FMath::FloorToInt(Mana / FMath::Max(1.f, ManaPerCast));
	bIsReloading = false;
	if (Focus)
	{
		Focus->SetReloading(false);
		Focus->Flash(1.f);
		ReaperFX::Burst(GetWorld(), Focus->GetActorLocation(), Focus->Color * 4.f, 26, 420.f, 0.5f, 0.045f, 0.f, 25000.f);
	}
	ReaperFX::PlayAt(this, TEXT("SW_Ding"), GetActorLocation(), 0.6f, 1.2f);
	UGameMessages::Post(this, 1.4f, FColor(150, 170, 255), FString::Printf(TEXT("Медитация: +%d маны (%d/%d)"), FMath::RoundToInt(ManaPerChannel), FMath::RoundToInt(Mana), FMath::RoundToInt(MaxMana)));
	UpdateMagicState();
	ApplySpeed();
}

// ================================================================ Task 07: инвентарь, выносливость, мана

float AHeroCharacter::GetMaxStaminaTotal() const
{
	// Рунный амулет даёт бонус, пока лежит в инвентаре (пассивный предмет).
	const bool bAmulet = Inventory && Inventory->Has(EItemType::RuneAmulet);
	return MaxStamina + (bAmulet ? ItemDB::Get(EItemType::RuneAmulet).Amount : 0.f);
}

bool AHeroCharacter::HasWeaponItem(EHeroWeapon W) const
{
	if (!Inventory) return true;
	if (W == EHeroWeapon::Scythe) return Inventory->Has(EItemType::Scythe);
	if (W == EHeroWeapon::Magic) return Inventory->Has(EItemType::SoulTome);
	return true;
}

void AHeroCharacter::UpdateStats(float DeltaSeconds)
{
	if (bIsDead) return;
	const float Now = GetWorld()->GetTimeSeconds();
	const float MaxSt = GetMaxStaminaTotal();
	// Бег тратит выносливость, на нуле бег выключается.
	if (bIsSprinting && GetVelocity().Size2D() > 50.f)
	{
		Stamina = FMath::Max(0.f, Stamina - SprintStaminaPerSecond * DeltaSeconds);
		LastStaminaUse = Now;
		if (Stamina <= 0.f)
		{
			SprintStop();
			UGameMessages::Post(this, 1.5f, FColor(255, 220, 120), TEXT("Выдохся! Бег недоступен, пока не восстановится выносливость"));
		}
	}
	else if (Now - LastStaminaUse > StaminaRegenDelay)
	{
		Stamina = FMath::Min(MaxSt, Stamina + StaminaRegenPerSecond * DeltaSeconds);
	}
	Stamina = FMath::Min(Stamina, MaxSt);
}

void AHeroCharacter::UpdateFocusedPickup()
{
	AItemPickup* Best = nullptr;
	float BestD = TNumericLimits<float>::Max();
	if (!bIsDead)
	{
		for (TActorIterator<AItemPickup> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), GetActorLocation() - FVector(0, 0, 80.f));
			if (D < It->PickupRadius && D < BestD)
			{
				BestD = D;
				Best = *It;
			}
		}
	}
	if (Best != FocusedPickup.Get())
	{
		if (AItemPickup* Old = FocusedPickup.Get()) Old->SetHighlighted(false);
		if (Best) Best->SetHighlighted(true);
		FocusedPickup = Best;
	}
}

AItemPickup* AHeroCharacter::GetFocusedPickup() const { return FocusedPickup.Get(); }

void AHeroCharacter::InteractPressed() { TryPickup(); }
void AHeroCharacter::UseItemPressed() { UseSelectedItem(); }
void AHeroCharacter::DropItemPressed() { DropSelectedItem(); }
void AHeroCharacter::SlotPrevPressed() { if (Inventory) Inventory->SelectNext(-1); }
void AHeroCharacter::SlotNextPressed() { if (Inventory) Inventory->SelectNext(1); }

void AHeroCharacter::InventoryPressed()
{
	bInventoryOpen = !bInventoryOpen;
	ReaperFX::PlayAt(this, TEXT("SW_Click"), GetActorLocation(), 0.6f, bInventoryOpen ? 1.2f : 0.9f);
}

void AHeroCharacter::TryPickup()
{
	if (bIsDead || !Inventory) return;
	UpdateFocusedPickup();
	AItemPickup* P = FocusedPickup.Get();
	if (!P) return;
	const EItemType Type = P->ItemType;
	const FItemDef& D = ItemDB::Get(Type);
	const int32 Left = Inventory->TryAdd(Type, P->Count);
	const int32 Taken = P->Count - Left;
	if (Taken <= 0)
	{
		// Места нет: предмет НЕ уничтожается, остаётся лежать.
		P->Reject();
		ReaperFX::PlayAt(this, TEXT("SW_Error"), GetActorLocation(), 0.8f);
		UGameMessages::Post(this, 2.2f, FColor(255, 110, 90), FString::Printf(TEXT("Инвентарь полон (%d/%d)! \"%s\" остаётся на месте. Выброси что-нибудь (G)"), Inventory->UsedSlots(), Inventory->Capacity, *D.Name));
		return;
	}
	ReaperFX::PlayAt(this, TEXT("SW_Pickup"), P->GetActorLocation(), 0.9f);
	ReaperFX::Burst(GetWorld(), P->GetActorLocation() + FVector(0, 0, 30), D.Color * 3.f, 18, 260.f, 0.5f, 0.04f, 200.f, 6000.f);
	UGameMessages::Post(this, 1.8f, D.Color.ToFColor(true), FString::Printf(TEXT("Подобрано: %s x%d"), *D.Name, Taken));
	if (Left > 0)
	{
		P->Setup(P->ItemType, Left);
		P->Reject();
		UGameMessages::Post(this, 2.f, FColor(255, 160, 120), FString::Printf(TEXT("Всё не поместилось, осталось лежать: %d"), Left));
	}
	else
	{
		P->Destroy();
		FocusedPickup.Reset();
	}
	// Подобрал оружие, а в руках ничего: сразу берём его.
	if (CurrentWeapon == EHeroWeapon::None)
	{
		if (D.Category == EItemCategory::Weapon) EquipWeapon(Type == EItemType::Scythe ? EHeroWeapon::Scythe : EHeroWeapon::Magic);
	}
}

void AHeroCharacter::UseSelectedItem()
{
	if (bIsDead || !Inventory) return;
	const FInventorySlot S = Inventory->GetSelected();
	if (S.IsEmpty())
	{
		UGameMessages::Post(this, 1.2f, FColor(200, 200, 200), TEXT("Ячейка пуста"));
		return;
	}
	const FItemDef& D = ItemDB::Get(S.Type);
	if (D.Category == EItemCategory::Weapon)
	{
		EquipWeapon(S.Type == EItemType::Scythe ? EHeroWeapon::Scythe : EHeroWeapon::Magic);
		return;
	}
	if (ConsumeItem(S.Type) && D.Category == EItemCategory::Consumable)
	{
		Inventory->RemoveFromSlot(Inventory->SelectedSlot, 1);
	}
}

bool AHeroCharacter::ConsumeItem(EItemType Type)
{
	const FItemDef& D = ItemDB::Get(Type);
	const float MaxSt = GetMaxStaminaTotal();
	auto Full = [this](const TCHAR* What)
	{
		ReaperFX::PlayAt(this, TEXT("SW_Error"), GetActorLocation(), 0.6f);
		UGameMessages::Post(this, 1.4f, FColor(220, 220, 220), FString::Printf(TEXT("%s уже полное, предмет не потрачен"), What));
		return false;
	};
	auto Effect = [this, &D](const TCHAR* Text)
	{
		ReaperFX::PlayAt(this, TEXT("SW_Soul"), GetActorLocation(), 0.8f, 1.2f);
		ReaperFX::Burst(GetWorld(), GetActorLocation(), D.Color * 3.f, 26, 300.f, 0.8f, 0.045f, 350.f, 10000.f);
		UGameMessages::Post(this, 1.8f, D.Color.ToFColor(true), FString::Printf(TEXT("%s: %s"), *D.Name, Text));
		return true;
	};
	switch (Type)
	{
	case EItemType::HealthPotion:
	case EItemType::Medkit:
		if (Health >= MaxHealth) return Full(TEXT("Здоровье"));
		Health = FMath::Min(MaxHealth, Health + D.Amount);
		return Effect(*FString::Printf(TEXT("здоровье %d/%d"), FMath::RoundToInt(Health), FMath::RoundToInt(MaxHealth)));
	case EItemType::ManaPotion:
		if (Mana >= MaxMana) return Full(TEXT("Мана"));
		Mana = FMath::Min(MaxMana, Mana + D.Amount);
		Charges = FMath::FloorToInt(Mana / FMath::Max(1.f, ManaPerCast));
		return Effect(*FString::Printf(TEXT("мана %d/%d"), FMath::RoundToInt(Mana), FMath::RoundToInt(MaxMana)));
	case EItemType::StaminaElixir:
		if (Stamina >= MaxSt) return Full(TEXT("Выносливость"));
		Stamina = MaxSt;
		return Effect(TEXT("выносливость восстановлена"));
	case EItemType::SoulBread:
		if (Health >= MaxHealth && Stamina >= MaxSt) return Full(TEXT("Здоровье и выносливость"));
		Health = FMath::Min(MaxHealth, Health + D.Amount);
		Stamina = FMath::Min(MaxSt, Stamina + 40.f);
		return Effect(TEXT("+15 здоровья, +40 выносливости"));
	case EItemType::Lantern:
		bLanternOn = !bLanternOn;
		LanternLight->SetVisibility(bLanternOn);
		ReaperFX::PlayAt(this, TEXT("SW_Click"), GetActorLocation(), 0.8f);
		UGameMessages::Post(this, 1.4f, FColor(255, 220, 140), bLanternOn ? TEXT("Фонарь включён") : TEXT("Фонарь выключен"));
		return true;
	default:
		UGameMessages::Post(this, 1.6f, FColor(220, 220, 220), FString::Printf(TEXT("\"%s\" нельзя употребить. %s"), *D.Name, *D.Desc));
		return false;
	}
}

void AHeroCharacter::DropSelectedItem()
{
	if (bIsDead || !Inventory) return;
	const int32 Index = Inventory->SelectedSlot;
	const FInventorySlot S = Inventory->GetSelected();
	if (S.IsEmpty())
	{
		UGameMessages::Post(this, 1.2f, FColor(200, 200, 200), TEXT("Нечего выбрасывать: ячейка пуста"));
		return;
	}
	// Положить предмет на землю перед героем.
	FVector Spot = GetActorLocation() + GetActorForwardVector() * 130.f;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DropTrace), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Spot + FVector(0, 0, 50), Spot - FVector(0, 0, 400), ECC_Visibility, Params)) Spot = Hit.ImpactPoint;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AItemPickup* Drop = GetWorld()->SpawnActor<AItemPickup>(AItemPickup::StaticClass(), Spot, FRotator::ZeroRotator, P))
	{
		Drop->Setup(S.Type, 1);
	}
	const FItemDef& D = ItemDB::Get(S.Type);
	Inventory->RemoveFromSlot(Index, 1);
	ReaperFX::PlayAt(this, TEXT("SW_Click"), GetActorLocation(), 0.7f, 0.8f);
	UGameMessages::Post(this, 1.5f, FColor(220, 220, 220), FString::Printf(TEXT("Выброшено: %s"), *D.Name));
	if (S.Type == EItemType::Lantern && !Inventory->Has(EItemType::Lantern) && bLanternOn)
	{
		bLanternOn = false;
		LanternLight->SetVisibility(false);
	}
}

void AHeroCharacter::OnInventoryChanged()
{
	// Выбросили оружие, которое было в руках: убираем его, берём другое, если есть.
	if (CurrentWeapon != EHeroWeapon::None && !HasWeaponItem(CurrentWeapon))
	{
		ForceUnequip();
		if (HasWeaponItem(EHeroWeapon::Scythe)) EquipWeapon(EHeroWeapon::Scythe);
		else if (HasWeaponItem(EHeroWeapon::Magic)) EquipWeapon(EHeroWeapon::Magic);
	}
	Stamina = FMath::Min(Stamina, GetMaxStaminaTotal());
}

void AHeroCharacter::ForceUnequip()
{
	if (bIsAttacking) EndAttack();
	if (bIsCasting) EndCast();
	GetWorldTimerManager().ClearTimer(ReloadTimer);
	GetWorldTimerManager().ClearTimer(SwitchSpawnTimer);
	GetWorldTimerManager().ClearTimer(SwitchEndTimer);
	bIsReloading = false;
	bIsSwitching = false;
	DespawnWeaponActor();
	CurrentWeapon = EHeroWeapon::None;
	UpdateMagicState();
	ApplySpeed();
}
