#include "HeroAnimInstance.h"
#include "HeroCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KismetAnimationLibrary.h"

void UHeroAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const ACharacter* Char = Cast<ACharacter>(TryGetPawnOwner());
	if (!Char) return;
	const FVector Vel = Char->GetVelocity();
	Speed = Vel.Size2D();
	bIsMoving = Speed > 3.f;
	Direction = UKismetAnimationLibrary::CalculateDirection(Vel, Char->GetActorRotation());
	bIsInAir = Char->GetCharacterMovement() && Char->GetCharacterMovement()->IsFalling();
	if (const AHeroCharacter* Hero = Cast<AHeroCharacter>(Char))
	{
		bIsAiming = Hero->bIsAiming;
		bIsAttacking = Hero->bIsAttacking;
		// Боевое состояние ABP включается и для косы в руках, и для магии в готовности.
		// Внутри состояния Combat нода Blend Poses by bool выбирает стойку: коса или магия.
		bWeaponInHand = Hero->bWeaponInHand || Hero->bMagicReady;
		bIsDead = Hero->bIsDead;
		bMagicReady = Hero->bMagicReady;
		bIsCasting = Hero->bIsCasting;
		bIsReloading = Hero->bIsReloading;
		bIsSwitching = Hero->bIsSwitching;
		WeaponIndex = static_cast<int32>(Hero->CurrentWeapon);
	}
}
