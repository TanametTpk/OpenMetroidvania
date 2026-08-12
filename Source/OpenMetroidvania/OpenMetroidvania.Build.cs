// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class OpenMetroidvania : ModuleRules
{
	public OpenMetroidvania(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"DeveloperSettings",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"LevelSequence",
			"MovieScene",
			"UMG",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"OpenMetroidvania",
			"OpenMetroidvania/CombatSystem",
			"OpenMetroidvania/CombatSystem/Animation",
			"OpenMetroidvania/CombatSystem/Components",
			"OpenMetroidvania/CombatSystem/UI",
			"OpenMetroidvania/DialogueSystem",
			"OpenMetroidvania/TriggerSystem",
			"OpenMetroidvania/TriggerSystem/Fragments",
			"OpenMetroidvania/Variant_Platforming",
			"OpenMetroidvania/Variant_Platforming/Animation",
			"OpenMetroidvania/Variant_Combat",
			"OpenMetroidvania/Variant_Combat/AI",
			"OpenMetroidvania/Variant_Combat/Animation",
			"OpenMetroidvania/Variant_Combat/Gameplay",
			"OpenMetroidvania/Variant_Combat/Interfaces",
			"OpenMetroidvania/Variant_Combat/UI",
			"OpenMetroidvania/Variant_SideScrolling",
			"OpenMetroidvania/Variant_SideScrolling/AI",
			"OpenMetroidvania/Variant_SideScrolling/Combat",
			"OpenMetroidvania/Variant_SideScrolling/Combat/Boss",
			"OpenMetroidvania/Variant_SideScrolling/Combat/AI",
			"OpenMetroidvania/Variant_SideScrolling/Gameplay",
			"OpenMetroidvania/Variant_SideScrolling/Interfaces",
			"OpenMetroidvania/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
