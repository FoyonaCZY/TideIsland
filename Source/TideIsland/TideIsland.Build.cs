using UnrealBuildTool;

public class TideIsland : ModuleRules
{
    public TideIsland(ReadOnlyTargetRules Target) : base(Target)
    {
        // An own small precompiled header. With the engine's shared one every compiler asks for two and a half gigabytes, and only one runs at a time.
        PCHUsage = PCHUsageMode.NoSharedPCHs;
        PrivatePCHHeaderFile = "TideIslandPCH.h";
        PrivateIncludePaths.Add(ModuleDirectory);
        bUseUnity = false;
        // The picture harness, the scripted playthroughs and the shortcut commands. A shipping build leaves them out,
        // unless it is made to be checked: TIDE_REVIEW=1.
        bool Tools = Target.Configuration != UnrealTargetConfiguration.Shipping || System.Environment.GetEnvironmentVariable("TIDE_REVIEW") == "1";
        PublicDefinitions.Add("TIDE_TOOLS=" + (Tools ? "1" : "0"));
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent" });
        PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "UMG", "AudioMixer", "AudioExtensions", "ImageWrapper", "RenderCore", "RHI", "Projects", "Json", "JsonUtilities", "MeshDescription", "StaticMeshDescription", "ImageCore" });
    }
}
