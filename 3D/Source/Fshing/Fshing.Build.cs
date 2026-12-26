using UnrealBuildTool;

public class Fshing : ModuleRules
{
  public Fshing(ReadOnlyTargetRules target) : base(target)
  {
    PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
    PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
    PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "ApplicationCore" });
  }
}
