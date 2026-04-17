using UnrealBuildTool;

public class NvimSourceCodeAccess : ModuleRules
{
    public NvimSourceCodeAccess(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "DesktopPlatform",
            "DeveloperSettings",
            "Projects",
            "SourceCodeAccess",
            "Slate",
            "SlateCore"
        });
    }
}
