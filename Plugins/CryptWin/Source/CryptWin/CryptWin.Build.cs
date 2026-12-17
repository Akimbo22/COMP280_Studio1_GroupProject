using UnrealBuildTool;

public class CryptWin : ModuleRules
{
    public CryptWin(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore"
        });
    }
}
