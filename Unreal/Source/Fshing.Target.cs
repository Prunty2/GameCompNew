using UnrealBuildTool;

public class FshingTarget : TargetRules
{
  public FshingTarget(TargetInfo target) : base(target)
  {
    Type = TargetType.Game;
    DefaultBuildSettings = BuildSettingsVersion.Latest;
    IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
    ExtraModuleNames.Add("Fshing");
  }
}
