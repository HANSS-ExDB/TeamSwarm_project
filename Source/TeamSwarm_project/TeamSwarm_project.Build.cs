// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class TeamSwarm_project : ModuleRules
{
	public TeamSwarm_project(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG" });
    }
}
