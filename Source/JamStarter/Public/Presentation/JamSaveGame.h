#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Presentation/JamPresentationTypes.h"
#include "JamSaveGame.generated.h"

/**
 * Versioned campaign progress & room-entry snapshot persistence.
 * Kept strictly separate from replay records and user settings.
 */
UCLASS()
class JAMSTARTER_API UJamCampaignSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save")
	int32 SaveVersion = 2;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	bool bHasActiveCampaign = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	bool bHasCompletedCampaign = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	bool bHasWatchedOpeningCinematic = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	int32 CurrentRoomIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	FName CurrentRoomId = NAME_None;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	FName CurrentMapName = NAME_None;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	int32 CampaignManipulationPoints = 10;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	TArray<EPuzzleProperty> RoomEntryGroupProperties;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	uint8 RoomEntryAllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	TArray<FName> UnlockedRoomIds;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	TArray<FName> CompletedRoomIds;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	TArray<FName> IntroducedTutorialIds;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Replay")
	TMap<FName, FJamRoomReplaySnapshot> RoomReplaySnapshots;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Replay")
	TMap<FName, int32> BestSpendPerRoom;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	float AccumulatedPlaySeconds = 0.0f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Save|Campaign")
	bool bDurationReliable = false;
};

/**
 * Persistent audio, display, and presentation preference settings.
 * Stored independently from campaign progression so resetting a journey never wipes user settings.
 */
UCLASS()
class JAMSTARTER_API UJamSettingsSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings")
	int32 SettingsVersion = 1;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MusicVolume = 0.65f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SFXVolume = 0.85f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AmbienceVolume = 0.70f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float UIVolume = 0.45f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Gameplay")
	bool bTutorialsEnabled = true;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Presentation")
	bool bCutscenesEnabled = true;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Accessibility")
	bool bReducedCameraEffects = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Display")
	int32 WindowModeIndex = 1; // 0=Fullscreen, 1=WindowedFullscreen, 2=Windowed

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Display")
	int32 ResolutionX = 1920;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Display")
	int32 ResolutionY = 1080;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Display")
	int32 QualityPreset = 2; // 0=Low, 1=Medium, 2=High, 3=Epic

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Settings|Display")
	int32 MaxFPS = 60; // 0=Unlimited, 30, 60, 120
};
