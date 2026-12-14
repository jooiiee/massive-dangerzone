#ifdef WORKBENCH
//! Registers and builds the mod's source textures (GM editor preview icons). No FileIO anywhere:
//! FileIO in a plugin triggers Workbench's "Script Authorization Required" dialog (never click it).
//! Materials (.emat) and their metas are written by gen_prefabs.py; nothing to register for them here.
//!   wb.ps1 -Mod "Bunkern Modded WZ Vehicles" -Plugin BVM_AssetImportPlugin -WaitFiles <rel .edds paths> -DoneMarker "[BVM] import finished"
//! Builds are queued and finish after RunCommandline returns, so the plugin does not exit Workbench:
//! wb.ps1 waits for the output files.
[WorkbenchPluginAttribute(name: "BVM: Import assets", description: "Registers and builds the BunkernVehicleMods preview textures.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF1B9)]
class BVM_AssetImportPlugin : WorkbenchPlugin
{
	protected string m_sRoot;
	protected ResourceManager m_RM;
	protected int m_iErrors;

	//------------------------------------------------------------------------------------------------
	protected string Abs(string rel)
	{
		string root = m_sRoot;
		while (root.EndsWith("/") || root.EndsWith("\\"))
			root = root.Substring(0, root.Length() - 1);

		return root + "/" + rel;
	}

	//------------------------------------------------------------------------------------------------
	protected MetaFile Register(string rel)
	{
		string abs = Abs(rel);
		MetaFile meta = m_RM.GetMetaFile(abs);
		if (!meta && m_RM.RegisterResourceFile(abs, false))
			meta = m_RM.GetMetaFile(abs);

		if (!meta)
		{
			PrintFormat("[BVM] could not register %1", abs, level: LogLevel.ERROR);
			m_iErrors++;
		}

		return meta;
	}

	//------------------------------------------------------------------------------------------------
	//! Registers a texture (file name must end in a known suffix: _UI here) and builds it.
	protected void Texture(string rel)
	{
		string abs = Abs(rel);
		bool isNew = m_RM.GetMetaFile(abs) == null;
		MetaFile meta = Register(rel);
		if (!meta)
			return;

		if (isNew)
		{
			TextureTypes types = new TextureTypes();
			types.DoChecks(TextureIssueOp.Fix, meta.GetResourceID(), meta);
			meta.Save();
		}

		m_RM.RebuildResourceFile(abs, "PC", false);
		PrintFormat("[BVM] texture %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	//! Builds an FBX model whose .xob.meta (material assignments) gen_prefabs.py wrote; the meta is left as it is.
	protected void Model(string rel)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return;

		m_RM.RebuildResourceFile(Abs(rel), "PC", false);
		PrintFormat("[BVM] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	void ImportAll()
	{
		m_RM = Workbench.GetModule(ResourceManager);
		m_iErrors = 0;
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S105Rebel_UI.png");
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S105RebelOrange_UI.png");
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S1203Rebel_UI.png");
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S1203RebelBlack_UI.png");
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S1203NoTail_UI.png");
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S1203NoTailBlack_UI.png");
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S1203NoTailMk19_UI.png");
		Texture("UI/Textures/EditorPreviews/Vehicles/Wheeled/BVM_S1203NoTailMk19Black_UI.png");
		Texture("Assets/Vehicles/Wheeled/S1203/Compass/Data/BVM_Compass_BCR.png");
		Model("Assets/Vehicles/Wheeled/S1203/Compass/BVM_CompassHousing.fbx");
		Model("Assets/Vehicles/Wheeled/S1203/Compass/BVM_CompassCard.fbx");

		PrintFormat("[BVM] import finished, errors: %1", m_iErrors);
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		string absRoot;
		Workbench.GetAbsolutePath("$BunkernVehicleMods:", absRoot, true);
		m_sRoot = absRoot;
		ImportAll();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		// a root path passed on the command line breaks on spaces, so resolve the addon root instead
		Workbench.GetAbsolutePath("$BunkernVehicleMods:", m_sRoot, true);
		ImportAll();
	}
}
#endif
