#include "FallZone.h"
#include "GameMessages.h"
#include "ReaperFX.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

AFallZone::AFallZone()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetGenerateOverlapEvents(true);
	Box->ShapeColor = FColor::Red;
}

void AFallZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Box->SetBoxExtent(Extent);
}

void AFallZone::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &AFallZone::OnEnter);
}

void AFallZone::OnEnter(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	ACharacter* Char = Cast<ACharacter>(Other);
	if (!Char) return;
	Char->GetCharacterMovement()->StopMovementImmediately();
	Char->TeleportTo(GetActorTransform().TransformPosition(RespawnOffset), Char->GetActorRotation());
	UGameMessages::Post(this, 3.f, FColor(255, 170, 60), Message);
	ReaperFX::Play2D(this, TEXT("SW_Fall"), 0.8f);
}
