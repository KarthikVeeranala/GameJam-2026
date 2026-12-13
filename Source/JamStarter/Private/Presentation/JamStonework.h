#pragma once

#include "CoreMinimal.h"
#include "Core/JamPuzzleTypes.h"

class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
class USceneComponent;
class UStaticMeshComponent;

// Runtime-only stonework. Distances are in cm in the actor's X/Z facade plane.
namespace JamStone
{
	bool IsCampaign(const UObject* Context);
	void DressChamber(UWorld& World);
	void DressGate(USceneComponent* Leaf, FVector Size);
	void DressPlate(USceneComponent* Root, FVector Size, EPressurePlateMode Mode);

	struct FArtifact
	{
		bool Build(UStaticMeshComponent* Body, FVector Size, EPuzzleGroup Group, bool bLockable);
		void SetProperty(EPuzzleProperty Property, FLinearColor Tint, bool bLocked);

	private:
		FVector Dimensions = FVector::ZeroVector;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Channels;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Rim;
		TWeakObjectPtr<UMaterialInstanceDynamic> ChannelMaterial;
		TOptional<EPuzzleProperty> LastProperty;
	};
}

