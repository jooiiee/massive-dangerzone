#ifdef WORKBENCH
//! Compiles the mod's scripts (if they fail, Workbench logs "SCRIPT    (E)" and this never runs) and lists its
//! prefabs. The weapon overrides are only loaded when their target mods are present, so loading them is left to
//! the test project (BunkernModsAndFixesTest), which depends on those mods.
//! Command line: -wbModule=ResourceManager -plugin=BMF_ValidatePlugin
[WorkbenchPluginAttribute(name: "BMF: Validate", description: "Compiles Bunkern Mods and Fixes and loads its prefabs.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF00C)]
class BMF_ValidatePlugin : WorkbenchPlugin
{
	protected ref array<ResourceName> m_aFound = {};

	//------------------------------------------------------------------------------------------------
	protected void OnFound(ResourceName resName, string filePath = "")
	{
		m_aFound.Insert(resName);
	}

	//------------------------------------------------------------------------------------------------
	void Validate()
	{
		m_aFound.Clear();
		SearchResourcesFilter filter = new SearchResourcesFilter();
		filter.rootPath = "$BunkernModsAndFixes:";
		filter.fileExtensions = {"et", "conf"};
		ResourceDatabase.SearchResources(filter, OnFound);

		int failures;
		foreach (ResourceName res : m_aFound)
		{
			Resource loaded = BaseContainerTools.LoadContainer(res);
			if (!loaded || !loaded.IsValid())
			{
				failures++;
				PrintFormat("[BMF] FAIL %1", res, level: LogLevel.ERROR);
				continue;
			}

			PrintFormat("[BMF] OK %1 (%2)", res, loaded.GetResource().ToBaseContainer().GetClassName());
		}

		PrintFormat("[BMF] validation finished: %1 resources, %2 failures", m_aFound.Count(), failures);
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
