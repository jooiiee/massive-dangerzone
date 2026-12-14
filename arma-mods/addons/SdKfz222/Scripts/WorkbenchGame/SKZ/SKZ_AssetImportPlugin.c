#ifdef WORKBENCH
//! Registers and builds the mod's source assets (textures, materials, FBX models). No FileIO anywhere:
//! FileIO in a plugin triggers Workbench's "Script Authorization Required" dialog (never click it).
//! Materials (.emat) are written by gen.py from templates; here they are only registered.
//! Command line (via wb.ps1): -wbModule=ResourceManager -plugin=SKZ_AssetImportPlugin
//!   wb.ps1 -Mod SdKfz222 -Plugin SKZ_AssetImportPlugin -WaitFiles <rel .xob/.edds paths> -DoneMarker "[SKZ] import finished"
//! Builds are queued and finish after RunCommandline returns, so the plugin does not exit Workbench:
//! wb.ps1 waits for the output files (delete the old .xob first when rebuilding a model).
//! Two passes: -skzphase=tex registers the textures, then gen.py writes the .emat files, then a normal run
//! registers materials and builds the models.
[WorkbenchPluginAttribute(name: "Sd.Kfz. 222: Import assets", description: "Registers SdKfz222 textures and models and assigns their materials.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF1B9)]
class SKZ_AssetImportPlugin : WorkbenchPlugin
{
	protected const string MODEL_DIR = "Assets/Vehicles/Wheeled/SdKfz222/";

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
			PrintFormat("[SKZ] could not register %1", abs, level: LogLevel.ERROR);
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
		PrintFormat("[SKZ] texture %1", id);
		return id;
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName RegisterMaterial(string rel)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return ResourceName.Empty;

		PrintFormat("[SKZ] material %1", meta.GetResourceID());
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
		PrintFormat("[SKZ] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	void ImportAll()
	{
		m_RM = Workbench.GetModule(ResourceManager);
		m_iErrors = 0;

		string data = MODEL_DIR + "Data/";
		// 1. textures first (the .emat templates reference their .edds GUIDs)
		Texture(data + "SK222_Body_BCR.png");
		Texture(data + "SK222_Body_NMO.png");
		Texture(data + "SK222_Dash_BCR.png");
		Texture("UI/Textures/EditorPreviews/SdKfz222_Preview_UI.png", false);

		// -skzphase=tex: stop here so gen.py can write the materials with the new texture GUIDs
		string phase;
		System.GetCLIParam("skzphase", phase);
		if (phase == "tex")
		{
			PrintFormat("[SKZ] import finished (textures only), errors: %1", m_iErrors);
			return;
		}

		// 2. materials, keyed by the FBX source material names. Each model gets only the materials it contains
		//    (prep_222.py logs them in sk222_info.json 'model_materials'): an absent source material pops a
		//    blocking "Deleted materials" dialog.
		ResourceName body = RegisterMaterial(data + "SK222_Body.emat");
		ResourceName interior = RegisterMaterial(data + "SK222_Interior.emat");
		ResourceName seat = RegisterMaterial(data + "SK222_Seat.emat");
		ResourceName metal = RegisterMaterial(data + "SK222_Metal.emat");
		ResourceName dash = RegisterMaterial(data + "SK222_Dash.emat");

		array<string> srcHull = {"SK222_Body", "SK222_Dash", "SK222_Interior", "SK222_Metal", "SK222_Seat"};
		array<ResourceName> dstHull = {body, dash, interior, metal, seat};
		array<string> srcTurret = {"SK222_Body", "SK222_Interior", "SK222_Metal", "SK222_Seat"};
		array<ResourceName> dstTurret = {body, interior, metal, seat};
		array<string> srcGun = {"SK222_Body", "SK222_Metal"};
		array<ResourceName> dstGun = {body, metal};
		array<string> srcMetal = {"SK222_Metal"};
		array<ResourceName> dstMetal = {metal};
		array<string> srcBody = {"SK222_Body"};
		array<ResourceName> dstBody = {body};

		// 3. models: hull, turret and gun keep their hierarchy (bones); steering wheel and wheels sit in slots
		Model(MODEL_DIR + "SK222.fbx", true, srcHull, dstHull);
		Model(MODEL_DIR + "SK222_Turret.fbx", true, srcTurret, dstTurret);
		Model(MODEL_DIR + "SK222_Gun.fbx", true, srcGun, dstGun);
		Model(MODEL_DIR + "SK222_SteeringWheel.fbx", false, srcMetal, dstMetal);
		Model(MODEL_DIR + "SK222_Coax.fbx", true, srcMetal, dstMetal);
		Model(MODEL_DIR + "SK222_Wheel_L01.fbx", false, srcBody, dstBody);
		Model(MODEL_DIR + "SK222_Wheel_R01.fbx", false, srcBody, dstBody);
		Model(MODEL_DIR + "SK222_Wheel_L02.fbx", false, srcBody, dstBody);
		Model(MODEL_DIR + "SK222_Wheel_R02.fbx", false, srcBody, dstBody);

		PrintFormat("[SKZ] import finished, errors: %1", m_iErrors);
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		string absRoot;
		Workbench.GetAbsolutePath("$SdKfz222:", absRoot, true);
		m_sRoot = absRoot;
		ImportAll();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		// a root path passed on the command line breaks on spaces, so resolve the addon root instead
		Workbench.GetAbsolutePath("$SdKfz222:", m_sRoot, true);
		ImportAll();
	}
}
#endif
