//! Automated in-game test of a vehicle (development aid, remove from release builds).
//! Template: replace PFX with the mod's class prefix and pfxtest with its CLI flag, set VEHICLE / CREW,
//! fill in Tick() with the checks for this vehicle, save as Scripts/Game/PFX/PFX_AutoTest.c
//! (UTF-8 without BOM - never via PowerShell Set-Content).
//!
//! Runs only when the game is started with -pfxtest[=mode]. Modes in this template:
//!   (none)  spawn in front of the start camera on the ground, board a crew member as driver/pilot,
//!           start the engine, screenshots in first and third person, bone dump
//!   measure Game Master camera close-ups of local points on the vehicle, with coloured markers
//!           (placement checks: seats, action prompts, slots, rope anchors)
//! Logs "[PFX]" lines with PASS/FAIL verdicts, ends with "TEST COMPLETE ... failures=N" and closes the
//! game unless -pfxtestkeep is given. Screenshots go to <profile>\profile\PFX_<n>_<tag>.bmp.
class PFX_AutoTest
{
	static const ResourceName VEHICLE = "{0000000000000000}Prefabs/Vehicles/CHANGE_ME.et";
	static const ResourceName CREW = "{42A502E3BB727CEB}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliPilot.et";
	static const ResourceName OBSERVER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";

	protected static ref PFX_AutoTest s_Instance;

	protected string m_sMode;
	protected IEntity m_Vehicle;
	protected IEntity m_Crew;
	protected vector m_vSpawn[4];
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected int m_iBoardTries;
	protected ref array<string> m_aDone = {};
	protected ref array<ref Shape> m_aMarkers = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("pfxtest", mode);
		s_Instance = new PFX_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[PFX] scheduled, mode=" + mode);
		// give the world, the game mode and the Game Master editor time to settle
		GetGame().GetCallqueue().CallLater(s_Instance.Spawn, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[PFX] t=%1 %2", m_fTime.ToString(5, 1), msg);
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
		string path = string.Format("$profile:PFX_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	protected void Spawn()
	{
		BaseWorld world = GetGame().GetWorld();
		vector cam[4];
		world.GetCurrentCamera(cam);
		vector fwd = cam[2];
		fwd[1] = 0;
		fwd.Normalize();
		if (fwd.LengthSq() < 0.1)
			fwd = vector.Forward;

		vector pos = cam[3] + fwd * 40;
		// trace down onto whatever is there (runways and roads are entities above the terrain)
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 60, pos[2]);
		tp.End = Vector(pos[0], ground - 5, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		float frac = world.TraceMove(tp, null);
		pos[1] = tp.Start[1] - frac * 65 + 0.3;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, params.Transform);
		params.Transform[3] = pos;
		for (int i = 0; i < 4; i++)
			m_vSpawn[i] = params.Transform[i];

		m_Vehicle = GetGame().SpawnEntityPrefab(Resource.Load(VEHICLE), world, params);
		Check(m_Vehicle != null, "vehicle spawned");
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		Log("vehicle at " + pos.ToString());
		DumpSlots();

		if (m_sMode == "measure")
		{
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		// crew member beside the vehicle (4 m to its right)
		params.Transform[3] = pos + m_vSpawn[0] * 4;
		m_Crew = GetGame().SpawnEntityPrefab(Resource.Load(CREW), world, params);
		GetGame().GetCallqueue().CallLater(Board, 1500);
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the crew member in the pilot/driver seat. Retries: GetInVehicle fails while the vehicle settles.
	//! (For aircraft held in the air: zero the velocity while boarding, boarding at speed fails.)
	protected void Board()
	{
		ChimeraCharacter crew = ChimeraCharacter.Cast(m_Crew);
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!crew || !mgr)
		{
			Check(false, "crew and compartment manager exist");
			EndTest();
			return;
		}

		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		BaseCompartmentSlot seat;
		foreach (BaseCompartmentSlot slot : slots)
		{
			// PilotCompartmentSlot covers drivers too; use CargoCompartmentSlot / TurretCompartmentSlot for others
			if (!seat && PilotCompartmentSlot.Cast(slot))
				seat = slot;
		}

		bool ok = crew.GetCompartmentAccessComponent().GetInVehicle(m_Vehicle, seat, true, -1, ECloseDoorAfterActions.INVALID, false);
		if (!ok && m_iBoardTries < 10)
		{
			m_iBoardTries++;
			GetGame().GetCallqueue().CallLater(Board, 500);
			return;
		}

		Check(ok, "crew boards the pilot/driver seat");
		Possess(crew);
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	//! The local player takes over the character (first-person view from the seat) and the GM editor closes.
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
	protected void Tick()
	{
		m_fTime += 0.25;
		if (!m_Vehicle)
		{
			Check(false, "vehicle still exists");
			EndTest();
			return;
		}

		if (m_sMode == "measure")
		{
			TickMeasure();
			return;
		}

		if (m_fTime >= 1 && Once("engine"))
		{
			BaseVehicleControllerComponent ctrl = BaseVehicleControllerComponent.Cast(m_Vehicle.FindComponent(BaseVehicleControllerComponent));
			if (ctrl)
				ctrl.ForceStartEngine();
		}

		if (m_fTime >= 3 && Once("shot_seat"))
			Shot("seat_view");

		if (m_fTime >= 4 && Once("third_person"))
		{
			CameraHandlerComponent camHandler = CameraHandlerComponent.Cast(m_Crew.FindComponent(CameraHandlerComponent));
			if (camHandler)
				camHandler.SetThirdPerson(true);
		}

		if (m_fTime >= 6 && Once("shot_external"))
		{
			Shot("external");
			// replace with the vehicle's animated bones; then compare with screenshots (bones moving does
			// not prove the mesh follows them - merged meshes stay static)
			DumpBones({"CHANGE_ME_bone"});
		}

		// add vehicle-specific steps here: drive/fly, gear, doors, weapons, damage, rearm ...

		if (m_fTime >= 10 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Close-ups for placement: markers at local points, camera from eye to target (vehicle space).
	protected void TickMeasure()
	{
		if (m_fTime >= 1 && Once("markers"))
		{
			// red = anchors/slots, green = prompts, blue = secondary prompts, yellow = panels (keep this legend)
			Marker(Vector(0, 1, 0), 0xFFFF2020);
			SetCam(Vector(4, 1.5, 0), Vector(0, 1, 0));
		}

		if (m_fTime >= 2.5 && Once("shot_side"))
		{
			Shot("side_right");
			SetCam(Vector(0, 1.5, 8), Vector(0, 1, 0));
		}

		if (m_fTime >= 4 && Once("shot_front"))
			Shot("front");

		if (m_fTime >= 5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Points the Game Master camera from eyeLocal at targetLocal (vehicle space). Needs the GM editor open.
	protected void SetCam(vector eyeLocal, vector targetLocal)
	{
		SCR_ManualCamera cam = SCR_CameraEditorComponent.GetCameraInstance();
		if (!cam)
		{
			Log("no editor camera");
			return;
		}

		vector eye = m_Vehicle.CoordToParent(eyeLocal);
		vector dir = m_Vehicle.CoordToParent(targetLocal) - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		cam.SetInputEnabled(false);
		cam.SetWorldTransform(m);
		cam.SetDirty(true);
	}

	//------------------------------------------------------------------------------------------------
	//! A small always-visible sphere at a point in vehicle space.
	protected void Marker(vector local, int color)
	{
		m_aMarkers.Insert(Shape.CreateSphere(color, ShapeFlags.VISIBLE | ShapeFlags.NOOUTLINE | ShapeFlags.NOZBUFFER, m_Vehicle.CoordToParent(local), 0.015));
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpSlots()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		if (!slots)
			return;

		array<EntitySlotInfo> infos = {};
		slots.GetSlotInfos(infos);
		foreach (EntitySlotInfo info : infos)
		{
			IEntity e = info.GetAttachedEntity();
			string desc = "none";
			if (e)
				desc = e.GetPrefabData().GetPrefabName();

			Log(string.Format("slot %1 -> %2", info.GetSourceName(), desc));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpBones(array<string> names)
	{
		Animation anim = m_Vehicle.GetAnimation();
		if (!anim)
		{
			Log("no animation (vehicle destroyed?)");
			return;
		}

		foreach (string n : names)
		{
			vector m[4];
			anim.GetBoneMatrix(anim.GetBoneIndex(n), m);
			Log(string.Format("bone %1 pos %2 x %3 y %4", n, m[3], m[0], m[1]));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		Log(string.Format("TEST COMPLETE mode=%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("pfxtestkeep"))
			GetGame().GetCallqueue().CallLater(Quit, 3000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Quit()
	{
		GetGame().RequestClose();
	}
}

modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override protected void OnGameStart()
	{
		super.OnGameStart();
		if (System.IsCLIParam("pfxtest") && !System.IsConsoleApp())
			PFX_AutoTest.Start();
	}
}
