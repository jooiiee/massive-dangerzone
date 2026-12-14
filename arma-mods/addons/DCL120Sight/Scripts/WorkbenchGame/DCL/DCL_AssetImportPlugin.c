#ifdef WORKBENCH
//! Registers and builds the DCL-120 sight's source assets. No FileIO anywhere (it triggers Workbench's
//! "Script Authorization Required" dialog). Materials (.emat) are written by gen.py from templates.
//! Builds are queued and finish after RunCommandline returns, so these plugins do not exit Workbench:
//! wb.ps1 waits for the output files (delete the old .xob / .edds first when rebuilding).
//!   wb.ps1 -Mod DCL120Sight -Plugin DCL_TextureImportPlugin -WaitFiles <.edds> -DoneMarker "[DCL] textures finished"
//!   wb.ps1 -Mod DCL120Sight -Plugin DCL_ModelImportPlugin -WaitFiles <.xob> -DoneMarker "[DCL] models finished"
//! Pattern from SilvaCompass SLV_AssetImportPlugin.c (skinned one-model import: MergeMeshes 0, ExportSkinning 1).
class DCL_AssetImportBase : WorkbenchPlugin
{
	static const string MODEL_DIR = "Assets/Weapons/Attachments/Optics/DCL120/";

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
			PrintFormat("[DCL] could not register %1", abs, level: LogLevel.ERROR);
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
		PrintFormat("[DCL] texture %1", id);
		return id;
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName RegisterMaterial(string rel)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return ResourceName.Empty;

		PrintFormat("[DCL] material %1", meta.GetResourceID());
		return meta.GetResourceID();
	}

	//------------------------------------------------------------------------------------------------
	protected void Model(string rel, bool hierarchy, array<string> sourceMaterials, array<ResourceName> assigned, bool mergeMeshes = true, bool skinning = false)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return;

		BaseContainer cfg = meta.GetObjectArray("Configurations").Get(0);
		cfg.Set("ExportSceneHierarchy", hierarchy);
		bool mergeSet = cfg.Set("MergeMeshes", mergeMeshes);
		PrintFormat("[DCL] MergeMeshes %1 accepted: %2", mergeMeshes, mergeSet);
		bool skinSet = cfg.Set("ExportSkinning", skinning);
		PrintFormat("[DCL] ExportSkinning %1 accepted: %2", skinning, skinSet);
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
		PrintFormat("[DCL] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	void ImportAll()
	{
	}

	//------------------------------------------------------------------------------------------------
	protected void Start()
	{
		Workbench.GetAbsolutePath("$DCL120Sight:", m_sRoot, true);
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

[WorkbenchPluginAttribute(name: "DCL-120: Import textures", description: "Registers and builds the DCL-120 sight textures.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF03E)]
class DCL_TextureImportPlugin : DCL_AssetImportBase
{
	override void ImportAll()
	{
		Texture(MODEL_DIR + "Data/DCL120_Reticle_A.png");
		PrintFormat("[DCL] textures finished, errors: %1", m_iErrors);
	}
}

[WorkbenchPluginAttribute(name: "DCL-120: Import models", description: "Registers the DCL-120 materials and builds its model.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF1B2)]
class DCL_ModelImportPlugin : DCL_AssetImportBase
{
	override void ImportAll()
	{
		string data = MODEL_DIR + "Data/";
		array<string> src = {};
		array<ResourceName> dst = {};
		src.Insert("DCL_Body");			dst.Insert(RegisterMaterial(data + "DCL120_Body.emat"));
		src.Insert("DCL_PrintWhite");	dst.Insert(RegisterMaterial(data + "DCL120_PrintWhite.emat"));
		src.Insert("DCL_PrintYellow");	dst.Insert(RegisterMaterial(data + "DCL120_PrintYellow.emat"));
		src.Insert("DCL_Collimator");	dst.Insert(RegisterMaterial(data + "DCL120_Collimator.emat"));
		src.Insert("DCL_Glass");		dst.Insert(RegisterMaterial(data + "DCL120_Glass.emat"));

		Model(MODEL_DIR + "DCL120.fbx", true, src, dst, false, true);
		PrintFormat("[DCL] models finished, errors: %1", m_iErrors);
	}
}
#endif
