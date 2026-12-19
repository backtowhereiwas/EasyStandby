using UnrealBuildTool;
public class EasyStandby : ModuleRules {
 public EasyStandby(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","FactoryGame","SML","InputCore","EnhancedInput","Slate","SlateCore"});
  if(Target.bBuildEditor) PrivateDependencyModuleNames.Add("AssetRegistry");
 }
}
