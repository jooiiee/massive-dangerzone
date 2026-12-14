//! Automated in-game test of the Natureza Lawn compass (development aid). Runs only with -slvtest[=mode] and never
//! on a console app (dedicated server), so it may stay in published builds (user decision 2026-10-12).
//! Mode (none): US rifleman on the runway, compass in hand at N / E / S / W (idle + raised), the map compass
//! (flat look) at the start angle and turned to 65 deg, then both overridden compasses (US SY183 and Soviet
//! Adrianov) on the ground under a script camera.
//! Logs "[SLV]" lines (PASS/FAIL), ends with "TEST COMPLETE ... failures=N" and closes the game unless
//! -slvtestkeep is given. Screenshots: <profile>\profile\SLV_<n>_<tag>.bmp.
class SLV_AutoTest
{
	static const ResourceName CHARACTER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const ResourceName COMPASS = "{61D4F80E49BF9B12}Prefabs/Items/Equipment/Compass/Compass_SY183.et";
	static const ResourceName COMPASS_SOVIET = "{7CEF68E2BC68CE71}Prefabs/Items/Equipment/Compass/Compass_Adrianov.et";

	protected static ref SLV_AutoTest s_Instance;

	protected string m_sMode;
	protected ChimeraCharacter m_Char;
	protected IEntity m_Compass;
	protected IEntity m_GroundCompass;
	protected IEntity m_GroundSoviet;
	protected SCR_GadgetManagerComponent m_GadgetMgr;
	protected CameraBase m_Cam;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};
	protected ref array<vector> m_aRunwayMarks = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("slvtest", mode);
		s_Instance = new SLV_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[SLV] scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Spawn, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[SLV] t=%1 %2", m_fTime.ToString(5, 1), msg);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(bool ok, string what)
	{
		if (ok)
		{
			Log("PASS " + what);
			return;
		}

		m_iFails++;
		Log("FAIL " + what);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Once(string key)
	{
		if (m_aDone.Contains(key))
			return false;

		m_aDone.Insert(key);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Shot(string tag)
	{
		m_iShot++;
		string path = string.Format("$profile:SLV_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the mouse pointer in the bottom-left corner of the window (user rule 2026-10-12, CLAUDE.md): from the
	//! middle it hovers over things (GM info cards, map tools) and covers the subject; the GM hover traces the world
	//! even through toolbars, bottom left was clean. The map compass opens top left, away from this corner.
	protected void ParkCursor()
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		InputManager input = GetGame().GetInputManager();
		if (!workspace || !input || !input.GetMouseDeviceHandler())
			return;

		input.GetMouseDeviceHandler().SetCursorPosition(2, workspace.GetHeight() - 2);
	}

	//------------------------------------------------------------------------------------------------
	protected vector GroundPos(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 60, pos[2]);
		tp.End = Vector(pos[0], ground - 5, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		float frac = world.TraceMove(tp, null);
		pos[1] = tp.Start[1] - frac * 65;
		return pos;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectRunwayMark(IEntity e)
	{
		VObject obj = e.GetVObject();
		if (!obj)
			return true;

		string res = obj.GetResourceName();
		if (res.Contains("Markings/Runway/Runway_Line") || res.Contains("Markings/Runway/Runway_Number"))
			m_aRunwayMarks.Insert(e.GetOrigin());

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Longest pair of runway marking decals (flat, treeless ground; same as SKZ_AutoTest). The first run spawned
	//! at the start camera, the ground trace hit a tree crown and the rifleman fell to his death.
	protected bool FindRunway(BaseWorld world, out vector start, out vector dir)
	{
		vector mins, maxs;
		world.GetBoundBox(mins, maxs);
		world.QueryEntitiesByAABB(mins, maxs, CollectRunwayMark);
		Log("runway marks found: " + m_aRunwayMarks.Count());
		if (m_aRunwayMarks.Count() < 2)
			return false;

		float best;
		vector a, b;
		foreach (vector p : m_aRunwayMarks)
		{
			foreach (vector q : m_aRunwayMarks)
			{
				float d = vector.DistanceXZ(p, q);
				if (d > best && d < 3500)
				{
					best = d;
					a = p;
					b = q;
				}
			}
		}

		if (best < 200)
			return false;

		dir = (b - a);
		dir[1] = 0;
		dir.Normalize();
		start = a + dir * 60;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Spawn()
	{
		BaseWorld world = GetGame().GetWorld();
		vector start, fwd;
		if (!FindRunway(world, start, fwd))
		{
			Log("no runway found - spawning in front of the start camera");
			vector cam[4];
			world.GetCurrentCamera(cam);
			fwd = cam[2];
			fwd[1] = 0;
			fwd.Normalize();
			if (fwd.LengthSq() < 0.1)
				fwd = vector.Forward;

			start = cam[3] + fwd * 15;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, params.Transform);
		params.Transform[3] = GroundPos(start) + Vector(0, 0.1, 0);
		m_Char = ChimeraCharacter.Cast(GetGame().SpawnEntityPrefab(Resource.Load(CHARACTER), world, params));
		Check(m_Char != null, "character spawned");
		if (!m_Char)
		{
			EndTest();
			return;
		}

		Possess(m_Char);
		GetGame().GetCallqueue().CallLater(Prepare, 2000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Possess(IEntity character)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		pc.SetPossessedEntity(character);
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (core)
		{
			SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
			if (editor)
				editor.Close();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Finds the rifleman's compass (adds one if the loadout has none) and logs which model it uses.
	protected void Prepare()
	{
		CharacterControllerComponent ctrl = m_Char.GetCharacterController();
		Check(ctrl && !ctrl.IsDead(), "character alive after spawning");
		if (!ctrl || ctrl.IsDead())
		{
			EndTest();
			return;
		}

		m_GadgetMgr = SCR_GadgetManagerComponent.GetGadgetManager(m_Char);
		if (m_GadgetMgr)
			m_Compass = m_GadgetMgr.GetGadgetByType(EGadgetType.COMPASS);

		if (!m_Compass)
		{
			Log("loadout has no compass - adding one");
			m_Compass = GetGame().SpawnEntityPrefab(Resource.Load(COMPASS), GetGame().GetWorld());
			SCR_InventoryStorageManagerComponent inv = SCR_InventoryStorageManagerComponent.Cast(m_Char.FindComponent(SCR_InventoryStorageManagerComponent));
			if (inv && m_Compass)
				inv.InsertItem(m_Compass);
		}

		Check(m_Compass != null, "character has a compass");
		if (!m_Compass)
		{
			EndTest();
			return;
		}

		string mesh = "none";
		VObject vobj = m_Compass.GetVObject();
		if (vobj)
			mesh = vobj.GetResourceName();

		Log("compass prefab " + m_Compass.GetPrefabData().GetPrefabName() + " mesh " + mesh);
		Check(mesh.Contains("Natureza_Lawn"), "compass uses the Natureza Lawn model");
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Face(float headingDeg)
	{
		vector m[4];
		Math3D.AnglesToMatrix(Vector(headingDeg, 0, 0), m);
		m[3] = m_Char.GetOrigin();
		m_Char.Teleport(m);
	}

	//------------------------------------------------------------------------------------------------
	protected void LogNeedle(string tag)
	{
		float needle = -9999;
		SignalsManagerComponent sig = SignalsManagerComponent.Cast(m_Compass.FindComponent(SignalsManagerComponent));
		if (sig)
		{
			int idx = sig.FindSignal("Needle");
			if (idx != -1)
				needle = sig.GetSignalValue(idx);
		}

		string bone = "no animation";
		Animation anim = m_Compass.GetAnimation();
		if (anim)
		{
			vector bm[4];
			anim.GetBoneMatrix(anim.GetBoneIndex("i_needle"), bm);
			bone = string.Format("needle bone fwd %1", bm[2]);
		}

		Log(string.Format("%1: char ypr %2 compass ypr %3 Needle signal %4 %5", tag, m_Char.GetYawPitchRoll(), m_Compass.GetYawPitchRoll(), needle, bone));
		// SCR_CompassComponent: needle angle = -yaw of the compass (settles within ~1 s, may wobble a few degrees)
		float expected = -m_Compass.GetYawPitchRoll()[0];
		float diff = Math.AbsFloat(Math.Repeat(needle - expected + 180, 360) - 180);
		Check(diff < 10, string.Format("%1: needle %2 deg vs expected %3 deg", tag, needle.ToString(6, 1), expected.ToString(6, 1)));
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_MapCompassUI MapCompassUI()
	{
		SCR_MapEntity mapEnt = SCR_MapEntity.GetMapInstance();
		if (!mapEnt)
			return null;

		return SCR_MapCompassUI.Cast(mapEnt.GetMapUIComponent(SCR_MapCompassUI));
	}

	//------------------------------------------------------------------------------------------------
	protected void FreeCam(vector eye, vector target)
	{
		vector dir = target - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Forward, m);
		if (Math.AbsFloat(dir[1]) < 0.95)
			Math3D.DirectionAndUpMatrix(dir, vector.Up, m);

		m[3] = eye;
		if (!m_Cam)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			for (int i = 0; i < 4; i++)
				params.Transform[i] = m[i];

			m_Cam = CameraBase.Cast(GetGame().SpawnEntity(CameraBase, GetGame().GetWorld(), params));
			if (!m_Cam)
			{
				Log("could not create a script camera");
				return;
			}
		}

		m_Cam.SetWorldTransform(m);
		GetGame().GetCameraManager().SetCamera(m_Cam);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fTime += 0.25;
		ParkCursor();

		if (!m_Char || !m_Compass)
		{
			Check(false, "character and compass still exist");
			EndTest();
			return;
		}

		if (m_fTime >= 0.5 && Once("equip"))
			m_GadgetMgr.SetGadgetMode(m_Compass, EGadgetMode.IN_HAND);

		// 4 headings, 7 s each: face, idle shot, raise, raised shot, lower
		array<float> headings = {0, 90, 180, 270};
		array<string> headingNames = {"N", "E", "S", "W"};
		for (int i = 0; i < 4; i++)
		{
			float t0 = 2 + i * 7;
			string h = headingNames[i];
			if (m_fTime >= t0 && Once("face_" + h))
				Face(headings[i]);

			if (m_fTime >= t0 + 2.5 && Once("idle_" + h))
			{
				LogNeedle("idle " + h);
				Shot("hand_idle_" + h);
			}

			if (m_fTime >= t0 + 3 && Once("raise_" + h))
				m_GadgetMgr.SetGadgetADS(true);

			if (m_fTime >= t0 + 5.5 && Once("raised_" + h))
			{
				LogNeedle("raised " + h);
				Shot("hand_raised_" + h);
			}

			if (m_fTime >= t0 + 6 && Once("lower_" + h))
				m_GadgetMgr.SetGadgetADS(false);
		}

		// map with the compass tool: at the player's heading (0), then turned to 65 deg
		if (m_fTime >= 31 && Once("map_open"))
		{
			m_GadgetMgr.RemoveHeldGadget();
			Face(0);
			GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.MapMenu);
		}

		if (m_fTime >= 34 && Once("map_compass"))
		{
			SCR_MapCompassUI ui = MapCompassUI();
			Check(ui != null, "map compass UI component found");
			if (ui)
				ui.SLV_TestSetVisible(true);
		}

		if (m_fTime >= 37 && Once("map_0"))
		{
			SCR_MapCompassUI ui0 = MapCompassUI();
			if (ui0)
				Log("map compass angle at start " + ui0.SLV_GetAngle().ToString());

			Shot("map_0");
		}

		if (m_fTime >= 37.5 && Once("map_65"))
		{
			SCR_MapCompassUI ui65 = MapCompassUI();
			if (ui65)
				ui65.SLV_SetAngle(65);
		}

		if (m_fTime >= 40 && Once("map_65_shot"))
		{
			SCR_MapCompassUI uiShot = MapCompassUI();
			if (uiShot)
			{
				Check(uiShot.SLV_IsPlateShown(), "map compass plate image shown");
				Check(Math.AbsFloat(uiShot.SLV_GetAngle() - 65) < 0.5, "map compass turned to 65 deg");
			}

			Shot("map_65");
		}

		if (m_fTime >= 43 && Once("map_close"))
			GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.MapMenu);

		// both overridden compasses on the ground (US left, Soviet right), script camera
		if (m_fTime >= 44 && Once("ground_spawn"))
		{
			vector fwd = m_Char.GetTransformAxis(2);
			vector rgt = m_Char.GetTransformAxis(0);
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.DirectionAndUpMatrix(vector.Forward, vector.Up, params.Transform);
			params.Transform[3] = GroundPos(m_Char.GetOrigin() + fwd * 2 - rgt * 0.04) + Vector(0, 0.05, 0);
			m_GroundCompass = GetGame().SpawnEntityPrefab(Resource.Load(COMPASS), GetGame().GetWorld(), params);
			params.Transform[3] = GroundPos(m_Char.GetOrigin() + fwd * 2 + rgt * 0.04) + Vector(0, 0.05, 0);
			m_GroundSoviet = GetGame().SpawnEntityPrefab(Resource.Load(COMPASS_SOVIET), GetGame().GetWorld(), params);
			Check(m_GroundCompass != null && m_GroundSoviet != null, "US and Soviet compasses spawned");
			if (m_GroundSoviet && m_GroundSoviet.GetVObject())
			{
				string sovietMesh = m_GroundSoviet.GetVObject().GetResourceName();
				Log("Soviet compass mesh " + sovietMesh);
				Check(sovietMesh.Contains("Natureza_Lawn"), "Soviet compass uses the Natureza Lawn model");
			}
		}

		if (m_fTime >= 46 && m_GroundCompass && m_GroundSoviet && Once("ground_top"))
		{
			vector c = (m_GroundCompass.GetOrigin() + m_GroundSoviet.GetOrigin()) * 0.5;
			FreeCam(c + Vector(0, 0.45, 0.02), c + Vector(0, 0, 0.02));
		}

		if (m_fTime >= 48 && Once("ground_top_shot"))
			Shot("ground_top");

		if (m_fTime >= 48.5 && m_GroundCompass && Once("ground_oblique"))
		{
			vector c2 = m_GroundCompass.GetOrigin();
			FreeCam(c2 + Vector(-0.2, 0.22, -0.25), c2 + Vector(0, 0.01, 0.02));
		}

		if (m_fTime >= 50.5 && Once("ground_oblique_shot"))
			Shot("ground_oblique");

		if (m_fTime >= 52 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		Log(string.Format("TEST COMPLETE mode=%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("slvtestkeep"))
			GetGame().GetCallqueue().CallLater(Quit, 3000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Quit()
	{
		GetGame().RequestClose();
	}
}

//! Test hook: lets the harness open the map compass tool without the tool-menu click.
modded class SCR_MapCompassUI
{
	//------------------------------------------------------------------------------------------------
	void SLV_TestSetVisible(bool visible)
	{
		SetVisible(visible);
	}
}

modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override protected void OnGameStart()
	{
		super.OnGameStart();
		if (System.IsCLIParam("slvtest") && !System.IsConsoleApp())
			SLV_AutoTest.Start();
	}
}
