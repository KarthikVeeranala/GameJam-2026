#include "Cinematics/JamEndingGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "UI/JamCampaignCompleteScreenWidget.h"
#include "UI/JamCreditsWidget.h"
#include "UObject/SoftObjectPath.h"

AJamEndingGameMode::AJamEndingGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AJamEndingPlayerController::StaticClass();
}

AJamEndingPlayerController::AJamEndingPlayerController()
{
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AJamEndingPlayerController::BeginPlay()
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
		if (!Cine->StartEndingCinematicOnTerrace(this))
		{
			ShowCampaignCompleteSummary();
		}
	}
	else
	{
		ShowCampaignCompleteSummary();
	}
}

void AJamEndingPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ActiveSummaryWidget)
	{
		ActiveSummaryWidget->OnReplayRequested.RemoveDynamic(this, &AJamEndingPlayerController::HandleSummaryPlayAgain);
		ActiveSummaryWidget->OnMainMenuRequested.RemoveDynamic(this, &AJamEndingPlayerController::HandleSummaryMainMenu);
		ActiveSummaryWidget->OnCreditsRequested.RemoveDynamic(this, &AJamEndingPlayerController::HandleSummaryCredits);
		ActiveSummaryWidget->RemoveFromParent();
		ActiveSummaryWidget = nullptr;
	}
	if (ActiveCreditsWidget)
	{
		ActiveCreditsWidget->OnClosed.RemoveDynamic(this, &AJamEndingPlayerController::HandleCreditsBack);
		ActiveCreditsWidget->RemoveFromParent();
		ActiveCreditsWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AJamEndingPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AJamEndingPlayerController::HandleSkipPressed);
		InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AJamEndingPlayerController::HandleSkipPressed);
	}
}

void AJamEndingPlayerController::HandleSkipPressed()
{
	if (ActiveCreditsWidget && ActiveCreditsWidget->IsInViewport() && ActiveCreditsWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		HandleCreditsBack();
		return;
	}

	if (UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(this))
	{
		if (Cine->IsCinematicActive())
		{
			Cine->SkipActiveCinematic();
		}
	}
}

void AJamEndingPlayerController::ShowCampaignCompleteSummary()
{
	const UWorld* World = GetWorld();
	if (!World || !IsLocalController() || World->IsNetMode(NM_DedicatedServer) || !GetLocalPlayer() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (!ActiveSummaryWidget)
	{
		TSubclassOf<UUserWidget> ClassToSpawn = CampaignCompleteWidgetClass;
		if (!ClassToSpawn)
		{
			static const FSoftClassPath DefaultSummaryPath(TEXT("/Game/UI/Widgets/Menus/WBP_CampaignCompleteScreen.WBP_CampaignCompleteScreen_C"));
			ClassToSpawn = DefaultSummaryPath.TryLoadClass<UUserWidget>();
		}
		if (!ClassToSpawn)
		{
			ClassToSpawn = UJamCampaignCompleteScreenWidget::StaticClass();
		}

		ActiveSummaryWidget = Cast<UJamCampaignCompleteScreenWidget>(CreateWidget<UUserWidget>(this, ClassToSpawn));
		if (ActiveSummaryWidget)
		{
			ActiveSummaryWidget->OnReplayRequested.AddUniqueDynamic(this, &AJamEndingPlayerController::HandleSummaryPlayAgain);
			ActiveSummaryWidget->OnMainMenuRequested.AddUniqueDynamic(this, &AJamEndingPlayerController::HandleSummaryMainMenu);
			ActiveSummaryWidget->OnCreditsRequested.AddUniqueDynamic(this, &AJamEndingPlayerController::HandleSummaryCredits);
		}
	}

	if (!ActiveSummaryWidget)
	{
		return;
	}

	if (!ActiveSummaryWidget->IsInViewport())
	{
		ActiveSummaryWidget->AddToViewport(30);
	}
	ActiveSummaryWidget->SetVisibility(ESlateVisibility::Visible);

	int32 CompletedRooms = 8;
	int32 RemainingEnergy = 0;
	if (const UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		const FJamCampaignSummaryData Summary = Pres->GetCampaignSummaryData();
		CompletedRooms = (Summary.ChambersCompleted > 0) ? Summary.ChambersCompleted : Summary.TotalChambers;
		RemainingEnergy = Summary.RemainingEnergy;
	}
	else if (const UJamRunSubsystem* RunSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr)
	{
		CompletedRooms = RunSub->GetTotalRoomCount();
		RemainingEnergy = RunSub->GetManipulationPoints();
	}

	ActiveSummaryWidget->SetCampaignCompleteData(CompletedRooms, RemainingEnergy, true);
	ActiveSummaryWidget->ApplyPresentationDefaults();
	ActiveSummaryWidget->FocusInitialButton();
	ConfigureEndingInputMode(ActiveSummaryWidget);
}

bool AJamEndingPlayerController::IsSummaryVisible() const
{
	return IsValid(ActiveSummaryWidget) && ActiveSummaryWidget->IsInViewport() && ActiveSummaryWidget->GetVisibility() == ESlateVisibility::Visible;
}

void AJamEndingPlayerController::ConfigureEndingInputMode(UUserWidget* FocusTarget)
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	FInputModeGameAndUI Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetHideCursorDuringCapture(false);
	if (FocusTarget)
	{
		Mode.SetWidgetToFocus(FocusTarget->TakeWidget());
	}
	SetInputMode(Mode);
}

void AJamEndingPlayerController::HandleSummaryPlayAgain()
{
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		Pres->StartNewJourney(true, true);
		return;
	}
	if (UJamRunSubsystem* RunSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr)
	{
		RunSub->StartNewRun(true);
	}
}

void AJamEndingPlayerController::HandleSummaryMainMenu()
{
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		Pres->EndReplaySession();
	}
	if (UJamRunSubsystem* RunSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr)
	{
		if (RunSub->ReturnToMainMenu())
		{
			return;
		}
	}
	UGameplayStatics::OpenLevel(this, TEXT("L_MainMenu"));
}

void AJamEndingPlayerController::HandleSummaryCredits()
{
	if (!ActiveCreditsWidget)
	{
		TSubclassOf<UUserWidget> ClassToSpawn = CreditsWidgetClass;
		if (!ClassToSpawn)
		{
			static const FSoftClassPath DefaultCreditsPath(TEXT("/Game/UI/Widgets/Menus/WBP_Credits.WBP_Credits_C"));
			ClassToSpawn = DefaultCreditsPath.TryLoadClass<UUserWidget>();
		}
		if (!ClassToSpawn)
		{
			ClassToSpawn = UJamCreditsWidget::StaticClass();
		}

		ActiveCreditsWidget = Cast<UJamCreditsWidget>(CreateWidget<UUserWidget>(this, ClassToSpawn));
		if (ActiveCreditsWidget)
		{
			ActiveCreditsWidget->OnClosed.AddUniqueDynamic(this, &AJamEndingPlayerController::HandleCreditsBack);
		}
	}

	if (ActiveCreditsWidget)
	{
		if (ActiveSummaryWidget)
		{
			ActiveSummaryWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (!ActiveCreditsWidget->IsInViewport())
		{
			ActiveCreditsWidget->AddToViewport(35);
		}
		ActiveCreditsWidget->SetVisibility(ESlateVisibility::Visible);
		ActiveCreditsWidget->ApplyPresentationDefaults();
		ActiveCreditsWidget->FocusInitialButton();
		ConfigureEndingInputMode(ActiveCreditsWidget);
	}
}

void AJamEndingPlayerController::HandleCreditsBack()
{
	if (ActiveCreditsWidget)
	{
		ActiveCreditsWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ActiveSummaryWidget)
	{
		ActiveSummaryWidget->SetVisibility(ESlateVisibility::Visible);
		ActiveSummaryWidget->FocusInitialButton();
		ConfigureEndingInputMode(ActiveSummaryWidget);
	}
}
