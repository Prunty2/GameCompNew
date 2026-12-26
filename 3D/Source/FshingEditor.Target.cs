using UnrealBuildTool;

public class FshingEditorTarget : TargetRules
{
  public FshingEditorTarget(TargetInfo target) : base(target)
  {
    Type = TargetType.Editor;
    DefaultBuildSettings = BuildSettingsVersion.Latest;
    IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
    ExtraModuleNames.Add("Fshing");
  }
}
