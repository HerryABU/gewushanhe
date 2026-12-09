using UnrealBuildTool;

public class GwsFormula : ModuleRules
{
	public GwsFormula(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// MicroTeX 使用异常；UE 默认关异常，必须显式打开
		bEnableExceptions = true;
		// MicroTeX 内部用 dynamic_pointer_cast；只给本模块开 RTTI
		bUseRTTI = true;
		// 上游 CMake 在 MSVC 分支里的兼容定义
		PrivateDefinitions.Add("_HAS_STD_BYTE=0");
		PublicIncludePaths.Add(ModuleDirectory + "/Private/MicroTeX");

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "Slate", "SlateCore", "Projects"
		});
	}
}
