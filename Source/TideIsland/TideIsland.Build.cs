using UnrealBuildTool;

public class TideIsland : ModuleRules
{
    public TideIsland(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent" });
        PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "UMG", "AudioMixer", "ImageWrapper", "RenderCore", "RHI", "Projects", "Json", "JsonUtilities" });
    }
}
