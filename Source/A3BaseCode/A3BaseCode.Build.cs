// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class A3BaseCode : ModuleRules
{
	public A3BaseCode(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Niagara" });
	}
}
