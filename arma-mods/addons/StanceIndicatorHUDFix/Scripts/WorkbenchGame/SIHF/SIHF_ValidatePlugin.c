#ifdef WORKBENCH
//! Loads every resource of the mod and reports load failures (and the engine's own warnings in the log).
//! Running it also compiles all scripts: if they fail, Workbench logs "SCRIPT    (E)" and this never runs.
//! Command line: -wbModule=ResourceManager -plugin=SIHF_ValidatePlugin
[WorkbenchPluginAttribute(name: "SIHF: Validate resources", description: "Loads all StanceIndicatorHUDFix prefabs and configs and reports failures.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF00C)]
class SIHF_ValidatePlugin : WorkbenchPlugin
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
		filter.rootPath = "$StanceIndicatorHUDFix:";
		filter.fileExtensions = {"et", "conf", "layout"};
		ResourceDatabase.SearchResources(filter, OnFound);

		int failures;
		foreach (ResourceName res : m_aFound)
		{
			Resource loaded = BaseContainerTools.LoadContainer(res);
			if (!loaded || !loaded.IsValid())
			{
				failures++;
				PrintFormat("[SIHF] FAIL %1", res, level: LogLevel.ERROR);
				continue;
			}

			BaseContainer cont = loaded.GetResource().ToBaseContainer();
			PrintFormat("[SIHF] OK %1 (%2)", res, cont.GetClassName());
		}

		PrintFormat("[SIHF] validation finished: %1 resources, %2 failures", m_aFound.Count(), failures);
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
		// exit by ourselves: a killed Workbench can truncate resourceDatabase.rdb caches (see wb.ps1)
		Workbench.Exit(0);
	}
}
#endif
