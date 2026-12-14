#pragma once

#include "CoreMinimal.h"
#include "JamPuzzleTypes.generated.h"

/** Mutually exclusive physical/gameplay states of a universal puzzle block. */
UENUM(BlueprintType)
enum class EPuzzleProperty : uint8
{
	/** Initial unassigned state (Grey). Not selectable during normal manipulation. */
	Neutral UMETA(DisplayName = "Neutral (Grey)"),
	/** Destructible state (Red). Individual instance destruction on top contact or prototype wall interact. */
	Red UMETA(DisplayName = "Red (Destructible)"),
	/** Standable state (Blue). Provides stable top walking/jumping support. */
	Blue UMETA(DisplayName = "Blue (Standable)"),
	/** Movable state (Green). Eligible for laser-directed planar repositioning (Sprint 1B). */
	Green UMETA(DisplayName = "Green (Movable)")
};

/** Bitmask flags controlling per-room availability or per-block permanent locking of selectable properties. */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EPuzzlePropertyMask : uint8
{
	None = 0 UMETA(Hidden),
	Red = 1 << 0 UMETA(DisplayName = "Red"),
	Blue = 1 << 1 UMETA(DisplayName = "Blue"),
	Green = 1 << 2 UMETA(DisplayName = "Green")
};
ENUM_CLASS_FLAGS(EPuzzlePropertyMask);

/** Immutable permanent linked-group identities shared across rooms. */
UENUM(BlueprintType)
enum class EPuzzleGroup : uint8
{
	X UMETA(DisplayName = "X"),
	Triangle UMETA(DisplayName = "Triangle"),
	Circle UMETA(DisplayName = "Circle")
};

/** Reason why a manipulation preview, target, or action is blocked or free/invalid. */
UENUM(BlueprintType)
enum class EManipulationRejectionReason : uint8
{
	None UMETA(DisplayName = "Valid"),
	NoTarget UMETA(DisplayName = "No Target"),
	OutOfRange UMETA(DisplayName = "Out of Range"),
	BlockedLOS UMETA(DisplayName = "Line of Sight Blocked"),
	SameProperty UMETA(DisplayName = "Already Active Property"),
	NonSelectableProperty UMETA(DisplayName = "Non-Selectable Property"),
	InsufficientPoints UMETA(DisplayName = "Insufficient Manipulation Points"),
	InvalidForAction UMETA(DisplayName = "Invalid Property for Action"),
	AlreadyHolding UMETA(DisplayName = "Already Holding a Block"),
	PropertyUnavailable UMETA(DisplayName = "Property Locked by Progression")
};

class APropertyBlock;

/** Read-only snapshot describing the active manipulation preview for HUD display. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FManipulationPreviewState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	TObjectPtr<APropertyBlock> TargetBlock = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EPuzzleGroup TargetGroup = EPuzzleGroup::X;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EPuzzleProperty CurrentProperty = EPuzzleProperty::Neutral;

	/** Authoritative group property from UJamRunSubsystem (matches CurrentProperty for unlocked targets). */
	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EPuzzleProperty GroupProperty = EPuzzleProperty::Neutral;

	/** Individual effective property of the targeted block instance (differs from GroupProperty when locked). */
	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EPuzzleProperty TargetEffectiveProperty = EPuzzleProperty::Neutral;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	bool bIsTargetLocked = false;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EPuzzleProperty TargetLockedProperty = EPuzzleProperty::Neutral;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EPuzzleProperty PreviewProperty = EPuzzleProperty::Red;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	int32 PointCost = 0;

	/** Living unlocked blocks that will actually transform (same value as UnlockedAffectedBlockCount). */
	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	int32 AffectedLivingBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	int32 UnlockedAffectedBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	int32 LockedUnaffectedBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	int32 NewlyLockingBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	bool bHasDirectTarget = false;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	bool bTargetValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	bool bIsValidChange = false;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EManipulationRejectionReason RejectionReason = EManipulationRejectionReason::NoTarget;
};

/** High-level runtime lifecycle state of the active puzzle room / campaign run. */
UENUM(BlueprintType)
enum class ERoomLifecycleState : uint8
{
	Playing UMETA(DisplayName = "Playing"),
	Paused UMETA(DisplayName = "Paused"),
	Failed UMETA(DisplayName = "Failed"),
	Completed UMETA(DisplayName = "Completed"),
	CampaignCompleted UMETA(DisplayName = "Campaign Completed")
};

/** Explicit cause of room failure (Zero manipulation points alone is NEVER a failure reason). */
UENUM(BlueprintType)
enum class ERoomFailureReason : uint8
{
	None UMETA(DisplayName = "None"),
	FellOutOfBounds UMETA(DisplayName = "Fell Into Hazard Pit"),
	HazardTriggered UMETA(DisplayName = "Hazard Triggered"),
	OutOfManipulationPoints UMETA(DisplayName = "Out of Resonance Energy"),
	Custom UMETA(DisplayName = "Room Failed")
};

/** Independent lock sources that disable gameplay manipulation without clobbering each other. */
enum class EManipulationLockReason : uint16
{
	None = 0,
	CameraOverview = 1 << 0,
	WallStairwell = 1 << 1,
	Paused = 1 << 2,
	RoomFailed = 1 << 3,
	RoomTransition = 1 << 4,
	CampaignComplete = 1 << 5,
	External = 1 << 6,
	TutorialModal = 1 << 7,
	Cinematic = 1 << 8,
	MechanismReveal = 1 << 9
};
ENUM_CLASS_FLAGS(EManipulationLockReason);

/** Authoritative metadata entry describing one room in a configurable campaign sequence. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FRoomCampaignEntry
{
	GENERATED_BODY()

	/** Level package/map name loaded via OpenLevel (e.g. L_ArchitecturePrototype). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign")
	FName MapName = NAME_None;

	/** Stable room identifier for analytics, snapshots, and validation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign")
	FName RoomId = NAME_None;

	/** Player-facing room title shown on HUD/transition cards. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign")
	FText RoomDisplayName;

	/** Player-facing objective summary shown on HUD for this room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign")
	FText RoomObjective;

	/** Optional efficiency/completion points awarded once when this room is cleared. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign", meta = (ClampMin = "0"))
	int32 CompletionRewardPoints = 0;

	/** Bitmask of selectable properties unlocked for player manipulation in this room (defaults to Red|Blue|Green). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign", meta = (Bitmask, BitmaskEnum = "/Script/JamStarter.EPuzzlePropertyMask"))
	uint8 AllowedPropertiesMask = static_cast<uint8>(EPuzzlePropertyMask::Red) | static_cast<uint8>(EPuzzlePropertyMask::Blue) | static_cast<uint8>(EPuzzlePropertyMask::Green);

	/** Optional introductory tutorial definition ID triggered automatically on first entry into this room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Campaign|Tutorial")
	FName EntryTutorialId = NAME_None;
};

/** Structured event payload emitted whenever a group property transaction succeeds. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FManipulationCommittedInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	EPuzzleGroup Group = EPuzzleGroup::X;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	EPuzzleProperty OldProperty = EPuzzleProperty::Neutral;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	EPuzzleProperty NewProperty = EPuzzleProperty::Red;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	int32 AffectedLivingBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	int32 UnlockedAffectedBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	int32 LockedUnaffectedBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	int32 NewlyLockedBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	TArray<FName> NewlyLockedBlockIds;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Transaction")
	int32 PointsSpent = 0;
};

/** Contextual HUD prompt state and eligible doorway world position for wall stairwells. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FWallStairwellPromptState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Wall Stairwell")
	bool bHasPrompt = false;

	UPROPERTY(BlueprintReadOnly, Category = "Wall Stairwell")
	bool bIsTraversing = false;

	UPROPERTY(BlueprintReadOnly, Category = "Wall Stairwell")
	bool bIsAvailable = true;

	UPROPERTY(BlueprintReadOnly, Category = "Wall Stairwell")
	FString HintText;

	UPROPERTY(BlueprintReadOnly, Category = "Wall Stairwell")
	FVector DoorwayWorldLocation = FVector::ZeroVector;
};

/** Activation rules supported by reusable APuzzlePressurePlate instances. */
UENUM(BlueprintType)
enum class EPressurePlateMode : uint8
{
	/** Active while at least one eligible living Green block physically occupies the plate. */
	Hold UMETA(DisplayName = "Hold (Green Block Only)"),
	/** Latches permanently active for the room attempt when occupied by player or Green block. */
	Latch UMETA(DisplayName = "Latch (Player or Green)"),
	/** Activates timed countdown on eligible Green block entry/first Green transition; requires physical exit to rearm. */
	Timed UMETA(DisplayName = "Timed (Green Block Only)")
};

/** Multi-input logical combination rule for mechanism receivers. */
UENUM(BlueprintType)
enum class EMechanismConditionMode : uint8
{
	/** Mechanism activates only when ALL configured input pressure plates are active. */
	AllActive UMETA(DisplayName = "AND (All Active)"),
	/** Mechanism activates when AT LEAST ONE configured input pressure plate is active. */
	AnyActive UMETA(DisplayName = "OR (Any Active)")
};

/** Physical/obstruction state of an AMechanicalGateActor. */
UENUM(BlueprintType)
enum class EMechanismGateState : uint8
{
	Closed UMETA(DisplayName = "Closed"),
	Opening UMETA(DisplayName = "Opening"),
	Open UMETA(DisplayName = "Open"),
	Closing UMETA(DisplayName = "Closing"),
	ClosingBlocked UMETA(DisplayName = "Closing Blocked (Obstructed)")
};

/** UI/HUD snapshot of a pressure plate's current activation & timer state. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FPressurePlateStateInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Pressure Plate")
	FName PlateId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Pressure Plate")
	EPressurePlateMode Mode = EPressurePlateMode::Hold;

	UPROPERTY(BlueprintReadOnly, Category = "Pressure Plate")
	bool bIsActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Pressure Plate")
	float RemainingTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Pressure Plate")
	float Duration = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Pressure Plate")
	int32 OccupyingBlockCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Pressure Plate")
	bool bPlayerOccupying = false;
};

/** Trigger condition taxonomy for progressive mechanic introductions. */
UENUM(BlueprintType)
enum class ETutorialTriggerCondition : uint8
{
	Manual UMETA(DisplayName = "Manual"),
	OnRoomEntered UMETA(DisplayName = "On Room Entered"),
	OnPropertyUnlocked UMETA(DisplayName = "On Property Unlocked"),
	OnPropertyLocked UMETA(DisplayName = "On Property Locked"),
	TriggerVolume UMETA(DisplayName = "Environmental Trigger Volume")
};

class UUserWidget;

/** Data-driven mechanic introduction / tutorial definition with optional video & animated widget hooks. */
USTRUCT(BlueprintType)
struct JAMSTARTER_API FTutorialDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	FName TutorialId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	FText DisplayTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	FText ExplanationText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	FText InputInstructions;

	/** Optional looping gameplay video/media asset reference (soft reference avoids runtime Media module lock-in). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial|Media")
	TSoftObjectPtr<UObject> OptionalMediaAsset;

	/** Optional animated UMG demonstration widget class supplied by production UI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial|Media")
	TSoftClassPtr<UUserWidget> OptionalAnimatedWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	ETutorialTriggerCondition TriggerCondition = ETutorialTriggerCondition::TriggerVolume;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	bool bAllowReplay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	bool bPauseGameplayWhileDisplayed = true;
};

namespace JamPuzzleUtils
{
	inline constexpr uint8 AllPropertiesMask =
		static_cast<uint8>(EPuzzlePropertyMask::Red) |
		static_cast<uint8>(EPuzzlePropertyMask::Blue) |
		static_cast<uint8>(EPuzzlePropertyMask::Green);

	inline constexpr uint8 BlueOnlyPropertiesMask = static_cast<uint8>(EPuzzlePropertyMask::Blue);

	inline constexpr uint8 BlueAndRedPropertiesMask =
		static_cast<uint8>(EPuzzlePropertyMask::Blue) |
		static_cast<uint8>(EPuzzlePropertyMask::Red);

	inline uint8 PropertyToMaskBit(EPuzzleProperty Property)
	{
		switch (Property)
		{
		case EPuzzleProperty::Red:
			return static_cast<uint8>(EPuzzlePropertyMask::Red);
		case EPuzzleProperty::Blue:
			return static_cast<uint8>(EPuzzlePropertyMask::Blue);
		case EPuzzleProperty::Green:
			return static_cast<uint8>(EPuzzlePropertyMask::Green);
		case EPuzzleProperty::Neutral:
		default:
			return 0;
		}
	}

	inline bool IsPropertyInMask(uint8 Mask, EPuzzleProperty Property)
	{
		const uint8 Bit = PropertyToMaskBit(Property);
		return Bit != 0 && (Mask & Bit) != 0;
	}

	inline EPuzzleProperty GetFirstAllowedProperty(uint8 Mask)
	{
		if (IsPropertyInMask(Mask, EPuzzleProperty::Blue))
		{
			return EPuzzleProperty::Blue;
		}
		if (IsPropertyInMask(Mask, EPuzzleProperty::Red))
		{
			return EPuzzleProperty::Red;
		}
		if (IsPropertyInMask(Mask, EPuzzleProperty::Green))
		{
			return EPuzzleProperty::Green;
		}
		return EPuzzleProperty::Neutral;
	}

	inline int32 GetGroupIndex(EPuzzleGroup Group)
	{
		return static_cast<int32>(Group);
	}

	inline bool IsSelectableProperty(EPuzzleProperty Property)
	{
		return Property != EPuzzleProperty::Neutral;
	}

	inline FString GetPropertyDisplayText(EPuzzleProperty Property)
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

	inline FString GetRejectionDisplayText(EManipulationRejectionReason Reason)
	{
		switch (Reason)
		{
		case EManipulationRejectionReason::None:
			return TEXT("Ready");
		case EManipulationRejectionReason::NoTarget:
			return TEXT("No Target");
		case EManipulationRejectionReason::OutOfRange:
			return TEXT("Out of Range");
		case EManipulationRejectionReason::BlockedLOS:
			return TEXT("Blocked LOS");
		case EManipulationRejectionReason::SameProperty:
			return TEXT("Same Property (Cost: 0)");
		case EManipulationRejectionReason::NonSelectableProperty:
			return TEXT("Non-Selectable Property");
		case EManipulationRejectionReason::InsufficientPoints:
			return TEXT("Insufficient Resonance Energy — Move/Break existing blocks or press [R] Retry");
		case EManipulationRejectionReason::InvalidForAction:
			return TEXT("Invalid for Action");
		case EManipulationRejectionReason::AlreadyHolding:
			return TEXT("Release Held Block First");
		case EManipulationRejectionReason::PropertyUnavailable:
			return TEXT("Property Locked (Progress Further)");
		default:
			return TEXT("Unavailable");
		}
	}

	inline FString GetGroupSymbolText(EPuzzleGroup Group)
	{
		switch (Group)
		{
		case EPuzzleGroup::X:
			return TEXT("X");
		case EPuzzleGroup::Triangle:
			return TEXT("T");
		case EPuzzleGroup::Circle:
			return TEXT("O");
		default:
			return TEXT("?");
		}
	}
}
