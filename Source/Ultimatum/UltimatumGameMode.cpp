// Ultimatum: режим игры.

#include "UltimatumGameMode.h"

#include "UltimatumHUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

AUltimatumGameMode::AUltimatumGameMode()
{
	HUDClass = AUltimatumHUD::StaticClass();

	// Персонаж и контроллер из шаблона Third Person (там настроено управление)
	static ConstructorHelpers::FClassFinder<APawn> PawnBP(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PawnBP.Class)
	{
		DefaultPawnClass = PawnBP.Class;
	}

	static ConstructorHelpers::FClassFinder<APlayerController> ControllerBP(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController"));
	if (ControllerBP.Class)
	{
		PlayerControllerClass = ControllerBP.Class;
	}
}
