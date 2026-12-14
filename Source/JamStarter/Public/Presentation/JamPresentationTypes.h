#pragma once

#include "CoreMinimal.h"
#include "Core/JamPuzzleTypes.h"
#include "JamPresentationTypes.generated.h"

/** Musical progression sections mapped across Small Beginnings. */
UENUM(BlueprintType)
enum class EJamMusicSection : uint8
{
	None UMETA(DisplayName = "Silence"),
	MenuOpening UMETA(DisplayName = "Main Menu & Opening"),
	Chambers00_02 UMETA(DisplayName = "Chambers 00-02 (Early Exploration)"),
	Chambers03_07 UMETA(DisplayName = "Chambers 03-07 (Deep Exploration)"),
	EndingCredits UMETA(DisplayName = "Ending & Credits")
};

/** Presentation mode for the reusable full-screen cinematic/narrative overlay. */
UENUM(BlueprintType)
enum class EJamCinematicOverlayMode : uint8
{
	Hidden UMETA(DisplayName = "Hidden"),
	LiveSequence UMETA(DisplayName = "Live Camera & Subtitles"),
	OpeningTitle UMETA(DisplayName = "Opening Title"),
	ChapterIntro UMETA(DisplayName = "Chapter Introduction"),
	EndingTitle UMETA(DisplayName = "Ending Title")
};

/** High-level cinematic sequence classification driven by UJamCinematicSubsystem. */
UENUM(BlueprintType)
enum class EJamCinematicKind : uint8
{
	None UMETA(DisplayName = "None"),
	LorePrologue UMETA(DisplayName = "Fallen Civilization Lore Prologue"),
	Opening UMETA(DisplayName = "Opening Sequence"),
	ChapterIntro UMETA(DisplayName = "Chapter Introduction"),
	Ending UMETA(DisplayName = "Ending Finale")
};

/** Cosmetic skeletal animation pose overrides used during real-time cinematics. */
UENUM(BlueprintType)
enum class EJamCinematicBotPose : uint8
{
	Gameplay UMETA(DisplayName = "Normal Gameplay Locomotion"),
	Sitting UMETA(DisplayName = "Dormant Sitting"),
	Standing UMETA(DisplayName = "Awakening Stand Up"),
	Idle UMETA(DisplayName = "Calm Idle"),
	Walking UMETA(DisplayName = "Deliberate Walk"),
	Wave UMETA(DisplayName = "Curious Look / Wave"),
	Yes UMETA(DisplayName = "Subtle Affirmation Nod"),
	No UMETA(DisplayName = "Subtle Uncertain Shake")
};

/** Parameterized per-chamber establishing shot configuration (keeps puzzle maps unpolluted). */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FJamChapterCinematicConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	int32 ChapterIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	FName MapName = NAME_None;

	/** Total duration of the non-spoiling establishing shot + chapter title overlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	float IntroDurationSeconds = 3.8f;

	/** Offset from ARoomCameraActor Follow position at the start of the sweep (frames monumental architecture). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	FVector StartCameraOffset = FVector(-220.0f, 360.0f, 160.0f);

	/** Midpoint arc offset to create smooth depth reveal without exposing hidden puzzle routes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	FVector MidCameraOffset = FVector(-60.0f, 180.0f, 75.0f);

	/** Subtle FOV adjustment during the establishing camera move. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	float StartFOV = 41.0f;

	/** Protagonist pose held during the establishing sweep before returning to gameplay control. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	EJamCinematicBotPose BotPose = EJamCinematicBotPose::Idle;

	/** Optional authored LevelSequence asset executed cleanly in parallel with camera framing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic|Chapter")
	FSoftObjectPath LevelSequencePath;
};

/** Canonical chapter presentation metadata for Chambers 00-07. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FJamChapterPresentationEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	int32 ChapterIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FName RoomId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FName MapName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FText ChapterIndexText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FText ChapterTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FText NarrativeStage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FText ChapterLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FText EnvironmentalBeat;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	EJamMusicSection MusicSection = EJamMusicSection::Chambers00_02;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FString ThumbnailAssetPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	int32 DefaultCompletionRewardPoints = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	uint8 DefaultAllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Chapter")
	FName DefaultEntryTutorialId = NAME_None;
};

/** Recorded room-entry state used for safe Continue and isolated Select Chamber replay. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FJamRoomReplaySnapshot
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save|Snapshot")
	FName RoomId = NAME_None;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save|Snapshot")
	FName MapName = NAME_None;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save|Snapshot")
	int32 RoomIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save|Snapshot")
	int32 EntryPoints = 10;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save|Snapshot")
	TArray<EPuzzleProperty> EntryGroupProperties;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save|Snapshot")
	uint8 AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save|Snapshot")
	bool bIsValid = false;
};

/** Authoritative per-chamber completion energy breakdown for UI display. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FJamRoomEnergySummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 ChapterIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 TotalChapters = 8;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	FName RoomId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	FText ChapterIndexText;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	FText ChapterTitle;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 EntryEnergy = 10;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 ConsumedEnergy = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 RecoveredEnergy = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 CarriedForwardEnergy = 10;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	bool bIsReplay = false;
};

/** Authoritative campaign summary metrics for the ending Journey Complete screen. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FJamCampaignSummaryData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 ChambersCompleted = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 TotalChambers = 8;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	int32 RemainingEnergy = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	float ElapsedSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Presentation|Summary")
	bool bHasReliableDuration = false;
};

/** Approved Small Beginnings architectural & editorial color palette (sRGB-calibrated LinearColor). */
namespace JamPresentationPalette
{
	// Charcoal #171F24
	inline FLinearColor Charcoal(float Alpha = 0.94f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0x17, 0x1F, 0x24, 255));
		C.A = Alpha;
		return C;
	}

	// Charcoal Elevated #1E282E
	inline FLinearColor CharcoalElevated(float Alpha = 0.96f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0x1E, 0x28, 0x2E, 255));
		C.A = Alpha;
		return C;
	}

	// Ivory #E9DFC9
	inline FLinearColor Ivory(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0xE9, 0xDF, 0xC9, 255));
		C.A = Alpha;
		return C;
	}

	// Muted Ivory #B9B09E
	inline FLinearColor MutedIvory(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0xB9, 0xB0, 0x9E, 255));
		C.A = Alpha;
		return C;
	}

	// Antique Gold #C3AB7D
	inline FLinearColor AntiqueGold(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0xC3, 0xAB, 0x7D, 255));
		C.A = Alpha;
		return C;
	}

	// Slate Blue #8CA5B4
	inline FLinearColor SlateBlue(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0x8C, 0xA5, 0xB4, 255));
		C.A = Alpha;
		return C;
	}

	// Property Red #E76C64
	inline FLinearColor PropertyRed(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0xE7, 0x6C, 0x64, 255));
		C.A = Alpha;
		return C;
	}

	// Property Blue #64AFE0
	inline FLinearColor PropertyBlue(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0x64, 0xAF, 0xE0, 255));
		C.A = Alpha;
		return C;
	}

	// Property Green #65C995
	inline FLinearColor PropertyGreen(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0x65, 0xC9, 0x95, 255));
		C.A = Alpha;
		return C;
	}

	// Neutral Stone #9A9891
	inline FLinearColor PropertyNeutral(float Alpha = 1.0f)
	{
		FLinearColor C = FLinearColor::FromSRGBColor(FColor(0x9A, 0x98, 0x91, 255));
		C.A = Alpha;
		return C;
	}
}
