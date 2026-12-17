// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class NineHeavensRPG : ModuleRules
{
	public NineHeavensRPG(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore"
		});

		// 允许在模块内跨子目录 include（如 #include "Characters/..." "Systems/..."）。
		// 把模块根与各个子目录都加入公开 include 搜索路径。
		// 用字符串拼接避免依赖 System.IO.Path 在不同 .NET SDK 下的引用差异。
		string Sep = System.IO.Path.DirectorySeparatorChar.ToString();
		PublicIncludePaths.Add(ModuleDirectory);
		PublicIncludePaths.Add(ModuleDirectory + Sep + "Characters");
		PublicIncludePaths.Add(ModuleDirectory + Sep + "Components");
		PublicIncludePaths.Add(ModuleDirectory + Sep + "Combat");
		PublicIncludePaths.Add(ModuleDirectory + Sep + "Systems");
		PublicIncludePaths.Add(ModuleDirectory + Sep + "Data");
		PublicIncludePaths.Add(ModuleDirectory + Sep + "UI");
	}
}
