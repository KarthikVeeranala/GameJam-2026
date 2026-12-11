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
