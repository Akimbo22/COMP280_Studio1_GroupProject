using UnrealBuildTool;
using System.IO;

public class Studio1GroupProject : ModuleRules
{
    public Studio1GroupProject(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AssetRegistry", "AIModule", "NavigationSystem", "StateTreeModule", "GameplayStateTreeModule", "UMG", "Slate", "SlateCore", "GameplayTasks", "GameplayTags" });
        PublicIncludePaths.Add(ModuleDirectory);
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Adventure"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Combat"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Combat/AI"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Combat/Animation"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Combat/Gameplay"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Combat/Interfaces"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Combat/UI"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Dungeon/AI"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Dungeon/Characters"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Dungeon/Combat"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Dungeon/Framework"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Dungeon/Interaction"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Platforming"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Platforming/Animation"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/SideScrolling"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/SideScrolling/AI"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/SideScrolling/Gameplay"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/SideScrolling/Interfaces"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/SideScrolling/UI"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/ThirdPerson"));
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/World/Actors"));
}
}
