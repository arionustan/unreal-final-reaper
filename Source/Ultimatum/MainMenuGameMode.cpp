#include "MainMenuGameMode.h"
#include "FinalUI.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"

AMainMenuGameMode::AMainMenuGameMode()
{
	DefaultPawnClass = nullptr;          // в меню нет персонажа
	HUDClass = AHUD::StaticClass();      // пустой HUD: игровой интерфейс не нужен
	PlayerControllerClass = APlayerController::StaticClass();
}

void AMainMenuGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if (!NewPlayer) return;
	// Камера меню: CameraActor с тегом MenuCamera на уровне MainMenu.
	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("MenuCamera")))
		{
			NewPlayer->SetViewTarget(*It);
			break;
		}
	}
	FinalUI::ShowMainMenu(NewPlayer);
}
