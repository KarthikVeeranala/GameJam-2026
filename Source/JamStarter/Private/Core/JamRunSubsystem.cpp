#include "Core/JamRunSubsystem.h"

void UJamRunSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetRunState();
}

void UJamRunSubsystem::Deinitialize()
{
	OnGroupPropertyChanged.Clear();
	OnManipulationPointsChanged.Clear();
	Super::Deinitialize();
}

EPuzzleProperty UJamRunSubsystem::GetGroupProperty(EPuzzleGroup Group) const
{
	const int32 Index = JamPuzzleUtils::GetGroupIndex(Group);
	if (Index >= 0 && Index < NumGroups)
	{
		return GroupProperties[Index];
	}
	return EPuzzleProperty::Neutral;
}

bool UJamRunSubsystem::TryChangeGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty)
{
	if (!JamPuzzleUtils::IsSelectableProperty(NewProperty))
	{
		return false;
	}

	const int32 Index = JamPuzzleUtils::GetGroupIndex(Group);
	if (Index < 0 || Index >= NumGroups)
	{
		return false;
	}

	const EPuzzleProperty OldProperty = GroupProperties[Index];
	if (OldProperty == NewProperty)
	{
		return false;
	}

	if (ManipulationPoints < PrototypeChangeCost)
	{
		return false;
	}

	const int32 OldBalance = ManipulationPoints;
	ManipulationPoints -= PrototypeChangeCost;
	GroupProperties[Index] = NewProperty;

	OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	OnGroupPropertyChanged.Broadcast(Group, OldProperty, NewProperty);
	return true;
}

void UJamRunSubsystem::SetCurrentRoomIndex(int32 NewRoomIndex)
{
	CurrentRoomIndex = FMath::Max(0, NewRoomIndex);
}

void UJamRunSubsystem::ResetRunState()
{
	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		GroupProperties[Index] = EPuzzleProperty::Neutral;
	}
	ManipulationPoints = DefaultStartingPoints;
	CurrentRoomIndex = 0;
}

#if !UE_BUILD_SHIPPING
bool UJamRunSubsystem::DebugSetGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty, bool bAllowNeutral)
{
	if (!bAllowNeutral && !JamPuzzleUtils::IsSelectableProperty(NewProperty))
	{
		return false;
	}

	const int32 Index = JamPuzzleUtils::GetGroupIndex(Group);
	if (Index < 0 || Index >= NumGroups)
	{
		return false;
	}

	const EPuzzleProperty OldProperty = GroupProperties[Index];
	if (OldProperty == NewProperty)
	{
		return false;
	}

	GroupProperties[Index] = NewProperty;
	OnGroupPropertyChanged.Broadcast(Group, OldProperty, NewProperty);
	return true;
}

void UJamRunSubsystem::DebugSetManipulationPoints(int32 NewPoints)
{
	const int32 OldBalance = ManipulationPoints;
	ManipulationPoints = FMath::Max(0, NewPoints);
	if (OldBalance != ManipulationPoints)
	{
		OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	}
}
#endif
