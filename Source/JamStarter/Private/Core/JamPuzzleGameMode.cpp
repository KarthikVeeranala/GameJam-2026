#include "Core/JamPuzzleGameMode.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"

AJamPuzzleGameMode::AJamPuzzleGameMode()
{
	DefaultPawnClass = AJamPuzzleCharacter::StaticClass();
	PlayerControllerClass = AJamPuzzlePlayerController::StaticClass();
}
