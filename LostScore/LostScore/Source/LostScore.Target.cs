using UnrealBuildTool;

public class LostScoreTarget : TargetRules
{
    public LostScoreTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("LostScore");
    }
}
