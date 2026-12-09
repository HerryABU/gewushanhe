using UnrealBuildTool;

public class GwsFormula : ModuleRules
{
	public GwsFormula(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// MicroTeX 使用异常；UE 默认关异常，必须显式打开
		bEnableExceptions = true;
		// MicroTeX 依赖各 .cpp 的静态初始化顺序，禁止 unity 合并
		bUseUnity = false;
		bUseRTTI = true;
		// 上游 CMake 在 MSVC 分支里的兼容定义
		PublicDefinitions.Add("_HAS_STD_BYTE=0");
		PublicIncludePaths.Add(ModuleDirectory + "/Private/MicroTeX");

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "Slate", "SlateCore", "Projects"
		});
	}
}
