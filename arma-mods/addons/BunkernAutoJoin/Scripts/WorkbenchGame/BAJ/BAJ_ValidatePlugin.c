#ifdef WORKBENCH
//! Compile check for Bunkern Auto Join (scripts only, no resources).
//! If the scripts fail to compile, Workbench logs "SCRIPT    (E)" and this never runs.
//! Command line: -wbModule=ResourceManager -plugin=BAJ_ValidatePlugin
[WorkbenchPluginAttribute(name: "BAJ: Validate", description: "Compile check for Bunkern Auto Join.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF00C)]
class BAJ_ValidatePlugin : WorkbenchPlugin
{
	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		// touch the classes so a missing one shows up here
		typename joinType = BAJ_AutoJoin;
		PrintFormat("[BAJ] scripts compiled (%1, request file %2)", joinType, BAJ_AutoJoin.REQUEST_FILE);
		Print("[BAJ] validation finished: 0 resources, 0 failures");
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		Validate();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		Validate();
		Workbench.Exit(0);
	}
}
#endif
