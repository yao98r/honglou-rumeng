using UnrealBuildTool;
public class Honglou : ModuleRules
{
    public Honglou(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        if (target.Configuration != UnrealTargetConfiguration.Shipping) PrivateDependencyModuleNames.Add("MovieSceneCapture");
        if (target.Platform == UnrealTargetPlatform.Win64) PublicSystemLibraries.Add("bcrypt.lib");
        CppStandard = CppStandardVersion.Cpp20;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "Json", "Slate", "SlateCore"
        });
        PrivateDependencyModuleNames.AddRange(new string[] {
            "RenderCore", "RHI", "MediaAssets", "Media", "AudioMixer", "MeshDescription", "StaticMeshDescription", "Projects", "UMG", "ImageCore", "ImageWrapper", "DeveloperSettings"
        });
    }
}
