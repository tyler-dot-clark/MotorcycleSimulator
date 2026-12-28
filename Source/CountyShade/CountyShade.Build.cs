using UnrealBuildTool;

// Global shaders must register before the default game module starts.
public class CountyShade : ModuleRules
{
	public CountyShade(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.Add("Core");
		PrivateDependencyModuleNames.AddRange(new[] { "CoreUObject", "Engine", "RenderCore", "RHI", "Renderer" });
	}
}
