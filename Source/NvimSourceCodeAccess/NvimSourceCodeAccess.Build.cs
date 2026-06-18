using UnrealBuildTool;

public class NvimSourceCodeAccess : ModuleRules
{
    public NvimSourceCodeAccess(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "SourceCodeAccess"
        });

        ShortName = "NvimSCA";
    }
}
