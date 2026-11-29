// Copyright Epic Games, Inc. All Rights Reserved.

using System.IO;
using UnrealBuildTool;

public class TeamSwarm_project : ModuleRules
{
	public TeamSwarm_project(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "GameplayTags" , "AIModule" });

        // 하위 폴더들을 공용 인클루드 경로로 등록 (파일명만으로 #include 가능)
        PublicIncludePaths.AddRange(new string[] {
            ModuleDirectory,
            Path.Combine(ModuleDirectory, "DataTypes"),
            Path.Combine(ModuleDirectory, "Interfaces"),
            Path.Combine(ModuleDirectory, "DataAssets/Monsters_DA"),
            Path.Combine(ModuleDirectory, "MonsterCharacters")
        });

    }
}
