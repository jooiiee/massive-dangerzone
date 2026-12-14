#ifdef WORKBENCH
//! Registers and builds the mod's source assets (textures, materials, FBX models). No FileIO anywhere:
//! FileIO in a plugin triggers Workbench's "Script Authorization Required" dialog (never click it).
//! Materials (.emat) are written by gen.py from templates; here they are only registered.
//! Command line (via wb.ps1): -wbModule=ResourceManager -plugin=PFX_AssetImportPlugin
//!   wb.ps1 -Mod MODID -Plugin PFX_AssetImportPlugin -WaitFiles <rel .xob/.edds paths> -DoneMarker "[PFX] import finished"
//! Builds are queued and finish after RunCommandline returns, so the plugin does not exit Workbench:
//! wb.ps1 waits for the output files (delete the old .xob first when rebuilding a model).
//! Template from SuperTucano/Scripts/WorkbenchGame/A29/A29_AssetImportPlugin.c: replace PFX, MODID and
//! fill in ImportAll().
[WorkbenchPluginAttribute(name: "PFX: Import assets", description: "Registers MODID textures and models and assigns their materials.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF1B9)]
class PFX_AssetImportPlugin : WorkbenchPlugin
{
	protected const string MODEL_DIR = "Assets/Vehicles/CHANGE_ME/";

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
			PrintFormat("[PFX] could not register %1", abs, level: LogLevel.ERROR);
			m_iErrors++;
		}

		return meta;
	}

	//------------------------------------------------------------------------------------------------
	protected string ToEdds(ResourceName id)
	{
		string s = id;
		int dot = s.LastIndexOf(".");
		if (dot > 0)
			s = s.Substring(0, dot) + ".edds";

		return s;
	}

	//------------------------------------------------------------------------------------------------
	//! Registers a texture (file name must end in a known suffix: _BCR, _NMO, _A, _UI, ...).
	//! The vanilla TextureTypes check picks the conversion from that suffix; run it only for new textures.
	protected string Texture(string rel, bool typeChecks = true)
	{
		string abs = Abs(rel);
		bool isNew = m_RM.GetMetaFile(abs) == null;
		MetaFile meta = Register(rel);
		if (!meta)
			return string.Empty;

		if (isNew && typeChecks)
		{
			TextureTypes types = new TextureTypes();
			types.DoChecks(TextureIssueOp.Fix, meta.GetResourceID(), meta);
			meta.Save();
		}

		m_RM.RebuildResourceFile(abs, "PC", false);
		string id = ToEdds(meta.GetResourceID());
		PrintFormat("[PFX] texture %1", id);
		return id;
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName RegisterMaterial(string rel)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return ResourceName.Empty;

		PrintFormat("[PFX] material %1", meta.GetResourceID());
		return meta.GetResourceID();
	}

	//------------------------------------------------------------------------------------------------
	//! Registers an FBX and assigns materials by source material name. hierarchy = keep bones/empties
	//! (needed for animated parts, slots and memory points).
	protected void Model(string rel, bool hierarchy, array<string> sourceMaterials, array<ResourceName> assigned)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return;

		BaseContainer cfg = meta.GetObjectArray("Configurations").Get(0);
		cfg.Set("ExportSceneHierarchy", hierarchy);
		cfg.ClearVariable("GeometryParams");
		cfg.ClearVariable("MaterialAssigns");

		BaseContainerList assigns = cfg.SetObjectArray("MaterialAssigns");
		foreach (int i, string source : sourceMaterials)
		{
			Resource res = BaseContainerTools.CreateContainer("MaterialAssignClass");
			BaseContainer cont = res.GetResource().ToBaseContainer();
			cont.Set("SourceMaterial", source);
			cont.Set("AssignedMaterial", assigned[i]);
			assigns.Insert(cont);
		}

		meta.Save();
		m_RM.RebuildResourceFile(Abs(rel), "PC", false);
		PrintFormat("[PFX] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	void ImportAll()
	{
		m_RM = Workbench.GetModule(ResourceManager);
		m_iErrors = 0;

		string data = MODEL_DIR + "Data/";
		// 1. textures first (the .emat templates reference their .edds)
		Texture(data + "CHANGE_ME_Body_BCR.png");

		// 2. materials, in the same order as the FBX's source material names
		array<string> src = {};
		array<ResourceName> dst = {};
		src.Insert("CHANGE_ME_Body");	dst.Insert(RegisterMaterial(data + "CHANGE_ME_Body.emat"));

		// 3. models: the main body (with bones) and every separately moving part (own model on a slot)
		Model(MODEL_DIR + "CHANGE_ME.fbx", true, src, dst);
		// Model(MODEL_DIR + "CHANGE_ME_Prop.fbx", false, src, dst);

		// 4. editor preview / UI textures (no type checks needed for _UI)
		// Texture("UI/Textures/EditorPreviews/CHANGE_ME_Preview_UI.png", false);

		PrintFormat("[PFX] import finished, errors: %1", m_iErrors);
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		string absRoot;
		Workbench.GetAbsolutePath("$MODID:", absRoot, true);
		m_sRoot = absRoot;
		ImportAll();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		// a root path passed on the command line breaks on spaces, so resolve the addon root instead
		Workbench.GetAbsolutePath("$MODID:", m_sRoot, true);
		ImportAll();
	}
}
#endif
