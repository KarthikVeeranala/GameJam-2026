#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "JamStarterGameModeBase.generated.h"

/**
 * Clean base GameMode for Blueprint or C++ game jam projects.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamStarterGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
};
