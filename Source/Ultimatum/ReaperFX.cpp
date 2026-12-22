#include "ReaperFX.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/Package.h"

namespace
{
	TMap<FName, TWeakObjectPtr<USoundBase>> GSounds;
	TWeakObjectPtr<USoundAttenuation> GAtt;

	USoundAttenuation* Attenuation()
	{
		if (!GAtt.IsValid())
		{
			USoundAttenuation* A = NewObject<USoundAttenuation>(GetTransientPackage());
			A->AddToRoot();
			A->Attenuation.bAttenuate = true;
			A->Attenuation.bSpatialize = true;
			A->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
			A->Attenuation.AttenuationShapeExtents = FVector(400.f, 0.f, 0.f);
			A->Attenuation.FalloffDistance = 3000.f;
			GAtt = A;
		}
		return GAtt.Get();
	}
}

USoundBase* ReaperFX::Sound(const TCHAR* Name)
{
	const FName Key(Name);
	if (TWeakObjectPtr<USoundBase>* Found = GSounds.Find(Key))
	{
		if (Found->IsValid()) return Found->Get();
	}
	const FString Path = FString::Printf(TEXT("/Game/Reaper/Audio/%s.%s"), Name, Name);
	USoundBase* S = LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	GSounds.Add(Key, S);
	return S;
}

void ReaperFX::PlayAt(const UObject* Ctx, const TCHAR* Name, const FVector& Location, float Volume, float Pitch)
{
	if (USoundBase* S = Sound(Name))
	{
		UGameplayStatics::PlaySoundAtLocation(Ctx, S, Location, Volume, Pitch, 0.f, Attenuation());
	}
}

void ReaperFX::Play2D(const UObject* Ctx, const TCHAR* Name, float Volume, float Pitch)
{
	if (USoundBase* S = Sound(Name))
	{
		UGameplayStatics::PlaySound2D(Ctx, S, Volume, Pitch);
	}
}

UMaterialInterface* ReaperFX::GlowMaterial()
{
	static TWeakObjectPtr<UMaterialInterface> M;
	if (!M.IsValid())
	{
		M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Reaper/Materials/M_ReaperGlow.M_ReaperGlow"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	return M.Get();
}

void ReaperFX::Burst(UWorld* World, const FVector& Location, const FLinearColor& Color, int32 Count, float Speed, float Life, float Size, float Gravity, float LightIntensity)
{
	if (!World) return;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AVfxBurst* B = World->SpawnActor<AVfxBurst>(AVfxBurst::StaticClass(), FTransform(Location), P))
	{
		B->Init(Color, Count, Speed, Life, Size, Gravity, LightIntensity);
	}
}

AVfxBurst::AVfxBurst()
{
	PrimaryActorTick.bCanEverTick = true;
	Particles = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Particles"));
	SetRootComponent(Particles);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Particles->SetStaticMesh(Sphere.Object);
	Particles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Particles->SetCastShadow(false);

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Particles);
	Flash->SetCastShadows(false);
	Flash->SetAttenuationRadius(700.f);
	Flash->SetIntensity(0.f);
	InitialLifeSpan = 3.f;
}

void AVfxBurst::Init(const FLinearColor& Color, int32 Count, float Speed, float InLife, float InSize, float InGravity, float LightIntensity)
{
	Life = FMath::Max(0.1f, InLife);
	Size = InSize;
	Gravity = InGravity;
	LightStart = LightIntensity;
	Flash->SetLightColor(Color);
	Flash->SetIntensity(LightIntensity);
	if (UMaterialInterface* Base = ReaperFX::GlowMaterial())
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		Particles->SetMaterial(0, MID);
	}
	SetLifeSpan(Life + 0.2f);
	const FVector Origin = GetActorLocation();
	for (int32 i = 0; i < Count; ++i)
	{
		FVector Dir = FMath::VRand();
		if (Gravity > 0.f) Dir.Z = FMath::Abs(Dir.Z) * 0.5f;
		Pos.Add(Origin);
		Vel.Add(Dir * Speed * FMath::FRandRange(0.4f, 1.f));
		Scale.Add(Size * FMath::FRandRange(0.5f, 1.3f));
		Particles->AddInstance(FTransform(FRotator::ZeroRotator, Origin, FVector(Scale.Last())), true);
	}
}

void AVfxBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float K = FMath::Clamp(1.f - Age / Life, 0.f, 1.f);
	for (int32 i = 0; i < Pos.Num(); ++i)
	{
		Vel[i].Z += Gravity * DeltaSeconds;
		Vel[i] *= FMath::Max(0.f, 1.f - 2.5f * DeltaSeconds);
		Pos[i] += Vel[i] * DeltaSeconds;
		Particles->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Pos[i], FVector(Scale[i] * K)), true, i == Pos.Num() - 1, true);
	}
	Flash->SetIntensity(LightStart * K * K);
}
