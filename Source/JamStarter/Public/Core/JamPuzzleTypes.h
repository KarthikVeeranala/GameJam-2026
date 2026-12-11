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
