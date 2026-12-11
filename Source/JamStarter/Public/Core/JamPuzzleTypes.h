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
	AlreadyHolding UMETA(DisplayName = "Already Holding a Block")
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

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	EPuzzleProperty PreviewProperty = EPuzzleProperty::Red;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	int32 PointCost = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Manipulation|Preview")
	int32 AffectedLivingBlockCount = 0;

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
	Custom UMETA(DisplayName = "Room Failed")
};

/** Independent lock sources that disable gameplay manipulation without clobbering each other. */
enum class EManipulationLockReason : uint8
{
	None = 0,
	CameraOverview = 1 << 0,
	WallStairwell = 1 << 1,
	Paused = 1 << 2,
	RoomFailed = 1 << 3,
	RoomTransition = 1 << 4,
	CampaignComplete = 1 << 5,
	External = 1 << 6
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
	FString HintText;

	UPROPERTY(BlueprintReadOnly, Category = "Wall Stairwell")
	FVector DoorwayWorldLocation = FVector::ZeroVector;
};

namespace JamPuzzleUtils
{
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
			return TEXT("Insufficient Points");
		case EManipulationRejectionReason::InvalidForAction:
			return TEXT("Invalid for Action");
		case EManipulationRejectionReason::AlreadyHolding:
			return TEXT("Release Held Block First");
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
