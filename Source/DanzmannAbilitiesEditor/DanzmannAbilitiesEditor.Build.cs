// Copyright (C) 2026 Vicente Danzmann. All Rights Reserved.

using UnrealBuildTool;

public class DanzmannAbilitiesEditor : ModuleRules
{
    public DanzmannAbilitiesEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
	            "DanzmannAbilities",
                "Engine",
                "GameplayAbilities",
	            "UnrealEd"
            }
        );
    }
}
