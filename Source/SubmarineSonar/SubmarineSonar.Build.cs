using UnrealBuildTool;

public class SubmarineSonar : ModuleRules
{
	public SubmarineSonar(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"PhysicsCore",
			"Niagara",
			"NiagaraCore",
			"NiagaraShader",
			"RenderCore",
			"RHI",
			"Projects"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore"
		});

		PublicIncludePaths.AddRange(new string[]
		{
			"SubmarineSonar"
		});
	}
}
