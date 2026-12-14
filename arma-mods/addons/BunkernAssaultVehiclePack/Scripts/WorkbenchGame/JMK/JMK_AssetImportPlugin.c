#ifdef WORKBENCH
//! Registers and builds the mod's source assets (textures, materials, FBX models). No FileIO anywhere:
//! FileIO in a plugin triggers Workbench's "Script Authorization Required" dialog (never click it).
//! Materials (.emat) are written by gen.py from templates; here they are only registered.
//! Command line (via wb.ps1): -wbModule=ResourceManager -plugin=JMK_AssetImportPlugin
//!   wb.ps1 -Mod JackalMWMIK -Plugin JMK_AssetImportPlugin -WaitFiles <rel .xob/.edds paths> -DoneMarker "[JMK] import finished"
//! Builds are queued and finish after RunCommandline returns, so the plugin does not exit Workbench:
//! wb.ps1 waits for the output files (delete the old .xob first when rebuilding a model).
//! Two passes: -jmkphase=tex registers the textures, then gen.py writes the .emat files, then a normal run
//! registers materials and builds the models.
[WorkbenchPluginAttribute(name: "Jackal: Import assets", description: "Registers the Jackal textures and models (Bunkern Assault Vehicle Pack) and assigns their materials.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF1B9)]
class JMK_AssetImportPlugin : WorkbenchPlugin
{
	protected const string MODEL_DIR = "Assets/Vehicles/Wheeled/Jackal/";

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
			PrintFormat("[JMK] could not register %1", abs, level: LogLevel.ERROR);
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
		PrintFormat("[JMK] texture %1", id);
		return id;
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName RegisterMaterial(string rel)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return ResourceName.Empty;

		PrintFormat("[JMK] material %1", meta.GetResourceID());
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
		PrintFormat("[JMK] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	void ImportAll()
	{
		m_RM = Workbench.GetModule(ResourceManager);
		m_iErrors = 0;

		string data = MODEL_DIR + "Data/";
		// 1. textures first (the .emat templates reference their .edds GUIDs)
		Texture(data + "Jackal_A_BCR.png");
		Texture(data + "Jackal_A_NMO.png");
		Texture(data + "Jackal_B_BCR.png");
		Texture(data + "Jackal_B_NMO.png");
		Texture(data + "Jackal_Compass_BCR.png");
		Texture(data + "Jackal_A_Green_BCR.png");
		Texture(data + "Jackal_B_Green_BCR.png");
		Texture(data + "Jackal_A_Black_BCR.png");
		Texture(data + "Jackal_B_Black_BCR.png");
		Texture("UI/Textures/EditorPreviews/Jackal_MWMIK_Preview_UI.png", false);
		// GM preview photos of the paint variants and the FAV (pack\icons_build.ps1 copies them in first)
		Texture("UI/Textures/EditorPreviews/Jackal_MWMIK_Green_Preview_UI.png", false);
		Texture("UI/Textures/EditorPreviews/Jackal_MWMIK_Black_Preview_UI.png", false);
		Texture("UI/Textures/EditorPreviews/ChenowthFAV_Preview_UI.png", false);
		Texture("UI/Textures/EditorPreviews/ChenowthFAV_Tan_Preview_UI.png", false);

		// -jmkphase=tex: stop here so gen.py can write the materials with the new texture GUIDs
		string phase;
		System.GetCLIParam("jmkphase", phase);
		if (phase == "tex")
		{
			PrintFormat("[JMK] import finished (textures only), errors: %1", m_iErrors);
			return;
		}

		// 2. materials, keyed by the FBX source material names. Each model gets only the materials it
		//    contains (prep_jackal.py logs them): assigning a source material the FBX lacks pops a blocking "Deleted materials" dialog.
		ResourceName matA = RegisterMaterial(data + "Jackal_A.emat");
		ResourceName matB = RegisterMaterial(data + "Jackal_B.emat");
		ResourceName matMetal = RegisterMaterial(data + "Jackal_Metal.emat");
		ResourceName matCompass = RegisterMaterial(data + "Jackal_Compass.emat");
		// paint variants (green / black): materials only, assigned in the variant prefabs
		RegisterMaterial(data + "Jackal_A_Green.emat");
		RegisterMaterial(data + "Jackal_B_Green.emat");
		RegisterMaterial(data + "Jackal_A_Black.emat");
		RegisterMaterial(data + "Jackal_B_Black.emat");
		array<string> srcAB = {"Jackal_A", "Jackal_B"};
		array<ResourceName> dstAB = {matA, matB};
		array<string> srcB = {"Jackal_B"};
		array<ResourceName> dstB = {matB};
		array<string> srcA = {"Jackal_A"};
		array<ResourceName> dstA = {matA};
		array<string> srcMetal = {"Jackal_Metal"};
		array<ResourceName> dstMetal = {matMetal};
		array<string> srcCompass = {"Jackal_Compass"};
		array<ResourceName> dstCompass = {matCompass};

		// 3. models: body + skeletons keep their hierarchy (bones), visual parts sit in slots
		Model(MODEL_DIR + "Jackal.fbx", true, srcAB, dstAB);
		Model(MODEL_DIR + "Jackal_RingTurret.fbx", true, srcA, dstA);
		Model(MODEL_DIR + "Jackal_Pintle.fbx", true, srcMetal, dstMetal);
		Model(MODEL_DIR + "Jackal_Wheel.fbx", false, srcB, dstB);
		Model(MODEL_DIR + "Jackal_Ring.fbx", false, srcB, dstB);
		Model(MODEL_DIR + "Jackal_PintleYoke.fbx", false, srcMetal, dstMetal);
		Model(MODEL_DIR + "Jackal_PintleSwivel.fbx", false, srcMetal, dstMetal);
		Model(MODEL_DIR + "Jackal_CompassHousing.fbx", false, srcCompass, dstCompass);
		Model(MODEL_DIR + "Jackal_CompassCard.fbx", false, srcCompass, dstCompass);

		PrintFormat("[JMK] import finished, errors: %1", m_iErrors);
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		string absRoot;
		Workbench.GetAbsolutePath("$BunkernAssaultVehiclePack:", absRoot, true);
		m_sRoot = absRoot;
		ImportAll();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		// a root path passed on the command line breaks on spaces, so resolve the addon root instead
		Workbench.GetAbsolutePath("$BunkernAssaultVehiclePack:", m_sRoot, true);
		ImportAll();
	}
}
#endif
