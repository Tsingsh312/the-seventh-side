using UnrealBuildTool;
public class TheSeventhSide : ModuleRules
{
    public TheSeventhSide(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false; // several files share short file-level names
        PublicDependencyModuleNames.AddRange(new [] {"Core","CoreUObject","Engine","InputCore","PhysicsCore","ProceduralMeshComponent"});
        PrivateDependencyModuleNames.Add("SlateCore");
        PrivateDependencyModuleNames.AddRange(new [] {"Json","RHI","RenderCore"});
    }
}
