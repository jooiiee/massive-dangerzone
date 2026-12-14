#ifdef WORKBENCH
//! Registers and builds the mod's source assets (textures, materials, FBX models). No FileIO anywhere:
//! FileIO in a plugin triggers Workbench's "Script Authorization Required" dialog (never click it).
//! Materials (.emat) are written by gen.py from templates; here they are only registered.
//! Command line (via wb.ps1): -wbModule=ResourceManager -plugin=FAV_AssetImportPlugin
//!   wb.ps1 -Mod ChenowthFAV -Plugin FAV_AssetImportPlugin -WaitFiles <rel .xob/.edds paths> -DoneMarker "[FAV] import finished"
//! Builds are queued and finish after RunCommandline returns, so the plugin does not exit Workbench:
//! wb.ps1 waits for the output files (delete the old .xob first when rebuilding a model).
//! Two passes: -favphase=tex registers the textures, then gen.py writes the .emat files, then a normal run
//! registers materials and builds the models.
[WorkbenchPluginAttribute(name: "FAV: Import assets", description: "Registers ChenowthFAV textures and models and assigns their materials.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF1B9)]
class FAV_AssetImportPlugin : WorkbenchPlugin
{
	protected const string MODEL_DIR = "Assets/Vehicles/Wheeled/ChenowthFAV/";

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
			PrintFormat("[FAV] could not register %1", abs, level: LogLevel.ERROR);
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
		PrintFormat("[FAV] texture %1", id);
		return id;
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName RegisterMaterial(string rel)
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return ResourceName.Empty;

		PrintFormat("[FAV] material %1", meta.GetResourceID());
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
		PrintFormat("[FAV] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	void ImportAll()
	{
		m_RM = Workbench.GetModule(ResourceManager);
		m_iErrors = 0;

		string data = MODEL_DIR + "Data/";
		// 1. textures first (the .emat templates reference their .edds GUIDs)
		Texture(data + "FAV_Props_BCR.png");		// atlas of all textured fal parts (tex_fav.py)
		Texture(data + "FAV_Extinguisher_BCR.png");	// downloaded extinguisher, baked (blender/prep_downloads.py)
		Texture(data + "FAV_SeatBride_BCR.png");		// downloaded Bride seat, recoloured black (D13, tools/recolor_seat.py)

		// -favphase=tex: stop here so gen.py can write the materials with the new texture GUIDs
		string phase;
		System.GetCLIParam("favphase", phase);
		if (phase == "tex")
		{
			PrintFormat("[FAV] import finished (textures only), errors: %1", m_iErrors);
			return;
		}

		// 2. materials, keyed by the FBX source material names (prep_fav.py logs which model uses which):
		//    assigning a source material the FBX lacks pops a blocking "Deleted materials" dialog
		// (no FAV_Props: the last fal parts on the body - radio, ammo cans - are vanilla slot props since D8/D12; assigning a
		// source material the FBX lacks pops the blocking "Deleted materials" dialog)
		array<string> bodySrc = {"FAV_Body", "FAV_EngineMetal", "FAV_Frame", "FAV_Light", "FAV_Mesh", "FAV_SeatBride", "FAV_SeatFrame", "FAV_Steel", "FAV_Tyre"};
		array<ResourceName> bodyDst = {};
		foreach (string m : bodySrc)
		{
			bodyDst.Insert(RegisterMaterial(data + m + ".emat"));
		}
		// desert tan scheme: only swapped in by ChenowthFAV_Tan.et
		array<string> tan = {"FAV_Frame_Tan", "FAV_Body_Tan", "FAV_Mesh_Tan"};
		foreach (string t : tan)
		{
			RegisterMaterial(data + t + ".emat");
		}
		// steering wheel model (FIXLIST F5): own model in a slot on the v_steering_wheel bone
		array<string> steerSrc = {"FAV_Frame", "FAV_Steel", "FAV_Tyre"};
		array<ResourceName> steerDst = {bodyDst[bodySrc.Find("FAV_Frame")], bodyDst[bodySrc.Find("FAV_Steel")], bodyDst[bodySrc.Find("FAV_Tyre")]};

		// 3. models: the body keeps its hierarchy (wheel + steering bones). The wheels are the vanilla M151A2 ones (F12).
		Model(MODEL_DIR + "ChenowthFAV.fbx", true, bodySrc, bodyDst);
		Model(MODEL_DIR + "FAV_SteeringWheel.fbx", false, steerSrc, steerDst);
		// fire extinguisher (F6): downloaded CC BY model, one baked material
		array<string> extSrc = {"FAV_Extinguisher"};
		array<ResourceName> extDst = {RegisterMaterial(data + "FAV_Extinguisher.emat")};
		Model(MODEL_DIR + "FAV_Extinguisher.fbx", false, extSrc, extDst);
		// M249 pintle (post + skeleton, swivel, yoke) copied from the Jackal: its source material is "Jackal_Metal";
		// FAV_PintleMk19 = the same without the post, pivots 0.12 lower (F8, blender/make_pintle_mk19.py)
		array<string> pintleSrc = {"Jackal_Metal"};
		array<ResourceName> pintleDst = {bodyDst[bodySrc.Find("FAV_Frame")]};
		Model(MODEL_DIR + "FAV_Pintle.fbx", true, pintleSrc, pintleDst);
		Model(MODEL_DIR + "FAV_PintleMk19.fbx", true, pintleSrc, pintleDst);
		Model(MODEL_DIR + "FAV_PintleSwivel.fbx", false, pintleSrc, pintleDst);
		Model(MODEL_DIR + "FAV_PintleYoke.fbx", false, pintleSrc, pintleDst);
		// E12 (user 2026-10-14): the Mk19's front sight, a copy of the Sd.Kfz. 222 iron sight post (shared JMK weapon,
		// jackal/blender/build_mk19_frontsight.py), dark engine metal
		array<string> fsSrc = {"JMK_SightMetal"};
		array<ResourceName> fsDst = {bodyDst[bodySrc.Find("FAV_EngineMetal")]};
		Model("Assets/Weapons/JMK/JMK_Mk19_FrontSight.fbx", false, fsSrc, fsDst);

		PrintFormat("[FAV] import finished, errors: %1", m_iErrors);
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
