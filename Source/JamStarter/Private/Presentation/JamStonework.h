#pragma once

#include "CoreMinimal.h"
#include "Core/JamPuzzleTypes.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;

// Runtime-only stonework. Distances are in cm in the actor's X/Z facade plane.
namespace JamStone
{
	bool IsCampaign(const UObject* Context);
	bool UseCarvedStoneVisuals(const UObject* Context);
	void DressChamber(UWorld& World);
	void DressGate(USceneComponent* Leaf, FVector Size);
	void DressPlate(USceneComponent* Root, FVector Size, EPressurePlateMode Mode);

	struct FArtifact
	{
		bool Build(UStaticMeshComponent* Body, FVector Size, EPuzzleGroup Group, bool bLockable);
		void SetProperty(
			EPuzzleProperty Property,
			FLinearColor Tint,
			bool bLocked,
			FLinearColor PreviewHighlightColor = FLinearColor::Black,
			float PreviewHighlightStrength = 0.0f);
		void SetVisible(bool bVisible);

	private:
		FVector Dimensions = FVector::ZeroVector;
		TWeakObjectPtr<UInstancedStaticMeshComponent> CarvedTiles;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Channels;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Rim;
		TWeakObjectPtr<UMaterialInstanceDynamic> CarvedMaterial;
		TWeakObjectPtr<UMaterialInstanceDynamic> ChannelMaterial;
		TOptional<EPuzzleProperty> LastProperty;
		bool bUseCarvedTiles = false;
	};
}
