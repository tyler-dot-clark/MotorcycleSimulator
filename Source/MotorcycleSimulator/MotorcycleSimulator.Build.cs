// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using UnrealBuildTool;

public class MotorcycleSimulator : ModuleRules
{
	public MotorcycleSimulator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		PrivateDependencyModuleNames.AddRange(new string[] { "MoviePlayer", "ApplicationCore", "Json", "Slate", "SlateCore", "ProceduralMeshComponent", "AudioExtensions", "MeshDescription", "StaticMeshDescription", "RHI", "RenderCore" });
		PrivateDependencyModuleNames.Add("ImageWrapper");
		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.Add("CountyShade");
		}
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.AddRange(new[] { "bcrypt.lib", "dinput8.lib", "dxguid.lib", "user32.lib" });
		}
	}
}
