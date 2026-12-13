// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class JamStarter : ModuleRules
{
	public JamStarter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "MediaAssets", "AssetRegistry", "LevelSequence", "MovieScene", "MovieSceneTracks", "CinematicCamera" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
	}
}
