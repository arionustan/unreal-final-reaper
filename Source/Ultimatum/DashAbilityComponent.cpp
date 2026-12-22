#include "DashAbilityComponent.h"
#include "ReaperFX.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"

UDashAbilityComponent::UDashAbilityComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDashAbilityComponent::BeginPlay()
{
	Super::BeginPlay();
	ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const bool bManny = OwnerChar && OwnerChar->GetMesh() && OwnerChar->GetMesh()->DoesSocketExist(TEXT("hand_r"));
	if (!DashAnim && bManny)
	{
		DashAnim = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash.MM_Dash"));
	}
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	APlayerController* PC = Char ? Cast<APlayerController>(Char->GetController()) : nullptr;
	if (bBindQKey && PC && PC->InputComponent)
	{
		FInputKeyBinding& B = PC->InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &UDashAbilityComponent::Dash);
		B.bConsumeInput = false;
	}
}

void UDashAbilityComponent::Dash()
{
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char) return;
	UCharacterMovementComponent* Move = Char->GetCharacterMovement();
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastDashTime < Cooldown) return;
	if (Move && Move->IsMovingOnGround()) bAirDashUsed = false;
	if (Move && Move->IsFalling())
	{
		if (bAirDashUsed) return;   // only one dash in the air
		bAirDashUsed = true;
	}
	LastDashTime = Now;

	// Dash where the player is steering; if no input, dash where the character looks.
	FVector Dir = Char->GetLastMovementInputVector();
	Dir.Z = 0.f;
	if (Dir.IsNearlyZero()) Dir = Char->GetActorForwardVector();
	Dir.Normalize();
	Char->SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
	Char->LaunchCharacter(Dir * DashSpeed + FVector(0.f, 0.f, UpBoost), true, true);

	ReaperFX::PlayAt(this, TEXT("SW_Dash"), Char->GetActorLocation(), 0.9f, FMath::FRandRange(0.95f, 1.1f));
	ReaperFX::Burst(GetWorld(), Char->GetActorLocation() - FVector(0, 0, 60), FLinearColor(0.3f, 0.9f, 2.f), 18, 450.f, 0.45f, 0.04f, 200.f, 12000.f);

	USkeletalMeshComponent* Mesh = Char->GetMesh();
	if (DashAnim && Mesh)
	{
		if (bUseSlotMontage && Mesh->GetAnimInstance())
		{
			Mesh->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(DashAnim, TEXT("DefaultSlot"), 0.05f, 0.25f, DashAnimRate);
		}
		else
		{
			if (!SavedAnimClass) SavedAnimClass = Mesh->GetAnimClass();
			Mesh->PlayAnimation(DashAnim, false);
			GetWorld()->GetTimerManager().SetTimer(RestoreTimer, this, &UDashAbilityComponent::RestoreAnimBP, 0.6f, false);
		}
	}
}

void UDashAbilityComponent::RestoreAnimBP()
{
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (Char && SavedAnimClass)
	{
		Char->GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		Char->GetMesh()->SetAnimInstanceClass(SavedAnimClass);
	}
}

bool UDashAbilityComponent::IsDashing() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - LastDashTime < 0.35f;
}

float UDashAbilityComponent::GetCooldownPercent() const
{
	if (!GetWorld() || Cooldown <= 0.f) return 1.f;
	return FMath::Clamp((GetWorld()->GetTimeSeconds() - LastDashTime) / Cooldown, 0.f, 1.f);
}
