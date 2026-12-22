// Final: режим главного меню. Игрока нет, камера смотрит на сцену с героем, поверх открыт экран меню.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MainMenuGameMode.generated.h"

UCLASS()
class ULTIMATUM_API AMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AMainMenuGameMode();
	virtual void PostLogin(APlayerController* NewPlayer) override;
};
