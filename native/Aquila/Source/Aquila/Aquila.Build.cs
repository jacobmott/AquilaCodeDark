using UnrealBuildTool;

public class Aquila : ModuleRules
{
    public Aquila(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "Json", "Slate", "SlateCore"
        });
        PrivateDependencyModuleNames.AddRange(new[] { "ProceduralMeshComponent", "Chaos", "PhysicsCore",
            "MeshDescription", "StaticMeshDescription", "MeshConversion" });
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.AddRange(new[] { "sapi.lib", "ole32.lib", "uuid.lib" });
        if (Target.Platform == UnrealTargetPlatform.Win64 && Target.Configuration != UnrealTargetConfiguration.Shipping)
            PrivateDependencyModuleNames.Add("ImageCore");
    }
}
