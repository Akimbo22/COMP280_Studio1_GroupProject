using UnrealBuildTool;
using System.Collections.Generic;

public class Studio1GroupProjectEditorTarget : TargetRules
{
    public Studio1GroupProjectEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7; // Preserve source include order during 5.8 migration.
        ExtraModuleNames.Add("Studio1GroupProject");
    }
}
