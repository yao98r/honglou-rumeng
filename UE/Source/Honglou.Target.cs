using UnrealBuildTool;
public class HonglouTarget : TargetRules
{
    public HonglouTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Honglou");
    }
}
