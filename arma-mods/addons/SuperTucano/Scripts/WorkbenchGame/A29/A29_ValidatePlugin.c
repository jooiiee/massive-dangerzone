#ifdef WORKBENCH
//! Loads every resource of the mod and reports load failures (and the engine's own warnings in the log).
//! Command line: -wbModule=ResourceManager -plugin=A29_ValidatePlugin
[WorkbenchPluginAttribute(name: "A-29: Validate resources", description: "Loads all A-29 prefabs and configs and reports failures.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF00C)]
class A29_ValidatePlugin : WorkbenchPlugin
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
		filter.rootPath = "$SuperTucano:";
		filter.fileExtensions = {"et", "conf"};
		ResourceDatabase.SearchResources(filter, OnFound);

		int failures;
		foreach (ResourceName res : m_aFound)
		{
			Resource loaded = BaseContainerTools.LoadContainer(res);
			if (!loaded || !loaded.IsValid())
			{
				failures++;
				PrintFormat("[A29] FAIL %1", res, level: LogLevel.ERROR);
				continue;
			}

			BaseContainer cont = loaded.GetResource().ToBaseContainer();
			PrintFormat("[A29] OK %1 (%2)", res, cont.GetClassName());
		}

		PrintFormat("[A29] validation finished: %1 resources, %2 failures", m_aFound.Count(), failures);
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
