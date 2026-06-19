// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

using UnrealBuildTool;

public class DanzmannAbilities : ModuleRules
{
	public DanzmannAbilities(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"DanzmannInput",
				"EnhancedInput",
				"GameplayAbilities"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"GameplayTags",
				"GameplayTasks",
			}
		);
	}
}
