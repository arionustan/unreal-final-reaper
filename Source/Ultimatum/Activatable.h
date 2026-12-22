// HW3: interface for anything that can be powered on/off by something else (generator, switch...).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Activatable.generated.h"

UINTERFACE(BlueprintType, Blueprintable)
class UActivatable : public UInterface
{
	GENERATED_BODY()
};

class ULTIMATUM_API IActivatable
{
	GENERATED_BODY()

public:
	/** Called by a controller (for example the generator) when power is switched. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Activatable")
	void SetPowered(bool bPowered);
};
