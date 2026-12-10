// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class gewushanhe : ModuleRules
{
	public gewushanhe(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "Json", "JsonUtilities", "GwsFormula" });

		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// SciCore: pure standard-C++ calculation libraries (zero UE dependency).
		// Header-only core; UE side uses them for numerical decisions.
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "../../ThirdParty/SciCore"));

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
