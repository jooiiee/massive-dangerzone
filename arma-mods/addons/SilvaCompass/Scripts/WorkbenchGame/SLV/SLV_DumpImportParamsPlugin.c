#ifdef WORKBENCH
//! Prints every variable of the FBX import configuration (FBXResourceClass) of the compass model, to find the
//! option that keeps skin weights (the skinned FBX was imported with all vertices on the scene root).
//! Command line: wb.ps1 -Mod SilvaCompass -Plugin SLV_DumpImportParamsPlugin -DoneMarker "[SLV] dump finished"
[WorkbenchPluginAttribute(name: "Natureza compass: Dump FBX import options", description: "Prints the FBX import options of Natureza_Lawn.fbx.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF0CA)]
class SLV_DumpImportParamsPlugin : WorkbenchPlugin
{
	//------------------------------------------------------------------------------------------------
	protected void DumpContainer(BaseContainer cont, string indent, int depth)
	{
		if (!cont || depth > 3)
			return;

		for (int i = 0, n = cont.GetNumVars(); i < n; i++)
		{
			string name = cont.GetVarName(i);
			string value;
			cont.Get(name, value);
			PrintFormat("[SLV] %1%2 = %3 (set: %4)", indent, name, value, cont.IsVariableSetDirectly(name));
			BaseContainer child = cont.GetObject(name);
			if (child)
				DumpContainer(child, indent + "  ", depth + 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Dump()
	{
		string root;
		Workbench.GetAbsolutePath("$SilvaCompass:", root, true);
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		MetaFile meta = rm.GetMetaFile(root + "/Assets/Items/Equipment/Compass/Compass_Natureza/Natureza_Lawn.fbx");
		if (!meta)
		{
			Print("[SLV] no meta for Natureza_Lawn.fbx", LogLevel.ERROR);
			return;
		}

		BaseContainer cfg = meta.GetObjectArray("Configurations").Get(0);
		PrintFormat("[SLV] config class %1", cfg.GetClassName());
		DumpContainer(cfg, "", 0);
		Print("[SLV] dump finished");
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		Dump();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		Dump();
		Workbench.Exit(0);
	}
}
#endif
