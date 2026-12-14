#ifdef WORKBENCH
//! Registers and builds the Natureza Lawn compass source assets. No FileIO anywhere (it triggers Workbench's
//! "Script Authorization Required" dialog). Materials (.emat) are written by gen.py from templates.
//! Two passes, because the .emat templates need the texture GUIDs:
//!   wb.ps1 -Mod SilvaCompass -Plugin SLV_TextureImportPlugin -WaitFiles <.edds ...> -DoneMarker "[SLV] textures finished"
//!   python gen.py ...   (writes the .emat files)
//!   wb.ps1 -Mod SilvaCompass -Plugin SLV_ModelImportPlugin -WaitFiles <.xob> -DoneMarker "[SLV] models finished"
//! Builds are queued and finish after RunCommandline returns; wb.ps1 waits for the output files.
//! Based on the reforger-vehicle-import template (PFX_AssetImportPlugin.c).
class SLV_AssetImportBase : WorkbenchPlugin
{
	static const string MODEL_DIR = "Assets/Items/Equipment/Compass/Compass_Natureza/";
	static const string MAP_UI_DIR = "UI/Textures/Map/NaturezaCompass/";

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
			PrintFormat("[SLV] could not register %1", abs, level: LogLevel.ERROR);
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
	//! Registers a texture (file name must end in a known suffix: _BCR, _NMO, _A, _EM, _UI, ...).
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
		PrintFormat("[SLV] texture %1", id);
		return id;
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName RegisterMaterial(string rel)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return ResourceName.Empty;

		PrintFormat("[SLV] material %1", meta.GetResourceID());
		return meta.GetResourceID();
	}

	//------------------------------------------------------------------------------------------------
	//! Registers an FBX and assigns materials by source material name. hierarchy = keep bones/empties.
	//! skinning true imports the FBX skin weights (FBXResourceClass ExportSkinning, off by default): parts that move
	//! with a bone must be skinned to it - meshes merely parented to an EMPTY or bone were bound to the scene root and
	//! stayed still while the i_needle bone turned (game tests 2-3, 2026-10-12). mergeMeshes false keeps the parts apart.
	protected void Model(string rel, bool hierarchy, array<string> sourceMaterials, array<ResourceName> assigned, bool mergeMeshes = true, bool skinning = false)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return;

		BaseContainer cfg = meta.GetObjectArray("Configurations").Get(0);
		cfg.Set("ExportSceneHierarchy", hierarchy);
		bool mergeSet = cfg.Set("MergeMeshes", mergeMeshes);
		PrintFormat("[SLV] MergeMeshes %1 accepted: %2", mergeMeshes, mergeSet);
		bool skinSet = cfg.Set("ExportSkinning", skinning);
		PrintFormat("[SLV] ExportSkinning %1 accepted: %2", skinning, skinSet);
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
		PrintFormat("[SLV] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	//! Override in the pass plugins.
	void ImportAll()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void Start()
	{
		// a root path passed on the command line breaks on spaces, so resolve the addon root instead
		Workbench.GetAbsolutePath("$SilvaCompass:", m_sRoot, true);
		m_RM = Workbench.GetModule(ResourceManager);
		m_iErrors = 0;
		ImportAll();
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		Start();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		Start();
	}
}

[WorkbenchPluginAttribute(name: "Natureza compass: Import textures", description: "Registers and builds the Natureza Lawn compass textures.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF03E)]
class SLV_TextureImportPlugin : SLV_AssetImportBase
{
	//------------------------------------------------------------------------------------------------
	override void ImportAll()
	{
		string data = MODEL_DIR + "Data/";
		Texture(data + "Natureza_Body_BCR.png");
		Texture(data + "Natureza_Body_EM.png");
		Texture(data + "Natureza_Print_BCR.png");
		Texture(data + "Natureza_Print_A.png");
		Texture(data + "Natureza_Print_EM.png");
		// flat map compass (2D option): plate (turned by the map rotate tool) + dial (north up)
		Texture(MAP_UI_DIR + "Natureza_Map_Plate_UI.png", false);
		Texture(MAP_UI_DIR + "Natureza_Map_Dial_UI.png", false);
		// inventory tooltip / quick-menu icon (95x95, like the vanilla compass icons)
		Texture("UI/Textures/Icons/Natureza_Lawn_Icon_UI.png", false);
		PrintFormat("[SLV] textures finished, errors: %1", m_iErrors);
	}
}

[WorkbenchPluginAttribute(name: "Natureza compass: Import models", description: "Registers the Natureza Lawn compass materials and builds its model.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF1B2)]
class SLV_ModelImportPlugin : SLV_AssetImportBase
{
	//------------------------------------------------------------------------------------------------
	override void ImportAll()
	{
		string data = MODEL_DIR + "Data/";
		array<string> src = {};
		array<ResourceName> dst = {};
		src.Insert("Natureza_Body");	dst.Insert(RegisterMaterial(data + "Natureza_Body.emat"));
		src.Insert("Natureza_Print");	dst.Insert(RegisterMaterial(data + "Natureza_Print.emat"));

		Model(MODEL_DIR + "Natureza_Lawn.fbx", true, src, dst, false, true);
		PrintFormat("[SLV] models finished, errors: %1", m_iErrors);
	}
}
#endif
