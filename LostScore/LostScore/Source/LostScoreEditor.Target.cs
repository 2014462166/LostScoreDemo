using UnrealBuildTool;

public class LostScoreEditorTarget : TargetRules
{
    public LostScoreEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("LostScore");
    }
}
