// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SomeHorrorGame : ModuleRules
{
	public SomeHorrorGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "AIModule", "NavigationSystem", "GameplayTasks", "GameplayTags", "Engine", "InputCore", "EnhancedInput", "MediaAssets" });

		PublicDependencyModuleNames.Add("UMG");
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AIGraph", "BehaviorTreeEditor", "BlueprintEditorLibrary" });
		}

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
// Trap system includes native automation coverage.
