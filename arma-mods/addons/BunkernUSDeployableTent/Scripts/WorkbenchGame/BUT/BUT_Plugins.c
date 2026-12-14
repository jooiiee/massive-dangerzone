#ifdef WORKBENCH
//! Workbench plugins of the Bunkern US Deployable Tent. No FileIO anywhere (it triggers Workbench's
//! "Script Authorization Required" dialog). Materials and prefabs are written by gen.py from templates.
//!   wb.ps1 -Mod BunkernUSDeployableTent -Plugin BUT_TextureImportPlugin -WaitFiles <.edds> -DoneMarker "[BUT] textures finished"
//!   wb.ps1 -Mod BunkernUSDeployableTent -Plugin BUT_ValidatePlugin -DoneMarker "[BUT] validation finished"
//! The texture build is queued and finishes after RunCommandline returns, so that plugin does not exit
//! Workbench: wb.ps1 waits for the .edds (delete the old one first when rebuilding).
[WorkbenchPluginAttribute(name: "US Tent: Import textures", description: "Registers and builds the US tent camo texture.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF03E)]
class BUT_TextureImportPlugin : WorkbenchPlugin
{
	static const string TEXTURE = "Assets/Structures/Military/Camps/BUT_TentSmallUS/Data/BUT_TentCamo_BCR.png";

	//------------------------------------------------------------------------------------------------
	protected void Import()
	{
		string root;
		Workbench.GetAbsolutePath("$BunkernUSDeployableTent:", root, true);
		while (root.EndsWith("/") || root.EndsWith("\\"))
			root = root.Substring(0, root.Length() - 1);

		string abs = root + "/" + TEXTURE;
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		bool isNew = rm.GetMetaFile(abs) == null;
		MetaFile meta = rm.GetMetaFile(abs);
		if (!meta && rm.RegisterResourceFile(abs, false))
			meta = rm.GetMetaFile(abs);

		if (!meta)
		{
			PrintFormat("[BUT] could not register %1", abs, level: LogLevel.ERROR);
			Print("[BUT] textures finished, errors: 1");
			return;
		}

		if (isNew)
		{
			// sets the texture type from the _BCR suffix (colour + roughness in alpha)
			TextureTypes types = new TextureTypes();
			types.DoChecks(TextureIssueOp.Fix, meta.GetResourceID(), meta);
			meta.Save();
		}

		rm.RebuildResourceFile(abs, "PC", false);
		PrintFormat("[BUT] texture %1", meta.GetResourceID());
		Print("[BUT] textures finished, errors: 0");
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		Import();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		Import();
	}
}

//! Loads every prefab, config and material of the mod and reports failures. Running it also compiles all
//! scripts: if they fail, Workbench logs "SCRIPT    (E)" and this never runs.
[WorkbenchPluginAttribute(name: "US Tent: Validate resources", description: "Loads all BunkernUSDeployableTent prefabs, configs and materials and reports failures.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF00C)]
class BUT_ValidatePlugin : WorkbenchPlugin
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
		filter.rootPath = "$BunkernUSDeployableTent:";
		filter.fileExtensions = {"et", "conf", "emat"};
		ResourceDatabase.SearchResources(filter, OnFound);

		int failures;
		foreach (ResourceName res : m_aFound)
		{
			Resource loaded = BaseContainerTools.LoadContainer(res);
			if (!loaded || !loaded.IsValid())
			{
				failures++;
				PrintFormat("[BUT] FAIL %1", res, level: LogLevel.ERROR);
				continue;
			}

			BaseContainer cont = loaded.GetResource().ToBaseContainer();
			PrintFormat("[BUT] OK %1 (%2)", res, cont.GetClassName());
		}

		PrintFormat("[BUT] validation finished: %1 resources, %2 failures", m_aFound.Count(), failures);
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
