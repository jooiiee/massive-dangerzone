#ifdef WORKBENCH
//! Registers and builds the A-29 source assets (textures, materials, FBX models).
//! Command line: ArmaReforgerWorkbenchSteamDiag.exe -gproj <addon.gproj> -wbModule=ResourceManager -plugin=A29_AssetImportPlugin -a29root=<abs addon dir>
[WorkbenchPluginAttribute(name: "A-29: Import assets", description: "Registers A-29 Super Tucano textures and models and writes their materials.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF072)]
class A29_AssetImportPlugin : WorkbenchPlugin
{
	protected const string PLANE_DIR = "Assets/Vehicles/Planes/A29/";
	protected const string BOMB_DIR = "Assets/Weapons/Bombs/Mk82/";
	protected const string GUN_DIR = "Assets/Weapons/AircraftWeapons/A29/";
	protected const string GLASS_PARENT = "{40760F2E59863081}Assets/Vehicles/Helicopters/UH1H/Data/UH1_Glass.emat";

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
			PrintFormat("[A29] could not register %1", abs, level: LogLevel.ERROR);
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
	//! Registers a texture. The vanilla TextureTypes check (which picks the conversion from the _BCR/_NMO/...
	//! postfix) needs FileIO and triggers a script authorization prompt, so it only runs for new textures.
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
		PrintFormat("[A29] texture %1", id);
		return id;
	}

	//------------------------------------------------------------------------------------------------
	//! Materials (.emat) are written by the generator (gen.py) - here they are only registered.
	protected ResourceName WriteMaterial(string rel, string content = "")
	{
		MetaFile meta = Register(rel);
		if (!meta)
			return ResourceName.Empty;

		PrintFormat("[A29] material %1", meta.GetResourceID());
		return meta.GetResourceID();
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName BasicMaterial(string rel, string bcr, string extra = "")
	{
		return WriteMaterial(rel, "MatPBRBasic {\n" + extra + " BCRMap \"" + bcr + "\"\n}\n");
	}

	//------------------------------------------------------------------------------------------------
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
		PrintFormat("[A29] model %1", meta.GetResourceID());
	}

	//------------------------------------------------------------------------------------------------
	//! Model() with only the listed source materials (picked from the full source/assigned lists).
	protected void ModelWith(string rel, bool hierarchy, array<string> allSrc, array<ResourceName> allDst, array<string> used)
	{
		array<string> src = {};
		array<ResourceName> dst = {};
		foreach (int i, string name : allSrc)
		{
			if (used.Contains(name))
			{
				src.Insert(name);
				dst.Insert(allDst[i]);
			}
		}

		Model(rel, hierarchy, src, dst);
	}

	//------------------------------------------------------------------------------------------------
	void ImportAll()
	{
		m_RM = Workbench.GetModule(ResourceManager);
		m_iErrors = 0;

		string data = PLANE_DIR + "Data/";
		string body = Texture(data + "A29_Body_BCR.png");
		string wheels = Texture(data + "A29_Wheels_BCR.png");
		string cockpit = Texture(data + "A29_Cockpit_BCR.png");
		string panels = Texture(data + "A29_Panels_BCR.png");
		string dash = Texture(data + "A29_Dash_BCR.png");
		string dark = Texture(data + "A29_Dark_BCR.png");
		string blur = Texture(data + "A29_PropBlur_BCR.png");
		string blurA = Texture(data + "A29_PropBlur_A.png");
		string bomb = Texture(BOMB_DIR + "Data/Mk82_BCR.png");

		array<string> src = {};
		array<ResourceName> dst = {};

		src.Insert("A29_Body");		dst.Insert(BasicMaterial(data + "A29_Body.emat", body, " MetalnessScale 0.25\n"));
		src.Insert("A29_Wheels");	dst.Insert(BasicMaterial(data + "A29_Wheels.emat", wheels));
		src.Insert("A29_Cockpit");	dst.Insert(BasicMaterial(data + "A29_Cockpit.emat", cockpit));
		src.Insert("A29_Panels");	dst.Insert(BasicMaterial(data + "A29_Panels.emat", panels));
		src.Insert("A29_Dash");		dst.Insert(BasicMaterial(data + "A29_Dash.emat", dash));
		ResourceName darkMat = BasicMaterial(data + "A29_Dark.emat", dark);
		src.Insert("A29_Dark");		dst.Insert(darkMat);
		src.Insert("A29_Glass");	dst.Insert(WriteMaterial(data + "A29_Glass.emat", "MatPBRBasicGlass : \"" + GLASS_PARENT + "\" {\n Cull none\n}\n"));
		string blurBody = " Cull none\n Sort translucent\n BlendMode AlphaBlend\n ZBias 2\n OpacityMap \"" + blurA + "\"\n";
		src.Insert("A29_PropBlur");	dst.Insert(BasicMaterial(data + "A29_PropBlur.emat", blur, blurBody));
		Texture(data + "A29_Compass_BCR.png");
		src.Insert("A29_Compass");	dst.Insert(WriteMaterial(data + "A29_Compass.emat"));
		Texture(data + "A29_ADI_BCR.png");
		src.Insert("A29_ADI");		dst.Insert(WriteMaterial(data + "A29_ADI.emat"));
		Texture(data + "A29_ASI_BCR.png");
		src.Insert("A29_ASI");		dst.Insert(WriteMaterial(data + "A29_ASI.emat"));
		Texture(data + "A29_Annunciator_BCR.png");
		src.Insert("A29_Annunciator");	dst.Insert(WriteMaterial(data + "A29_Annunciator.emat"));
		Texture(data + "A29_AnnunciatorLit_BCR.png");
		src.Insert("A29_AnnunciatorLit");	dst.Insert(WriteMaterial(data + "A29_AnnunciatorLit.emat"));
		src.Insert("A29_Lcd");		dst.Insert(WriteMaterial(data + "A29_Lcd.emat"));     // samples "$rendertarget"

		// Each model gets only the materials it uses: assigning a material the FBX does not contain makes
		// Workbench show a "source materials deleted or renamed" warning on every import.
		ModelWith(PLANE_DIR + "A29.fbx", true, src, dst, {"A29_Body", "A29_Cockpit", "A29_Panels", "A29_Dash", "A29_Dark", "A29_Glass", "A29_Compass", "A29_ADI", "A29_ASI", "A29_Annunciator"});
		// moving parts are separate models in slots on their bones (blender/split_parts.py): the importer
		// merges meshes, so parts parented to a bone inside A29.fbx did not follow it
		array<string> bodyParts = {"A29_Prop", "A29_Pylons", "A29_Part_aileron_l_bone", "A29_Part_aileron_r_bone",
			"A29_Part_elevator_l_bone", "A29_Part_elevator_r_bone", "A29_Part_rudder_bone", "A29_Part_airbrake_bone",
			"A29_Part_gear_nose", "A29_Part_gear_door_nose", "A29_Part_gear_main_l", "A29_Part_gear_main_r", "A29_Part_flap_l_bone", "A29_Part_flap_r_bone"};
		foreach (string part : bodyParts)
		{
			ModelWith(PLANE_DIR + part + ".fbx", false, src, dst, {"A29_Body"});
		}

		ModelWith(PLANE_DIR + "A29_PropBlur.fbx", false, src, dst, {"A29_PropBlur"});
		ModelWith(PLANE_DIR + "A29_Part_stick.fbx", false, src, dst, {"A29_Cockpit"});
		ModelWith(PLANE_DIR + "A29_Part_compass.fbx", false, src, dst, {"A29_Compass"});
		ModelWith(PLANE_DIR + "A29_Part_compass_rear.fbx", false, src, dst, {"A29_Compass"});
		ModelWith(PLANE_DIR + "A29_Part_adi.fbx", false, src, dst, {"A29_ADI"});
		ModelWith(PLANE_DIR + "A29_Part_asi.fbx", false, src, dst, {"A29_ASI"});
		for (int lamp = 1; lamp <= 10; lamp++)
		{
			ModelWith(PLANE_DIR + "A29_Lamp_" + lamp.ToString() + ".fbx", false, src, dst, {"A29_AnnunciatorLit"});
		}
		ModelWith(PLANE_DIR + "A29_Part_lcd.fbx", false, src, dst, {"A29_Lcd"});
		ModelWith(PLANE_DIR + "A29_Part_wheel_nose.fbx", false, src, dst, {"A29_Wheels"});
		ModelWith(PLANE_DIR + "A29_Part_wheel_main_l.fbx", false, src, dst, {"A29_Wheels", "A29_Dark"});
		ModelWith(PLANE_DIR + "A29_Part_wheel_main_r.fbx", false, src, dst, {"A29_Wheels", "A29_Dark"});

		array<string> bombSrc = {"Mk82_Body"};
		array<ResourceName> bombDst = {BasicMaterial(BOMB_DIR + "Data/Mk82_Body.emat", bomb)};
		Model(BOMB_DIR + "Mk82.fbx", false, bombSrc, bombDst);

		array<string> rackSrc = {"A29_Dark"};
		array<ResourceName> rackDst = {darkMat};
		Model(BOMB_DIR + "Mk82_Rack.fbx", false, rackSrc, rackDst);
		Model(GUN_DIR + "A29_M3P.fbx", true, rackSrc, rackDst);
		Model(GUN_DIR + "A29_Hardpoints.fbx", false, rackSrc, rackDst);

		Texture(data + "A29_Pipper_UI.png");
		Texture("UI/Textures/EditorPreviews/A29_SuperTucano_Preview_UI.png", false);

		MetaFile sound = Register("Sounds/Vehicles/Planes/A29/A29_Engine.acp");
		if (sound)
			PrintFormat("[A29] sound %1", sound.GetResourceID());

		PrintFormat("[A29] import finished, errors: %1", m_iErrors);
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		string absRoot;
		Workbench.GetAbsolutePath("$SuperTucano:", absRoot, true);
		m_sRoot = absRoot;
		ImportAll();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		if (!rm.GetCmdLine("-a29root", m_sRoot))
			Workbench.GetAbsolutePath("$SuperTucano:", m_sRoot, true);

		ImportAll();
		// Resource builds are queued and processed by the Workbench main loop, so we do not exit here.
		// The calling script closes Workbench once the built .xob/.edds files appear on disk.
	}
}
#endif
