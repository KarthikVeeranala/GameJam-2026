#include "UI/JamMainMenuMode.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraActor.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "UI/JamMainMenuWidget.h"
#include "UObject/SoftObjectPath.h"

AJamMainMenuGameMode::AJamMainMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AJamMainMenuPlayerController::StaticClass();
}

AJamMainMenuPlayerController::AJamMainMenuPlayerController()
{
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AJamMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (World && UGameplayStatics::IsGamePaused(World))
	{
		UGameplayStatics::SetGamePaused(World, false);
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
		{
			if (!MainMenuMapName.IsNone())
			{
				RunSub->SetMainMenuMapName(MainMenuMapName);
			}
			RunSub->SyncPauseStateFromController(false);
		}
	}

	BindMenuCamera();
	EnsureMainMenuWidget();
}

void AJamMainMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyMainMenuWidget();
	Super::EndPlay(EndPlayReason);
}

void AJamMainMenuPlayerController::BindMenuCamera()
{
	UWorld* World = GetWorld();
	if (!World || !IsLocalController())
	{
		return;
	}

	for (TActorIterator<ACameraActor> It(World); It; ++It)
	{
		SetViewTarget(*It);
		break;
	}
}

void AJamMainMenuPlayerController::EnsureMainMenuWidget()
{
	const UWorld* World = GetWorld();
	if (!World || !IsLocalController() || World->IsNetMode(NM_DedicatedServer) || !GetLocalPlayer() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (IsValid(ActiveMainMenuWidget))
	{
		if (!ActiveMainMenuWidget->IsInViewport())
		{
			ActiveMainMenuWidget->AddToViewport(10);
		}
		return;
	}

	TSubclassOf<UUserWidget> ClassToSpawn = MainMenuWidgetClass;
	if (!ClassToSpawn)
	{
		static const FSoftClassPath DefaultMenuClassPath(TEXT("/Game/UI/Widgets/Menus/WBP_MainMenu.WBP_MainMenu_C"));
		ClassToSpawn = DefaultMenuClassPath.TryLoadClass<UUserWidget>();
	}
	if (!ClassToSpawn)
	{
		ClassToSpawn = UJamMainMenuWidget::StaticClass();
	}

	ActiveMainMenuWidget = CreateWidget<UUserWidget>(this, ClassToSpawn);
	if (ActiveMainMenuWidget)
	{
		ActiveMainMenuWidget->AddToViewport(10);
		bShowMouseCursor = true;
		FInputModeUIOnly InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetWidgetToFocus(ActiveMainMenuWidget->TakeWidget());
		SetInputMode(InputMode);

		if (UJamMainMenuWidget* NativeMenu = Cast<UJamMainMenuWidget>(ActiveMainMenuWidget))
		{
			NativeMenu->FocusInitialButton();
		}
	}
}

void AJamMainMenuPlayerController::DestroyMainMenuWidget()
{
	if (IsValid(ActiveMainMenuWidget))
	{
		ActiveMainMenuWidget->RemoveFromParent();
		ActiveMainMenuWidget = nullptr;
	}
}
