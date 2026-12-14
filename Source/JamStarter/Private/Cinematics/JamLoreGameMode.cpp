#include "Cinematics/JamLoreGameMode.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

AJamLoreGameMode::AJamLoreGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AJamLorePlayerController::StaticClass();
}

AJamLorePlayerController::AJamLorePlayerController()
{
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AJamLorePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		if (UGameplayStatics::IsGamePaused(World))
		{
			UGameplayStatics::SetGamePaused(World, false);
		}
	}

	if (UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(this))
	{
		if (!Cine->StartLorePrologueCinematic(this))
		{
			AdvanceToOpeningChamber();
		}
	}
	else
	{
		AdvanceToOpeningChamber();
	}
}

void AJamLorePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AJamLorePlayerController::HandleSkipPressed);
		InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AJamLorePlayerController::HandleSkipPressed);
	}
}

void AJamLorePlayerController::HandleSkipPressed()
{
	if (UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(this))
	{
		if (Cine->IsCinematicActive())
		{
			Cine->SkipActiveCinematic();
			return;
		}
	}
	AdvanceToOpeningChamber();
}

void AJamLorePlayerController::AdvanceToOpeningChamber()
{
	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::OpenLevel(World, FName(TEXT("L_Level00")));
	}
}
