using UnrealBuildTool;

public class GlowtrailEditorTarget : TargetRules
{
    public GlowtrailEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("Glowtrail");
    }
}
