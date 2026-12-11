#pragma once

#include "CoreMinimal.h"
#include "../../JamStarterGameModeBase.h"
#include "JamPuzzleGameMode.generated.h"

/**
 * Dedicated GameMode for puzzle rooms; preserves AJamStarterGameModeBase for the clean starter level.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamPuzzleGameMode : public AJamStarterGameModeBase
{
	GENERATED_BODY()

public:
	AJamPuzzleGameMode();
};
