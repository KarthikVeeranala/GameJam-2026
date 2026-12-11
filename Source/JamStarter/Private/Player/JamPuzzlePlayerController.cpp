#include "Player/JamPuzzlePlayerController.h"
#include "Components/InputComponent.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "World/RoomCameraActor.h"

AJamPuzzlePlayerController::AJamPuzzlePlayerController()
{
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AJamPuzzlePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (DefaultMappingContext)
			{
				InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[JamPuzzlePlayerController] DefaultMappingContext is not assigned."));
			}
		}
	}

	BindRoomCamera();
}

void AJamPuzzlePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindRoomCamera();
}

void AJamPuzzlePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

#if !UE_BUILD_SHIPPING
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::One, IE_Pressed, this, &AJamPuzzlePlayerController::DebugSelectRed);
		InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AJamPuzzlePlayerController::DebugSelectBlue);
		InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AJamPuzzlePlayerController::DebugSelectGreen);
		InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AJamPuzzlePlayerController::DebugCycleGroup);
		InputComponent->BindKey(EKeys::M, IE_Pressed, this, &AJamPuzzlePlayerController::DebugSwitchMap);
	}
#endif
}

#if !UE_BUILD_SHIPPING
namespace
{
	const TCHAR* GetPropertyLabel(EPuzzleProperty Property)
	{
		switch (Property)
		{
		case EPuzzleProperty::Red:
			return TEXT("Red");
		case EPuzzleProperty::Blue:
			return TEXT("Blue");
		case EPuzzleProperty::Green:
			return TEXT("Green");
		case EPuzzleProperty::Neutral:
		default:
			return TEXT("Neutral");
		}
	}
}

void AJamPuzzlePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	DrawSprint1ADebugHUD();
}

void AJamPuzzlePlayerController::DrawSprint1ADebugHUD() const
{
	if (!GEngine || !IsLocalController())
	{
		return;
	}

	const UGameInstance* GI = GetGameInstance();
	const UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return;
	}

	const FString CurrentMap = UGameplayStatics::GetCurrentLevelName(this, true);
	const FString StateLine = FString::Printf(
		TEXT("[Sprint 1A Debug] Map: %s  |  Active Group: %s  |  X: %s  |  T: %s  |  O: %s"),
		*CurrentMap,
		*JamPuzzleUtils::GetGroupSymbolText(DebugActiveGroup),
		GetPropertyLabel(RunSub->GetGroupProperty(EPuzzleGroup::X)),
		GetPropertyLabel(RunSub->GetGroupProperty(EPuzzleGroup::Triangle)),
		GetPropertyLabel(RunSub->GetGroupProperty(EPuzzleGroup::Circle)));

	GEngine->AddOnScreenDebugMessage(101, 0.15f, FColor::Cyan, StateLine, false, FVector2D(1.15f, 1.15f));
	GEngine->AddOnScreenDebugMessage(102, 0.15f, FColor::Yellow,
		TEXT("[A/D] Move  [Space] Jump  |  [Tab] Group  [1] Red  [2] Blue  [3] Green  [M] Switch Map"),
		false, FVector2D(1.05f, 1.05f));
}
#endif

void AJamPuzzlePlayerController::BindRoomCamera()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ARoomCameraActor* FoundCamera = nullptr;
	for (TActorIterator<ARoomCameraActor> It(World); It; ++It)
	{
		FoundCamera = *It;
		break;
	}

	if (FoundCamera)
	{
		SetViewTarget(FoundCamera);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[JamPuzzlePlayerController] No ARoomCameraActor found in level %s."), *World->GetName());
	}
}

#if !UE_BUILD_SHIPPING
void AJamPuzzlePlayerController::DebugApplyProperty(EPuzzleProperty NewProperty)
{
	UGameInstance* GI = GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return;
	}

	if (RunSub->DebugSetGroupProperty(DebugActiveGroup, NewProperty, false))
	{
		UE_LOG(LogTemp, Log, TEXT("[DebugInput] Group %s -> %d"),
			*JamPuzzleUtils::GetGroupSymbolText(DebugActiveGroup), static_cast<int32>(NewProperty));
	}
}

void AJamPuzzlePlayerController::DebugSelectRed()
{
	DebugApplyProperty(EPuzzleProperty::Red);
}

void AJamPuzzlePlayerController::DebugSelectBlue()
{
	DebugApplyProperty(EPuzzleProperty::Blue);
}

void AJamPuzzlePlayerController::DebugSelectGreen()
{
	DebugApplyProperty(EPuzzleProperty::Green);
}

void AJamPuzzlePlayerController::DebugCycleGroup()
{
	const int32 NextIndex = (JamPuzzleUtils::GetGroupIndex(DebugActiveGroup) + 1) % 3;
	DebugActiveGroup = static_cast<EPuzzleGroup>(NextIndex);
	UE_LOG(LogTemp, Log, TEXT("[DebugInput] Active Debug Group: %s"),
		*JamPuzzleUtils::GetGroupSymbolText(DebugActiveGroup));
}

void AJamPuzzlePlayerController::DebugSwitchMap()
{
	const FString CurrentMap = UGameplayStatics::GetCurrentLevelName(this, true);
	const FName TargetMap = CurrentMap.Contains(TEXT("L_PersistenceTest"))
		? FName(TEXT("L_GameplayTest"))
		: DebugTransitionMapName;

	if (!TargetMap.IsNone())
	{
		UE_LOG(LogTemp, Log, TEXT("[DebugInput] Opening transition map: %s (from %s)"), *TargetMap.ToString(), *CurrentMap);
		UGameplayStatics::OpenLevel(this, TargetMap);
	}
}
#endif
