#include "ItemPickup.h"
#include "HW2Util.h"
#include "ReaperFX.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr int32 GNumParts = 6;

	enum class EShape : uint8 { Sphere, Cylinder, Cone, Cube, Scythe };

	struct FPart
	{
		EShape Shape;
		FVector Loc;
		FVector Scale;
		FRotator Rot;
		FLinearColor Color;
		float Glow;   // 0 = обычный материал, >0 = светящийся с такой яркостью
	};

	UStaticMesh* ShapeMesh(EShape S)
	{
		const TCHAR* Path = TEXT("/Engine/BasicShapes/Cube.Cube");
		switch (S)
		{
		case EShape::Sphere: Path = TEXT("/Engine/BasicShapes/Sphere.Sphere"); break;
		case EShape::Cylinder: Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
		case EShape::Cone: Path = TEXT("/Engine/BasicShapes/Cone.Cone"); break;
		case EShape::Scythe: Path = TEXT("/Game/Reaper/Meshes/SM_Scythe.SM_Scythe"); break;
		default: break;
		}
		return LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	const FRotator Flat = FRotator::ZeroRotator;
	const FRotator Side = FRotator(0.f, 0.f, 90.f);   // цилиндр лёжа

	/** Рецепт внешнего вида для каждого предмета. */
	TArray<FPart> Recipe(EItemType T)
	{
		const FLinearColor C = ItemDB::Get(T).Color;
		const FLinearColor Gold(1.f, 0.72f, 0.18f), Dark(0.08f, 0.08f, 0.1f), Glass(0.75f, 0.85f, 0.9f), Cork(0.35f, 0.2f, 0.1f);
		switch (T)
		{
		case EItemType::HealthPotion: return {
			{EShape::Sphere, {0, 0, 16}, FVector(0.30f), Flat, C, 4.f},
			{EShape::Cylinder, {0, 0, 36}, {0.10f, 0.10f, 0.14f}, Flat, Glass, 0.f},
			{EShape::Cylinder, {0, 0, 45}, {0.08f, 0.08f, 0.06f}, Flat, Cork, 0.f}};
		case EItemType::ManaPotion: return {
			{EShape::Cone, {0, 0, 18}, {0.34f, 0.34f, 0.38f}, Flat, C, 4.f},
			{EShape::Cylinder, {0, 0, 40}, {0.09f, 0.09f, 0.12f}, Flat, Glass, 0.f},
			{EShape::Sphere, {0, 0, 48}, FVector(0.09f), Flat, Dark, 0.f}};
		case EItemType::StaminaElixir: return {
			{EShape::Cylinder, {0, 0, 22}, {0.14f, 0.14f, 0.40f}, Flat, C, 4.f},
			{EShape::Sphere, {0, 0, 43}, FVector(0.16f), Flat, FLinearColor(0.5f, 0.5f, 0.55f), 0.f},
			{EShape::Cylinder, {0, 0, 2}, {0.22f, 0.22f, 0.04f}, Flat, FLinearColor(0.5f, 0.5f, 0.55f), 0.f}};
		case EItemType::Medkit: return {
			{EShape::Cube, {0, 0, 12}, {0.45f, 0.32f, 0.22f}, Flat, C, 0.f},
			{EShape::Cube, {0, 0, 23.5f}, {0.28f, 0.08f, 0.02f}, Flat, FLinearColor(1.f, 0.05f, 0.05f), 5.f},
			{EShape::Cube, {0, 0, 23.5f}, {0.08f, 0.24f, 0.02f}, Flat, FLinearColor(1.f, 0.05f, 0.05f), 5.f},
			{EShape::Cylinder, {0, 0, 27}, {0.04f, 0.04f, 0.18f}, FRotator(90.f, 0.f, 0.f), Dark, 0.f}};
		case EItemType::SoulBread: return {
			{EShape::Sphere, {0, 0, 10}, {0.42f, 0.26f, 0.20f}, Flat, C, 0.f},
			{EShape::Sphere, {0, 0, 15}, {0.30f, 0.18f, 0.12f}, Flat, FLinearColor(0.9f, 0.68f, 0.35f), 0.f},
			{EShape::Sphere, {0, 0, 24}, FVector(0.06f), Flat, FLinearColor(0.3f, 0.9f, 1.f), 6.f}};
		case EItemType::CryptKey: return {
			{EShape::Cylinder, {0, -20, 16}, {0.18f, 0.18f, 0.03f}, FRotator(0.f, 0.f, 90.f), C, 1.5f},
			{EShape::Cube, {0, 4, 16}, {0.04f, 0.38f, 0.04f}, Flat, C, 1.5f},
			{EShape::Cube, {0, 18, 10}, {0.04f, 0.05f, 0.10f}, Flat, C, 1.5f},
			{EShape::Cube, {0, 11, 11}, {0.04f, 0.05f, 0.07f}, Flat, C, 1.5f}};
		case EItemType::Lantern: return {
			{EShape::Cylinder, {0, 0, 20}, {0.20f, 0.20f, 0.28f}, Flat, C, 8.f},
			{EShape::Cone, {0, 0, 40}, {0.27f, 0.27f, 0.14f}, Flat, Dark, 0.f},
			{EShape::Cylinder, {0, 0, 3}, {0.27f, 0.27f, 0.05f}, Flat, Dark, 0.f},
			{EShape::Sphere, {0, 0, 50}, FVector(0.06f), Flat, Dark, 0.f}};
		case EItemType::OldMap: return {
			{EShape::Cylinder, {-14, 0, 6}, {0.12f, 0.12f, 0.44f}, Side, C, 0.f},
			{EShape::Cylinder, {-14, 0, 6}, {0.13f, 0.13f, 0.05f}, Side, FLinearColor(0.7f, 0.05f, 0.05f), 0.f},
			{EShape::Cube, {8, 0, 1}, {0.34f, 0.42f, 0.01f}, Flat, C, 0.f}};
		case EItemType::GoldCoins: return {
			{EShape::Cylinder, {0, 0, 2}, {0.18f, 0.18f, 0.03f}, Flat, C, 2.f},
			{EShape::Cylinder, {2, 1, 5.5f}, {0.18f, 0.18f, 0.03f}, Flat, C, 2.f},
			{EShape::Cylinder, {-1, 2, 9}, {0.18f, 0.18f, 0.03f}, Flat, C, 2.f},
			{EShape::Cylinder, {14, 0, 9}, {0.18f, 0.18f, 0.03f}, FRotator(0.f, 0.f, 80.f), C, 2.f}};
		case EItemType::RuneAmulet: return {
			{EShape::Sphere, {0, 0, 22}, FVector(0.15f), Flat, C, 7.f},
			{EShape::Cylinder, {0, 0, 22}, {0.24f, 0.24f, 0.03f}, FRotator(0.f, 0.f, 90.f), Gold, 1.f},
			{EShape::Sphere, {0, 0, 38}, FVector(0.05f), Flat, Gold, 1.f},
			{EShape::Sphere, {0, 0, 44}, FVector(0.04f), Flat, Gold, 1.f}};
		case EItemType::Scythe: return {
			{EShape::Scythe, {0, 0, 6}, FVector(0.55f), FRotator(0.f, 0.f, 90.f), FLinearColor::White, -1.f}};
		case EItemType::SoulTome: return {
			{EShape::Cube, {0, 0, 8}, {0.34f, 0.26f, 0.08f}, Flat, FLinearColor(0.18f, 0.05f, 0.25f), 0.f},
			{EShape::Cube, {1.5f, 0, 8}, {0.32f, 0.245f, 0.065f}, Flat, FLinearColor(0.9f, 0.85f, 0.7f), 0.f},
			{EShape::Sphere, {0, 0, 12.5f}, FVector(0.07f), Flat, C, 8.f},
			{EShape::Cube, {-5, 12, 3}, {0.03f, 0.04f, 0.10f}, Flat, FLinearColor(0.8f, 0.1f, 0.1f), 0.f}};
		default: return {};
		}
	}
}

AItemPickup::AItemPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Pedestal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pedestal"));
	Pedestal->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cyl(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Pedestal->SetStaticMesh(Cyl.Object);
	Pedestal->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.03f));
	Pedestal->SetRelativeLocation(FVector(0.f, 0.f, 1.5f));
	Pedestal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pedestal->SetCastShadow(false);

	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Root);
	Visual->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
	for (int32 i = 0; i < GNumParts; ++i)
	{
		UStaticMeshComponent* P = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Part%d"), i));
		P->SetupAttachment(Visual);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parts.Add(P);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Visual);
	Light->SetRelativeLocation(FVector(0.f, 0.f, 25.f));
	Light->SetIntensity(1200.f);
	Light->SetAttenuationRadius(260.f);
	Light->SetCastShadows(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Root);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 95.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(18.f);
	if (UFont* F = HW2::CyrillicFont()) Label->SetFont(F);
}

void AItemPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildVisual();
}

void AItemPickup::BeginPlay()
{
	Super::BeginPlay();
	BuildVisual();
	Clock = FMath::FRand() * 10.f;
}

void AItemPickup::Setup(EItemType InType, int32 InCount)
{
	ItemType = InType;
	Count = FMath::Max(1, InCount);
	BuildVisual();
}

void AItemPickup::BuildVisual()
{
	const FItemDef& D = ItemDB::Get(ItemType);
	const TArray<FPart> R = Recipe(ItemType);
	UMaterialInterface* Glow = ReaperFX::GlowMaterial();
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		UStaticMeshComponent* P = Parts[i];
		if (!R.IsValidIndex(i))
		{
			P->SetVisibility(false);
			continue;
		}
		const FPart& X = R[i];
		P->SetVisibility(true);
		P->SetStaticMesh(ShapeMesh(X.Shape));
		P->SetRelativeLocation(X.Loc);
		P->SetRelativeRotation(X.Rot);
		P->SetRelativeScale3D(X.Scale);
		if (X.Glow < 0.f)
		{
			P->EmptyOverrideMaterials();   // меш косы со своими материалами
			continue;
		}
		UMaterialInterface* M = (X.Glow > 0.f && Glow) ? Glow : Base;
		if (!M) continue;
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(M, this);
		MID->SetVectorParameterValue(TEXT("Color"), X.Color);
		if (X.Glow > 0.f) MID->SetScalarParameterValue(TEXT("Intensity"), X.Glow);
		P->SetMaterial(0, MID);
	}
	Light->SetLightColor(D.Color);
	if (UMaterialInterface* GM = Glow)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GM, this);
		MID->SetVectorParameterValue(TEXT("Color"), D.Color);
		MID->SetScalarParameterValue(TEXT("Intensity"), 1.5f);
		Pedestal->SetMaterial(0, MID);
	}
	const FString Text = Count > 1 ? FString::Printf(TEXT("%s x%d"), *D.Name, Count) : D.Name;
	Label->SetText(FText::FromString(Text));
	Label->SetTextRenderColor(D.Color.ToFColor(true));
}

void AItemPickup::SetHighlighted(bool b)
{
	bHighlighted = b;
}

void AItemPickup::Reject()
{
	RejectTime = 0.5f;
}

void AItemPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	RejectTime = FMath::Max(0.f, RejectTime - DeltaSeconds);
	const float Shake = RejectTime > 0.f ? FMath::Sin(Clock * 60.f) * 6.f * RejectTime : 0.f;
	Visual->SetRelativeLocation(FVector(0.f, Shake, 20.f + 5.f * FMath::Sin(Clock * 2.f)));
	Visual->SetRelativeRotation(FRotator(0.f, Clock * 45.f, 0.f));
	Light->SetIntensity((bHighlighted ? 3500.f : 1200.f) * (0.85f + 0.15f * FMath::Sin(Clock * 4.f)));
	Label->SetWorldSize(bHighlighted ? 28.f : 18.f);
	// Надпись всегда повёрнута к камере.
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			const FVector ToCam = PC->PlayerCameraManager->GetCameraLocation() - Label->GetComponentLocation();
			Label->SetWorldRotation(FRotator(0.f, ToCam.Rotation().Yaw, 0.f));
		}
	}
}
