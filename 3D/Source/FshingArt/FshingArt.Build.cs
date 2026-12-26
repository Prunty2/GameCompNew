using UnrealBuildTool;

public class FshingArt : ModuleRules
{
  public FshingArt(ReadOnlyTargetRules target) : base(target)
  {
    PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
    PrivateDependencyModuleNames.AddRange(new[] {
      "Core", "CoreUObject", "Engine", "UnrealEd", "MeshDescription",
      "StaticMeshDescription", "AssetRegistry", "MaterialEditor"
    });
  }
}
