// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class WrongBody : ModuleRules
{
	public WrongBody(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"OnlineSubsystem",
			"OnlineSubsystemUtils",
			"NetCore",
			"UMG",
			"Slate",
			"SlateCore",
			"Niagara",
			"Water",
			"Landscape",
			"RenderCore",
			"RHI"
		});

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] {
				"UnrealEd",
				"LandscapeEditor",
				"NiagaraEditor",
				"WaterEditor",
				"AssetTools"
			});
		}
	}
}
