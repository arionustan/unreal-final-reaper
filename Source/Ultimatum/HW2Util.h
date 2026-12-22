// HW2: small helpers shared by the homework actors.
#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Font.h"

namespace HW2
{
	inline UStaticMesh* CubeMesh()
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Finder(TEXT("/Engine/BasicShapes/Cube.Cube"));
		return Finder.Object;
	}

	inline UMaterialInterface* BaseMaterial()
	{
		static ConstructorHelpers::FObjectFinder<UMaterialInterface> Finder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		return Finder.Object;
	}

	/** Шрифт с кириллицей для 3D-текста (TextRender). Вызывать только в конструкторе. */
	inline UFont* CyrillicFont()
	{
		static ConstructorHelpers::FObjectFinder<UFont> Finder(TEXT("/Game/Midterm/Fonts/F_Cyrillic.F_Cyrillic"));
		return Finder.Object;
	}

	/** Paint a mesh with a flat color (uses a dynamic material instance). */
	inline void Paint(UStaticMeshComponent* Mesh, const FLinearColor& Color)
	{
		if (!Mesh) return;
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
		if (!MID)
		{
			MID = Mesh->CreateAndSetMaterialInstanceDynamic(0);
		}
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}
