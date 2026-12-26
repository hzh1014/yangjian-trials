// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class YangJian : ModuleRules
{
    public YangJian(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "EnhancedInput", "Slate", "SlateCore", "UMG", "ProceduralMeshComponent" });
    }
}
