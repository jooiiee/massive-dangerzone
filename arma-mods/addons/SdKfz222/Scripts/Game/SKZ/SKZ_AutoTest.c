//! Automated in-game test of the Sd.Kfz. 222 (development aid; stays in published builds - runs only with -skztest).
//! Runs only when the game is started with -skztest[=mode]. Modes:
//!   spawn   (default) US variant with driver + gunner on the airfield runway: slots, crew positions, exterior Game
//!           Master camera shots, gun fires, scripted drive (forward), first-person views of driver and gunner
//!   getin   empty vehicle with a coloured sphere on every action context (get-in prompts etc.), side/top shots
//!   gmbrowser  no vehicle: logs whether the 222 is in the vehicle catalogs, the GM placing list and the content
//!           browser (filter + search "222"), then opens the browser for a screenshot
//!   drivereye  driver seated: real first-person camera position/pitch logged, level views from it and 8/16 cm lower
//!   sight   gunner ADS: bore lines of KwK and coax vs the sight line, previews from candidate sight positions
//!   reload  gunner empties the KwK, then the coax, and reloads (input path, then DoReloadWeaponWith); logs each step
//!   steer   222 + vanilla BRDM-2 parked, steering 0/+1/-1: v_steering_wheel bone of both + wheel shots; light slots
//!   riders  four characters on the exterior rider seats (fenders): hips/head positions + screenshots from all sides
//!   manual  the vehicle on the runway with the GM camera on it, nothing automated; the game stays open
//! Logs "[SKZ]" lines with PASS/FAIL verdicts, ends with "TEST COMPLETE ... failures=N" and closes the game unless
//! -skztestkeep is given. Screenshots go to <profile>\profile\SKZ_<variant>_<n>_<tag>.bmp.
class SKZ_AutoTest
{
	protected static ref SKZ_AutoTest s_Instance;

	static const ResourceName VEHICLE = "{16558D5F65796573}Prefabs/Vehicles/Wheeled/SdKfz222/SdKfz222_US.et";
	static const ResourceName BRDM = "{254289B9C09904AB}Prefabs/Vehicles/Wheeled/BRDM2/BRDM2.et";
	static const ResourceName VEH_USSR = "{F41879DFDF9B0684}Prefabs/Vehicles/Wheeled/SdKfz222/SdKfz222_USSR.et";
	static const ResourceName VEH_FIA = "{93F653B1E7A8BA62}Prefabs/Vehicles/Wheeled/SdKfz222/SdKfz222_FIA.et";
	static const ResourceName CREW = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";

	protected string m_sMode;
	protected string m_sVariant = "spawn";
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};
	protected ref array<vector> m_aRunwayMarks = {};
	protected IEntity m_Vehicle;
	protected ResourceName m_Prefab = VEHICLE;
	protected float m_fNextDriveLog;
	protected ref array<IEntity> m_aCrew = {};
	protected ref array<IEntity> m_aExtra = {};
	protected ref array<BaseCompartmentSlot> m_aSeats = {};
	protected ref array<string> m_aSeatNames = {};
	protected int m_iBoardTries;
	protected int m_iAmmo;
	protected ref array<ref Shape> m_aMarkers = {};
	protected ref array<int> m_aMarkerColours = {0xFFFF0000, 0xFF00FF00, 0xFF0000FF, 0xFFFFFF00, 0xFFFF00FF, 0xFF00FFFF, 0xFFFF8000, 0xFFFFFFFF};
	protected ref array<string> m_aMarkerNames = {"red", "green", "blue", "yellow", "magenta", "cyan", "orange", "white"};
	protected CameraBase m_ScriptCam;		//!< level views from the driver's eye (the GM camera is gone while possessed)
	protected vector m_vDriverEye;
	protected float m_fDriverFov;
	protected int m_iReloadFrames;

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("skztest", mode);
		s_Instance = new SKZ_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[SKZ] scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Begin, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[SKZ] t=%1 %2", m_fTime.ToString(5, 1), msg);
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
	//! GM view: hovering a vehicle/character opens its info card over it. Park the pointer ONCE right before each shot
	//! (DEV rule 2026-10-12/13: never on a loop) on a screen corner whose view ray hits only terrain/sky.
	protected void ParkCursor()
	{
		MouseDeviceHandler mouse = GetGame().GetInputManager().GetMouseDeviceHandler();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!mouse || !workspace)
			return;

		float w, h;
		workspace.GetScreenSize(w, h);
		array<float> xs = {2, w - 2, 2, w - 2};
		array<float> ys = {h - 2, h - 2, 2, 2};
		for (int i = 0; i < xs.Count(); i++)
		{
			if (CornerIsClear(workspace, xs[i], ys[i]))
			{
				mouse.SetCursorPosition(xs[i], ys[i]);
				return;
			}
		}

		mouse.SetCursorPosition(2, h - 2);
		Log("no clear corner for the pointer - check the shot for an info card");
	}

	//------------------------------------------------------------------------------------------------
	//! True when the camera ray through this screen point hits no vehicle or character within 300 m.
	protected bool CornerIsClear(WorkspaceWidget workspace, float px, float py)
	{
		BaseWorld world = GetGame().GetWorld();
		vector dir;
		vector start = workspace.ProjScreenToWorld(workspace.DPIUnscale(px), workspace.DPIUnscale(py), dir, world, -1);
		TraceParam tp = new TraceParam();
		tp.Start = start;
		tp.End = start + dir * 300;
		tp.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		world.TraceMove(tp, null);
		IEntity hit = tp.TraceEnt;
		while (hit)
		{
			if (Vehicle.Cast(hit) || ChimeraCharacter.Cast(hit) || Turret.Cast(hit))
				return false;

			hit = hit.GetParent();
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Shot(string tag)
	{
		ParkCursor();
		m_iShot++;
		tag.Replace("#", "_");
		tag.Replace(":", "_");
		string path = string.Format("$profile:SKZ_%1_%2_%3", m_sVariant, m_iShot, tag);
		// one frame later, so the pointer has moved before the picture is taken
		GetGame().GetCallqueue().CallLater(TakeShot, 150, false, path);
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeShot(string path)
	{
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	protected vector GroundAt(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 60, pos[2]);
		tp.End = Vector(pos[0], ground - 5, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		float frac = world.TraceMove(tp, null);
		pos[1] = tp.Start[1] - frac * 65 + 0.3;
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
	//! Longest pair of runway marking decals: start position + heading along it (flat, treeless ground).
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
	protected void SpawnVehicle()
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector start, dir;
		if (!FindRunway(GetGame().GetWorld(), start, dir))
		{
			vector cam[4];
			GetGame().GetWorld().GetCurrentCamera(cam);
			dir = cam[2];
			dir[1] = 0;
			dir.Normalize();
			start = cam[3] + dir * 25;
		}

		Math3D.DirectionAndUpMatrix(dir, vector.Up, params.Transform);
		params.Transform[3] = GroundAt(start);
		m_Vehicle = GetGame().SpawnEntityPrefab(Resource.Load(m_Prefab), GetGame().GetWorld(), params);
		Check(m_Vehicle != null, "spawned " + m_Prefab);
	}

	//------------------------------------------------------------------------------------------------
	protected void Begin()
	{
		if (m_sMode == "")
			m_sMode = "spawn";

		m_sVariant = m_sMode;
		// brdm: the same sequence on the vanilla BRDM-2 (reference for the scripted drive / ADS)
		if (m_sMode == "brdm")
		{
			m_Prefab = BRDM;
			m_sMode = "spawn";
		}

		// reloadbrdm: the reload test on the vanilla BRDM-2 (does the gunner's reload input work there?)
		if (m_sMode == "reloadbrdm")
		{
			m_Prefab = BRDM;
			m_sMode = "reload";
		}

		// perf / perfbrdm: acceleration, top speed and turning circle (driver only, scripted inputs)
		if (m_sMode == "perfbrdm")
		{
			m_Prefab = BRDM;
			m_sMode = "perf";
		}

		// gmbrowser: is the 222 in the vehicle catalogs, the GM placing list and the content browser? (FIXLIST 1)
		if (m_sMode == "gmbrowser")
		{
			GMBrowserCheck(0);
			return;
		}

		SpawnVehicle();
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		DumpSlots(m_Vehicle);
		if (m_sMode == "manual")
		{
			GetGame().GetCallqueue().CallLater(ManualCam, 1500);
			return;
		}

		if (m_sMode == "multi")
		{
			// USSR and FIA variants next to the US one (several instances + faction variants)
			vector m[4];
			m_Vehicle.GetWorldTransform(m);
			EntitySpawnParams p2 = new EntitySpawnParams();
			p2.TransformMode = ETransformMode.WORLD;
			Math3D.DirectionAndUpMatrix(m[2], vector.Up, p2.Transform);
			p2.Transform[3] = GroundAt(m[3] + m[0] * 5);
			m_aExtra.Insert(GetGame().SpawnEntityPrefab(Resource.Load(VEH_USSR), GetGame().GetWorld(), p2));
			p2.Transform[3] = GroundAt(m[3] + m[0] * 10);
			m_aExtra.Insert(GetGame().SpawnEntityPrefab(Resource.Load(VEH_FIA), GetGame().GetWorld(), p2));
			Check(m_aExtra[0] != null && m_aExtra[1] != null, "USSR and FIA variants spawned");
		}

		if (m_sMode == "perf")
			GetGame().GetCallqueue().CallLater(DriveFrame, 0, true);

		if (m_sMode == "steer")
		{
			// reference BRDM-2 parked 6 m to the right, both steered every frame by SteerFrame
			vector sm[4];
			m_Vehicle.GetWorldTransform(sm);
			EntitySpawnParams sp = new EntitySpawnParams();
			sp.TransformMode = ETransformMode.WORLD;
			Math3D.DirectionAndUpMatrix(sm[2], vector.Up, sp.Transform);
			sp.Transform[3] = GroundAt(sm[3] + sm[0] * 6);
			m_aExtra.Insert(GetGame().SpawnEntityPrefab(Resource.Load(BRDM), GetGame().GetWorld(), sp));
			GetGame().GetCallqueue().CallLater(SteerFrame, 0, true);
		}

		if (m_sMode == "spawn" || m_sMode == "riders" || m_sMode == "drivereye" || m_sMode == "sight" || m_sMode == "reload"
			|| m_sMode == "armor")
		{
			if (m_sMode == "riders")
				CollectRiders();
			else
				CollectSeats();

			vector m[4];
			m_Vehicle.GetWorldTransform(m);
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.DirectionAndUpMatrix(m[2], vector.Up, params.Transform);
			for (int i = 0; i < m_aSeats.Count(); i++)
			{
				params.Transform[3] = GroundAt(m[3] + m[0] * (4 + i));
				m_aCrew.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params));
			}

			GetGame().GetCallqueue().CallLater(Board, 1500);
		}

		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void ManualCam()
	{
		SetCam(Vector(-6, 3.0, 6), Vector(0, 1.0, 0));
		Log("manual session ready - no automated steps");
	}

	//------------------------------------------------------------------------------------------------
	//! Driver and gunner seats only (the inherited BRDM-2 cargo seat is unused).
	protected void CollectSeats()
	{
		AddSeats(m_Vehicle, "vehicle");
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("Turret");
		if (info && info.GetAttachedEntity())
			AddSeats(info.GetAttachedEntity(), "turret");

		Check(m_aSeats.Count() == 2, string.Format("2 crew positions: driver + gunner (found %1)", m_aSeats.Count()));
	}

	//------------------------------------------------------------------------------------------------
	protected void AddSeats(IEntity owner, string tag)
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(owner.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!mgr)
			return;

		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		foreach (int i, BaseCompartmentSlot s : slots)
		{
			string type = s.Type().ToString();
			Log(string.Format("compartment %1#%2 %3", tag, i, type));
			if (m_aSeats.Contains(s) || type.Contains("Cargo"))
				continue;

			m_aSeats.Insert(s);
			m_aSeatNames.Insert(string.Format("%1#%2:%3", tag, i, type));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Board()
	{
		int seated;
		foreach (int i, IEntity c : m_aCrew)
		{
			ChimeraCharacter ch = ChimeraCharacter.Cast(c);
			if (!ch || i >= m_aSeats.Count())
				continue;

			if (m_aSeats[i].GetOccupant() == ch)
			{
				seated++;
				continue;
			}

			ch.GetCompartmentAccessComponent().GetInVehicle(m_aSeats[i].GetOwner(), m_aSeats[i], true, -1, ECloseDoorAfterActions.INVALID, false);
		}

		if (seated < m_aSeats.Count() && m_iBoardTries < 12)
		{
			m_iBoardTries++;
			GetGame().GetCallqueue().CallLater(Board, 500);
			return;
		}

		foreach (int i, BaseCompartmentSlot s : m_aSeats)
		{
			IEntity occ = s.GetOccupant();
			Check(occ != null, "crew in " + m_aSeatNames[i]);
			if (!occ)
				continue;

			vector local = m_Vehicle.CoordToLocal(occ.GetOrigin());
			Log(string.Format("seat %1 occupant root at %2 (vehicle space)", m_aSeatNames[i], local));
			Check(local[1] > 0.5, "occupant of " + m_aSeatNames[i] + " is inside the vehicle");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent TurretCtrl()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("Turret");
		if (!info || !info.GetAttachedEntity())
			return null;

		return TurretControllerComponent.Cast(info.GetAttachedEntity().FindComponent(TurretControllerComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected int Ammo(TurretControllerComponent tc)
	{
		if (!tc || !tc.GetWeaponManager() || !tc.GetWeaponManager().GetCurrentWeapon())
			return -1;

		BaseMuzzleComponent muzzle = tc.GetWeaponManager().GetCurrentWeapon().GetCurrentMuzzle();
		if (!muzzle)
			return -1;

		return muzzle.GetAmmoCount();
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

		if (m_sMode == "getin")
		{
			TickGetIn();
			return;
		}

		if (m_sMode == "multi")
		{
			TickMulti();
			return;
		}

		if (m_sMode == "perf")
		{
			TickPerf();
			return;
		}

		if (m_sMode == "riders")
		{
			TickRiders();
			return;
		}

		if (m_sMode == "drivereye")
		{
			TickDriverEye();
			return;
		}

		if (m_sMode == "sight")
		{
			TickSight();
			return;
		}

		if (m_sMode == "reload")
		{
			TickReload();
			return;
		}

		if (m_sMode == "steer")
		{
			TickSteer();
			return;
		}

		if (m_sMode == "armor")
		{
			TickArmor();
			return;
		}

		TickSpawn();
	}

	//------------------------------------------------------------------------------------------------
	protected void TickSpawn()
	{
		// exterior views (Game Master camera, vehicle space: x right, y up, z forward)
		if (m_fTime >= 6 && Once("cam1"))
			SetCam(Vector(-5.0, 2.6, 6.0), Vector(0, 1.0, 0.3));
		if (m_fTime >= 7 && Once("shot1"))
			Shot("front_left");
		if (m_fTime >= 7.5 && Once("cam2"))
			SetCam(Vector(-8, 1.5, 0), Vector(0, 1.1, 0));
		if (m_fTime >= 8.5 && Once("shot2"))
			Shot("left");
		if (m_fTime >= 9 && Once("cam3"))
			SetCam(Vector(5.0, 2.8, -6.0), Vector(0, 1.1, -0.3));
		if (m_fTime >= 10 && Once("shot3"))
			Shot("rear_right");
		if (m_fTime >= 10.5 && Once("cam4"))
			SetCam(Vector(-1.6, 3.4, -2.2), Vector(0, 1.5, -0.3));
		if (m_fTime >= 11.5 && Once("shot4"))
			Shot("turret_top");
		if (m_fTime >= 12 && Once("cam5"))
			SetCam(Vector(-0.9, 1.8, 3.4), Vector(-0.24, 1.35, 1.05));
		if (m_fTime >= 13 && Once("shot5"))
			Shot("visor_close");

		// gun: the gunner fires the main weapon (KPVT stand-in) for 2 s
		if (m_fTime >= 14 && Once("fire_on"))
		{
			TurretControllerComponent tc = TurretCtrl();
			Check(tc != null, "turret controller");
			m_iAmmo = Ammo(tc);
			Log(string.Format("ammo before: %1", m_iAmmo));
			if (tc)
				tc.SetFireWeaponWanted(true);
			SetCam(Vector(-6, 2.5, 6), Vector(0, 1.6, 2));
		}
		if (m_fTime >= 15 && Once("shot_fire"))
			Shot("firing");
		if (m_fTime >= 16 && Once("fire_off"))
		{
			TurretControllerComponent tc2 = TurretCtrl();
			if (tc2)
				tc2.SetFireWeaponWanted(false);
		}
		if (m_fTime >= 17 && Once("ammo_after"))
		{
			int after = Ammo(TurretCtrl());
			Log(string.Format("ammo after: %1", after));
			Check(after >= 0 && after < m_iAmmo, "main gun fired");
		}

		// drive: AI off for the driver, the test feeds throttle straight into the simulation
		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(m_Vehicle.FindComponent(VehicleWheeledSimulation));
		CarControllerComponent car = CarControllerComponent.Cast(m_Vehicle.FindComponent(CarControllerComponent));
		if (m_fTime >= 18 && Once("drive_on"))
		{
			IEntity driver = m_aSeats[0].GetOccupant();
			if (driver)
			{
				AIControlComponent ai = AIControlComponent.Cast(driver.FindComponent(AIControlComponent));
				if (ai)
					ai.DeactivateAI();
			}
			DumpBones(m_Vehicle, {"sk_wheel_L01", "sk_rot_L01", "sk_susp_L01", "sk_wheel_R02", "v_steering_wheel"});
			if (car)
			{
				car.ForceStartEngine();
				car.SetPersistentHandBrake(false);
			}
		}
		if (m_fTime >= 18.5 && m_fTime < 28 && sim)
		{
			sim.SetBreak(0, false);
			sim.SetGear(2);
			sim.SetThrottle(1);
			// the BRDM-2 controller drops the clutch to 0 without player input (vanilla too): hold it engaged
			sim.SetClutch(1);
			if (m_fTime >= m_fNextDriveLog)
			{
				m_fNextDriveLog = m_fTime + 1;
				Log(string.Format("drive: throttle %1 clutch %2 brake %3 gear %4 (car %5, auto %6) rpm %7 engine %8 handbrake %9", sim.GetThrottle(), sim.GetClutch(), sim.GetBrake(), sim.GetGear(), car.GetCurrentGear(), car.HasAutomaticGearbox(), sim.EngineGetRPM(), sim.EngineIsOn(), car.GetHandBrake()));
				Log(string.Format("drive: speed %1 km/h, persistent handbrake %2", (m_Vehicle.GetPhysics().GetVelocity().Length() * 3.6).ToString(5, 1), car.GetPersistentHandBrake()));
			}
			vector m[4];
			m_Vehicle.GetWorldTransform(m);
			SetCamWorld(m[3] - m[0] * 8 + m[2] * 2 + Vector(0, 1.8, 0), m[3] + Vector(0, 1.0, 0));
		}
		if (m_fTime >= 27 && Once("drive_shot"))
		{
			Shot("driving_left");
			DumpBones(m_Vehicle, {"sk_wheel_L01", "sk_rot_L01", "sk_susp_L01", "sk_wheel_R02"});
			vector vel = m_Vehicle.GetPhysics().GetVelocity();
			vector vm[4];
			m_Vehicle.GetWorldTransform(vm);
			float fwdSpeed = vector.Dot(vel, vm[2]) * 3.6;
			Log(string.Format("speed %1 km/h (forward %2 km/h), rpm %3, gear %4", (vel.Length() * 3.6).ToString(5, 1), fwdSpeed.ToString(5, 1), sim.EngineGetRPM(), sim.GetGear()));
			Check(fwdSpeed > 3, "drives forward in gear 2 (> 3 km/h after 8.5 s; vanilla BRDM-2 with the same scripted input: 4.4)");
		}
		if (m_fTime >= 28 && Once("drive_off") && sim)
		{
			sim.SetThrottle(0);
			sim.SetBreak(1, true);
		}

		// turret: traverse 90 deg right and elevate, then back (gunner AI aims through the controller)
		if (m_fTime >= 28.2 && Once("traverse"))
		{
			TurretControllerComponent tcT = TurretCtrl();
			if (tcT)
				tcT.SetAimingAngles(90, 25);
			SetCam(Vector(-6, 3.5, -1), Vector(0, 1.5, -0.3));
		}
		if (m_fTime >= 30.4 && Once("traverse_check"))
		{
			Shot("turret_traversed");
			LogTurret();
			TurretControllerComponent tcB = TurretCtrl();
			if (tcB)
				tcB.SetAimingAngles(0, 0);
		}

		// first-person views of the crew
		if (m_fTime >= 31 && Once("pov_driver"))
			Possess(m_aSeats[0].GetOccupant());
		if (m_fTime >= 33.5 && Once("shot_driver"))
			Shot("pov_driver");
		if (m_aSeats.Count() > 1)
		{
			if (m_fTime >= 34 && Once("pov_gunner"))
				Possess(m_aSeats[1].GetOccupant());
			if (m_fTime >= 36.5 && Once("shot_gunner"))
				Shot("pov_gunner");
			if (m_fTime >= 37 && Once("ads_on"))
			{
				TurretControllerComponent tc3 = TurretCtrl();
				if (tc3)
				{
					tc3.SetWeaponADS(true);
					tc3.SetWeaponADSInput(true);
					Log(string.Format("ADS requested: can aim only in ADS %1", tc3.GetCanAimOnlyInADS()));
				}
			}
			if (m_fTime >= 38.5 && Once("shot_ads"))
			{
				TurretControllerComponent tc5 = TurretCtrl();
				if (tc5)
					Log(string.Format("ADS state %1", tc5.IsWeaponADS()));
				Shot("gunner_sight");
			}
			if (m_fTime >= 39 && Once("ads_off"))
			{
				TurretControllerComponent tc4 = TurretCtrl();
				if (tc4)
					tc4.SetWeaponADS(false);
				CameraHandlerComponent camHandler = CameraHandlerComponent.Cast(m_aSeats[1].GetOccupant().FindComponent(CameraHandlerComponent));
				if (camHandler)
					camHandler.SetThirdPerson(true);
			}
			if (m_fTime >= 41 && Once("shot_third"))
				Shot("third_person_gunner");
		}
		if (m_fTime >= 42 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected float m_fTopSpeed;
	protected float m_fT40 = -1;
	protected float m_fPerfStart;
	protected float m_fYawSum;
	protected float m_fSpeedSum;
	protected int m_iTurnSamples;
	protected float m_fInThrottle, m_fInBrake, m_fInSteer, m_fInClutch;
	protected int m_iInGear = -1;

	//! Applies the scripted inputs every frame (like the vanilla VehicleCinematicTrack); the vehicle is empty, so no
	//! driver input overrides them.
	protected void DriveFrame()
	{
		if (!m_Vehicle || m_iInGear < 0)
			return;

		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(m_Vehicle.FindComponent(VehicleWheeledSimulation));
		CarControllerComponent car = CarControllerComponent.Cast(m_Vehicle.FindComponent(CarControllerComponent));
		if (!sim || !car)
			return;

		sim.SetNoiseSteerSensitivity(0);
		sim.SetRoughnessSensitivity(0);
		car.SetPersistentHandBrake(false);
		if (sim.GetGear() != m_iInGear)
			sim.SetGear(m_iInGear);
		sim.SetBreak(m_fInBrake, false);
		sim.SetClutch(m_fInClutch);
		sim.SetThrottle(m_fInThrottle);
		sim.SetSteering(m_fInSteer);
	}

	//! Full throttle along the runway with automatic up-shifts (top speed, 0-40 km/h), then full left lock at ~15 km/h
	//! (turning radius = speed / yaw rate). Empty vehicle, inputs applied every frame by DriveFrame.
	protected void TickPerf()
	{
		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(m_Vehicle.FindComponent(VehicleWheeledSimulation));
		CarControllerComponent car = CarControllerComponent.Cast(m_Vehicle.FindComponent(CarControllerComponent));
		if (!sim || !car)
			return;

		vector m[4];
		m_Vehicle.GetWorldTransform(m);
		vector vel = m_Vehicle.GetPhysics().GetVelocity();
		float kmh = vector.Dot(vel, m[2]) * 3.6;
		if (m_fTime >= 3 && Once("perf_on"))
		{
			car.ForceStartEngine();
			m_fPerfStart = m_fTime;
			m_iInGear = 2;
			Log(string.Format("perf: %1 forward gears, rpm max power %2, max %3", sim.GearboxForwardGearsCount(), sim.EngineGetRPMPeakPower(), sim.EngineGetRPMMax()));
		}
		if (m_fTime < 3.5)
			return;

		float rpm = sim.EngineGetRPM();
		if (m_fTime < 43)
		{
			m_fInBrake = 0;
			m_fInSteer = 0;
			m_fInThrottle = 1;
			if (kmh < 8 && m_iInGear == 2)
				m_fInClutch = Math.Clamp((rpm - 900) / 900, 0, 1);
			else
				m_fInClutch = 1;
			if (rpm > sim.EngineGetRPMPeakPower() * 1.05 && m_iInGear < 1 + sim.GearboxForwardGearsCount())
				m_iInGear++;
			if (kmh > m_fTopSpeed)
				m_fTopSpeed = kmh;
			if (m_fT40 < 0 && kmh >= 40)
				m_fT40 = m_fTime - m_fPerfStart;
			if (Math.AbsFloat(m_fTime - Math.Round(m_fTime / 5) * 5) < 0.13)
				Log(string.Format("perf t+%1: %2 km/h, gear %3, rpm %4, throttle %5 clutch %6", (m_fTime - m_fPerfStart).ToString(4, 1), kmh.ToString(5, 1), sim.GetGear(), rpm.ToString(5, 0), sim.GetThrottle(), sim.GetClutch()));
			if (m_fTime >= 30 && Once("perf_shot"))
			{
				SetCamWorld(m[3] - m[0] * 9 + m[2] * 3 + Vector(0, 2, 0), m[3] + Vector(0, 1, 0));
				Shot("perf_fast");
			}
			return;
		}
		if (Once("perf_result"))
		{
			Log(string.Format("PERF top speed %1 km/h, 0-40 km/h %2 s", m_fTopSpeed.ToString(5, 1), m_fT40.ToString(4, 1)));
			Check(m_fTopSpeed > 30, "reaches more than 30 km/h");
		}
		// slow down to ~15 km/h in the first gear, then full left lock
		if (m_fTime < 55)
		{
			m_iInGear = 2;
			m_fInSteer = 0;
			m_fInClutch = 1;
			if (kmh < 8)
				m_fInClutch = Math.Clamp((rpm - 900) / 900, 0, 1);
			if (kmh > 16)
			{
				m_fInThrottle = 0;
				m_fInBrake = 0.6;
			}
			else
			{
				m_fInBrake = 0;
				m_fInThrottle = 0.35;
			}
			return;
		}
		if (m_fTime < 63)
		{
			m_fInSteer = -1;
			m_fInBrake = 0;
			m_fInClutch = 1;
			if (kmh < 8)
				m_fInClutch = Math.Clamp((rpm - 900) / 900, 0, 1);
			m_fInThrottle = Math.Clamp((15 - kmh) * 0.1 + 0.3, 0, 1);
			if (m_fTime >= 57)
			{
				vector av = m_Vehicle.VectorToLocal(m_Vehicle.GetPhysics().GetAngularVelocity());
				m_fYawSum += Math.AbsFloat(av[1]);
				m_fSpeedSum += vel.Length();
				m_iTurnSamples++;
			}
			return;
		}
		if (Once("turn_result"))
		{
			float yaw = m_fYawSum / Math.Max(m_iTurnSamples, 1);
			float v = m_fSpeedSum / Math.Max(m_iTurnSamples, 1);
			float radius = -1;
			if (yaw > 0.01)
				radius = v / yaw;
			Log(string.Format("PERF turning: %1 km/h, yaw %2 deg/s, radius %3 m", (v * 3.6).ToString(4, 1), (yaw * Math.RAD2DEG).ToString(5, 1), radius.ToString(5, 1)));
			m_fInThrottle = 0;
			m_fInBrake = 1;
			GetGame().GetCallqueue().Remove(DriveFrame);
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TickMulti()
	{
		if (m_fTime >= 2 && Once("cam"))
			SetCam(Vector(-6, 4, 9), Vector(5, 1, 0));
		if (m_fTime >= 3 && Once("shot_row"))
			Shot("three_variants");
		if (m_fTime >= 3.5 && Once("kill"))
		{
			IEntity victim = m_aExtra[1];
			SCR_DamageManagerComponent dm = SCR_DamageManagerComponent.Cast(victim.FindComponent(SCR_DamageManagerComponent));
			Check(dm != null, "FIA variant has a damage manager");
			if (dm)
				dm.SetHealthScaled(0);
		}
		if (m_fTime >= 9 && Once("dead"))
		{
			IEntity victim2 = m_aExtra[1];
			SCR_DamageManagerComponent dm2;
			if (victim2)
				dm2 = SCR_DamageManagerComponent.Cast(victim2.FindComponent(SCR_DamageManagerComponent));
			Check(dm2 && dm2.GetState() == EDamageState.DESTROYED, "destroyed variant reports DESTROYED");
			SetCam(Vector(4, 4, 9), Vector(10, 1, 0));
			Shot("destroyed_fia");
			Check(m_Vehicle != null && m_aExtra[0] != null, "the other two still exist");
		}
		if (m_fTime >= 10 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Turret heading (entity forward in vehicle space) and gun pitch (v_gun_01 forward in turret space).
	protected void LogTurret()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("Turret");
		if (!info || !info.GetAttachedEntity())
			return;

		IEntity turret = info.GetAttachedEntity();
		vector tm[4];
		turret.GetWorldTransform(tm);
		vector fwd = m_Vehicle.VectorToLocal(tm[2]);
		float yaw = Math.Atan2(fwd[0], fwd[2]) * Math.RAD2DEG;
		float pitch;
		Animation anim = turret.GetAnimation();
		if (anim)
		{
			vector g[4];
			anim.GetBoneMatrix(anim.GetBoneIndex("v_gun_01"), g);
			pitch = Math.Asin(g[2][1]) * Math.RAD2DEG;
		}

		Log(string.Format("turret yaw %1 deg, gun pitch %2 deg", yaw, pitch));
		Check(Math.AbsFloat(yaw) > 30, "turret traverses");
		Check(Math.AbsFloat(pitch) > 5, "gun elevates");
	}

	//------------------------------------------------------------------------------------------------
	protected void MarkContexts(IEntity owner, string tag)
	{
		if (!owner)
			return;

		BaseActionsManagerComponent am = BaseActionsManagerComponent.Cast(owner.FindComponent(BaseActionsManagerComponent));
		if (!am)
			return;

		array<UserActionContext> contexts = {};
		am.GetContextList(contexts);
		foreach (UserActionContext ctx : contexts)
		{
			vector pos = ctx.GetOrigin();
			vector local = m_Vehicle.CoordToLocal(pos);
			if (local[1] < -2)
				continue;   // contexts parked underground (unused BRDM-2 ones)

			int i = m_aMarkers.Count() % 8;
			m_aMarkers.Insert(Shape.CreateSphere(m_aMarkerColours[i], ShapeFlags.VISIBLE | ShapeFlags.NOOUTLINE | ShapeFlags.NOZBUFFER, pos, 0.06));
			Log(string.Format("marker %1 %2: %3 context '%4' at %5 (vehicle space), radius %6, %7 actions", m_aMarkers.Count(), m_aMarkerNames[i], tag, ctx.GetContextName(), local, ctx.GetRadius(), ctx.GetActionsCount()));
			string actionNames;
			int doorActions;
			for (int a = 0; a < ctx.GetActionsCount(); a++)
			{
				BaseUserAction action = ctx.GetAction(a);
				if (!action)
					continue;

				actionNames += action.Type().ToString() + " ";
				if (action.Type().IsInherited(SCR_OpenVehicleDoorUserAction) || action.Type().IsInherited(SCR_CloseVehicleDoorUserAction))
					doorActions++;
			}

			Log(string.Format("   actions: %1", actionNames));
			Check(doorActions == 0, string.Format("no door open/close prompt on '%1'", ctx.GetContextName()));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TickGetIn()
	{
		if (m_fTime >= 2 && Once("markers"))
		{
			SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
			MarkContexts(m_Vehicle, "vehicle");
			EntitySlotInfo info = slots.GetSlotByName("Turret");
			if (info)
				MarkContexts(info.GetAttachedEntity(), "turret");
		}

		if (m_fTime >= 2.2 && Once("c1"))
			SetCam(Vector(-5.5, 2.4, 0.3), Vector(0, 1.1, 0.3));
		if (m_fTime >= 3 && Once("s1"))
			Shot("markers_left");
		if (m_fTime >= 3.2 && Once("c2"))
			SetCam(Vector(5.5, 2.4, 0.3), Vector(0, 1.1, 0.3));
		if (m_fTime >= 4 && Once("s2"))
			Shot("markers_right");
		if (m_fTime >= 4.2 && Once("c3"))
			SetCam(Vector(0.01, 7.5, 0.3), Vector(0, 0, 0.3));
		if (m_fTime >= 5 && Once("s3"))
			Shot("markers_top");
		if (m_fTime >= 5.2 && Once("c4"))
			SetCam(Vector(-3.0, 2.6, 4.5), Vector(0, 1.0, 0.5));
		if (m_fTime >= 6 && Once("s4"))
			Shot("markers_front_left");
		if (m_fTime >= 6.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void Possess(IEntity character)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !character)
		{
			Log("cannot possess");
			return;
		}

		pc.SetPossessedEntity(character);
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (core)
		{
			SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
			if (editor && editor.IsOpened())
				editor.Close();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SetCam(vector eyeLocal, vector targetLocal)
	{
		SetCamWorld(m_Vehicle.CoordToParent(eyeLocal), m_Vehicle.CoordToParent(targetLocal));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetCamWorld(vector eye, vector target)
	{
		SCR_ManualCamera cam = SCR_CameraEditorComponent.GetCameraInstance();
		if (!cam)
			return;

		vector dir = target - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		cam.SetInputEnabled(false);
		cam.SetWorldTransform(m);
		cam.SetDirty(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpSlots(IEntity owner)
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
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
	protected void DumpBones(IEntity e, array<string> names)
	{
		Animation anim = e.GetAnimation();
		if (!anim)
		{
			Log("no animation");
			return;
		}

		array<string> have = {};
		anim.GetBoneNames(have);
		foreach (string n : names)
		{
			if (!have.Contains(n))
			{
				Log("bone missing " + n);
				continue;
			}

			vector m[4];
			anim.GetBoneMatrix(anim.GetBoneIndex(n), m);
			Log(string.Format("bone %1 pos %2 x %3 y %4", n, m[3], m[0], m[1]));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Script camera in vehicle space, looking straight ahead (vehicle forward), with the given vertical FOV.
	protected void LevelCam(vector eyeLocal, float fov)
	{
		if (!m_ScriptCam)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			m_ScriptCam = CameraBase.Cast(GetGame().SpawnEntity(CameraBase, GetGame().GetWorld(), params));
			if (!m_ScriptCam)
			{
				Log("could not create a script camera");
				return;
			}
		}

		vector m[4];
		m_Vehicle.GetWorldTransform(m);
		m[3] = m_Vehicle.CoordToParent(eyeLocal);
		m_ScriptCam.SetWorldTransform(m);
		if (fov > 1)
			m_ScriptCam.SetVerticalFOV(fov);

		GetGame().GetCameraManager().SetCamera(m_ScriptCam);
	}

	//------------------------------------------------------------------------------------------------
	//! FIXLIST 5: where is the driver's first-person camera really, compared with the visor opening?
	protected void TickDriverEye()
	{
		if (m_fTime >= 4 && Once("possess"))
			Possess(m_aSeats[0].GetOccupant());

		if (m_fTime >= 7 && Once("measure"))
		{
			CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
			if (cam)
			{
				vector cm[4];
				cam.GetWorldTransform(cm);
				m_vDriverEye = m_Vehicle.CoordToLocal(cm[3]);
				m_fDriverFov = cam.GetVerticalFOV();
				vector fwd = m_Vehicle.VectorToLocal(cm[2]);
				Log(string.Format("driver camera at %1 (vehicle space), forward %2, pitch %3 deg, vertical FOV %4",
					m_vDriverEye, fwd, Math.Asin(fwd[1]) * Math.RAD2DEG, m_fDriverFov));
			}

			IEntity drv = m_aSeats[0].GetOccupant();
			if (drv && drv.GetAnimation())
			{
				Log(string.Format("driver root at %1 (hull floor 0.608, hull bottom 0.59)", m_Vehicle.CoordToLocal(drv.GetOrigin())));
				array<string> bones = {"Head", "Hips", "LeftFoot", "RightFoot", "LeftToeBase", "RightToeBase", "LeftKnee", "RightKnee", "LeftHand", "RightHand"};
				foreach (string bone : bones)
				{
					vector bm[4];
					TNodeId id = drv.GetAnimation().GetBoneIndex(bone);
					drv.GetAnimation().GetBoneMatrix(id, bm);
					Log(string.Format("driver %1 at %2", bone, m_Vehicle.CoordToLocal(drv.CoordToParent(bm[3]))));
				}
				// attached gear (helmet etc.): top of each child's bounds in vehicle space vs the roof underside
				IEntity child = drv.GetChildren();
				while (child)
				{
					vector bmin, bmax;
					child.GetWorldBounds(bmin, bmax);
					float topY = -1000;
					for (int c = 0; c < 8; c++)
					{
						vector corner = Vector(bmin[0], bmin[1], bmin[2]);
						if (c & 1) corner[0] = bmax[0];
						if (c & 2) corner[1] = bmax[1];
						if (c & 4) corner[2] = bmax[2];
						topY = Math.Max(topY, m_Vehicle.CoordToLocal(corner)[1]);
					}
					ResourceName res;
					if (child.GetPrefabData())
						res = child.GetPrefabData().GetPrefabName();
					Log(string.Format("driver gear %1 top %2 (roof underside 1.523)", res, topY));
					child = child.GetSibling();
				}
			}

			Shot("pov_driver_default");
		}

		if (m_fTime >= 8 && Once("level0"))
			LevelCam(m_vDriverEye, m_fDriverFov);
		if (m_fTime >= 9 && Once("shot0"))
			Shot("pov_driver_level_eye");
		if (m_fTime >= 9.5 && Once("level8"))
			LevelCam(m_vDriverEye - Vector(0, 0.08, 0), m_fDriverFov);
		if (m_fTime >= 10.5 && Once("shot8"))
			Shot("pov_driver_level_minus8cm");
		if (m_fTime >= 11 && Once("level16"))
			LevelCam(m_vDriverEye - Vector(0, 0.16, 0), m_fDriverFov);
		if (m_fTime >= 12 && Once("shot16"))
			Shot("pov_driver_level_minus16cm");
		// outside, low on the left: do boots or knees poke through the hull?
		if (m_fTime >= 12.5 && Once("low"))
		{
			LevelCam(Vector(-2.6, 0.35, 1.0), 60);
			vector lm[4];
			m_ScriptCam.GetWorldTransform(lm);
			Math3D.DirectionAndUpMatrix(m_Vehicle.VectorToParent(Vector(1, 0.1, 0).Normalized()), vector.Up, lm);
			m_ScriptCam.SetWorldTransform(lm);
		}
		if (m_fTime >= 13.5 && Once("shotlow"))
			Shot("driver_hull_low_left");
		if (m_fTime >= 14 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Steering input on the parked 222 and the reference BRDM-2 (both empty, neutral, braked), every frame.
	protected void SteerFrame()
	{
		array<IEntity> cars = {m_Vehicle};
		if (!m_aExtra.IsEmpty())
			cars.Insert(m_aExtra[0]);

		foreach (IEntity car : cars)
		{
			if (!car)
				continue;

			VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(car.FindComponent(VehicleWheeledSimulation));
			if (!sim)
				continue;

			// a parked empty vehicle's physics sleeps and its wheels do not steer: keep it awake
			Physics phys = car.GetPhysics();
			if (phys)
				phys.SetActive(ActiveState.ACTIVE);

			sim.SetBreak(1, false);
			sim.SetThrottle(0);
			sim.SetSteering(m_fInSteer);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void LogSteeringBone(string tag, IEntity car)
	{
		Animation anim = car.GetAnimation();
		if (!anim)
			return;

		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(car.FindComponent(VehicleWheeledSimulation));
		float steering;
		if (sim)
			steering = sim.GetSteering();

		array<string> bones = {"v_steering_wheel", "sk_steering_wheel"};
		array<string> have = {};
		anim.GetBoneNames(have);
		foreach (string b : bones)
		{
			if (!have.Contains(b))
				continue;

			vector m[4];
			anim.GetBoneMatrix(anim.GetBoneIndex(b), m);
			Log(string.Format("%1 steer input %2 (sim %3): %4 x %5 y %6 z %7", tag, m_fInSteer, steering, b, m[0], m[1], m[2]));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! FIXLIST 7: no brake light may have a light entity any more.
	protected void LogLights()
	{
		BaseLightManagerComponent lm = BaseLightManagerComponent.Cast(m_Vehicle.FindComponent(BaseLightManagerComponent));
		if (!lm)
			return;

		array<BaseLightSlot> lights = {};
		lm.GetLights(lights);
		int brakes;
		foreach (BaseLightSlot l : lights)
		{
			IEntity le = l.GetLightEntity();
			string where = "no light entity";
			if (le)
				where = m_Vehicle.CoordToLocal(le.GetOrigin()).ToString();

			Log(string.Format("light %1 %2: %3", l.GetLightID(), typename.EnumToString(ELightType, l.GetLightType()), where));
			if (l.GetLightType() == ELightType.Brake && le)
				brakes++;
		}

		Check(brakes == 0, string.Format("no brake lights (found %1)", brakes));
	}

	//------------------------------------------------------------------------------------------------
	//! FIXLIST 6: which local axis does the BRDM-2 steering animation turn, and how does the 222 wheel look?
	protected void TickSteer()
	{
		if (m_fTime >= 2 && Once("lights"))
			LogLights();

		array<float> steers = {0, 1, -1};
		for (int i = 0; i < steers.Count(); i++)
		{
			float t0 = 3 + i * 3;
			if (m_fTime >= t0 && Once("set" + i))
			{
				m_fInSteer = steers[i];
				SetCam(Vector(-0.22, 1.40, 0.74), Vector(-0.195, 1.15, 1.03));
			}

			if (m_fTime >= t0 + 2 && Once("log" + i))
			{
				LogSteeringBone("222", m_Vehicle);
				if (!m_aExtra.IsEmpty() && m_aExtra[0])
					LogSteeringBone("BRDM-2", m_aExtra[0]);

				Shot(string.Format("steer_%1", i));
			}
		}

		if (m_fTime >= 12 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected BaseMagazineComponent CurrentMagazine(TurretControllerComponent tc)
	{
		if (!tc || !tc.GetWeaponManager() || !tc.GetWeaponManager().GetCurrentWeapon())
			return null;

		BaseMuzzleComponent muzzle = tc.GetWeaponManager().GetCurrentWeapon().GetCurrentMuzzle();
		if (!muzzle)
			return null;

		return muzzle.GetMagazine();
	}

	//------------------------------------------------------------------------------------------------
	protected void LogReloadState(string tag)
	{
		TurretControllerComponent tc = TurretCtrl();
		BaseWeaponComponent w;
		if (tc && tc.GetWeaponManager())
			w = tc.GetWeaponManager().GetCurrentWeapon();

		string wname = "none";
		if (w)
			wname = w.GetOwner().GetPrefabData().GetPrefabName();

		BaseMagazineComponent mag = CurrentMagazine(tc);
		string magText = "no magazine";
		if (mag)
			magText = string.Format("%1 rounds in %2", mag.GetAmmoCount(), mag.GetOwner().GetPrefabData().GetPrefabName());

		Log(string.Format("%1: weapon %2, %3, reload state %4, reload time %5 / %6", tag, wname, magText,
			typename.EnumToString(ETurretReloadState, tc.GetReloadingState()), tc.GetReloadTime(), tc.GetReloadDuration()));
	}

	//------------------------------------------------------------------------------------------------
	protected void LogTurretStorage()
	{
		TurretControllerComponent tc = TurretCtrl();
		InventoryStorageManagerComponent inv = tc.GetInventoryManager();
		if (!inv)
		{
			Check(false, "turret has an inventory manager");
			return;
		}

		array<IEntity> items = {};
		inv.GetItems(items);
		Log(string.Format("turret storage: %1 items", items.Count()));
		foreach (IEntity it : items)
		{
			Log("   " + it.GetPrefabData().GetPrefabName());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void PressReload()
	{
		ChimeraCharacter gunner;
		if (m_aSeats.Count() > 1)
			gunner = ChimeraCharacter.Cast(m_aSeats[1].GetOccupant());

		if (gunner && gunner.GetCharacterController())
			gunner.GetCharacterController().GetInputContext().SetReloadWeapon(1);

		m_iReloadFrames--;
		if (m_iReloadFrames <= 0)
			GetGame().GetCallqueue().Remove(PressReload);
	}

	//------------------------------------------------------------------------------------------------
	//! Empty the current weapon, ask the possessed gunner to reload (as the R key does), log every second; if nothing
	//! happens, try TurretControllerComponent.DoReloadWeaponWith() with a magazine from the turret storage.
	protected void ReloadPhase(string tag, float start)
	{
		TurretControllerComponent tc = TurretCtrl();
		ChimeraCharacter gunner = ChimeraCharacter.Cast(m_aSeats[1].GetOccupant());
		if (m_fTime >= start && Once(tag + "empty"))
		{
			BaseMagazineComponent mag = CurrentMagazine(tc);
			if (mag)
				mag.SetAmmoCount(0);

			LogReloadState(tag + " emptied");
		}

		if (m_fTime >= start + 1 && Once(tag + "reload"))
		{
			// like the R key: the reload request in the gunner's input context, held for a few frames
			m_iReloadFrames = 30;
			GetGame().GetCallqueue().CallLater(PressReload, 0, true);
			Log(string.Format("%1: reload input pressed (input context SetReloadWeapon)", tag));
		}

		for (int s = 2; s <= 9; s++)
		{
			if (m_fTime >= start + s && Once(tag + "log" + s))
				LogReloadState(string.Format("%1 +%2 s", tag, s - 1));
		}

		if (m_fTime >= start + 10 && Once(tag + "direct"))
		{
			BaseMagazineComponent cur = CurrentMagazine(tc);
			if (cur && cur.GetAmmoCount() > 0)
			{
				Check(true, tag + " reloaded by the gunner's reload input");
				return;
			}

			Check(false, tag + " reloaded by the gunner's reload input");
			array<IEntity> items = {};
			tc.GetInventoryManager().GetItems(items);
			foreach (IEntity it : items)
			{
				BaseMagazineComponent m = BaseMagazineComponent.Cast(it.FindComponent(BaseMagazineComponent));
				if (!m || !cur || m.GetMagazineWell().Type() != cur.GetMagazineWell().Type())
					continue;

				Log(string.Format("%1: DoReloadWeaponWith(%2) returned %3", tag, it.GetPrefabData().GetPrefabName(), tc.DoReloadWeaponWith(it)));
				break;
			}
		}

		for (int d = 11; d <= 16; d++)
		{
			if (m_fTime >= start + d && Once(tag + "dlog" + d))
				LogReloadState(string.Format("%1 direct +%2 s", tag, d - 10));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! FIXLIST 8: can the gunner reload the KwK and the coax?
	protected void TickReload()
	{
		TurretControllerComponent tc = TurretCtrl();
		if (!tc)
		{
			Check(false, "turret controller");
			EndTest();
			return;
		}

		if (m_fTime >= 4 && Once("possess"))
			Possess(m_aSeats[1].GetOccupant());

		if (m_fTime >= 5.5 && Once("storage"))
		{
			LogTurretStorage();
			LogReloadState("start");
		}

		ReloadPhase("KwK", 6);

		if (m_fTime >= 23 && Once("coax"))
		{
			array<Managed> wslots = {};
			SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
			IEntity turret = slots.GetSlotByName("Turret").GetAttachedEntity();
			turret.FindComponents(WeaponSlotComponent, wslots);
			foreach (Managed m : wslots)
			{
				WeaponSlotComponent ws = WeaponSlotComponent.Cast(m);
				if (!ws || !ws.GetWeaponEntity() || !ws.GetWeaponEntity().GetPrefabData().GetPrefabName().Contains("MG34"))
					continue;

				BaseWeaponComponent coax = BaseWeaponComponent.Cast(ws.GetWeaponEntity().FindComponent(BaseWeaponComponent));
				Log(string.Format("SelectWeapon(coax) returned %1", tc.SelectWeapon(m_aSeats[1].GetOccupant(), coax)));
			}
		}

		if (m_fTime >= 24.5 && Once("coaxstate"))
			LogReloadState("coax selected");

		ReloadPhase("coax", 25);

		if (m_fTime >= 42.5 && Once("storage_end"))
			LogTurretStorage();

		if (m_fTime >= 43 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Offset (right, up) of a weapon's bore line from the sight line, in the sight's frame. Lines are compared at
	//! 150 m (parallel lines: the same offset at every range).
	protected void LogBoreOffset(string what, vector sightPos, vector sightDir, IEntity weapon)
	{
		Animation anim = weapon.GetAnimation();
		vector muzzle = weapon.GetOrigin();
		if (anim)
		{
			vector bm[4];
			anim.GetBoneMatrix(anim.GetBoneIndex("barrel_muzzle"), bm);
			muzzle = weapon.CoordToParent(bm[3]);
		}

		vector wdir = weapon.GetTransformAxis(2);
		vector right = (vector.Up * sightDir).Normalized();
		if (vector.Dot(right, m_Vehicle.GetTransformAxis(0)) < 0)
			right = -right;

		vector up = (sightDir * right).Normalized();
		if (up[1] < 0)
			up = -up;

		vector target = sightPos + sightDir * 150;
		float t = vector.Dot(target - muzzle, wdir);
		vector miss = muzzle + wdir * t - target;
		float angle = Math.Acos(Math.Clamp(vector.Dot(wdir, sightDir), -1, 1)) * Math.RAD2DEG;
		Log(string.Format("%1: bore line vs sight at 150 m: right %2 m, up %3 m (angle between lines %4 deg); muzzle %5",
			what, vector.Dot(miss, right), vector.Dot(miss, up), angle, m_Vehicle.CoordToLocal(muzzle)));
	}

	//------------------------------------------------------------------------------------------------
	//! FIXLIST 4: gunner ADS camera vs KwK / coax bore lines, then previews from candidate sight positions.
	protected void TickSight()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		IEntity turret;
		if (slots && slots.GetSlotByName("Turret"))
			turret = slots.GetSlotByName("Turret").GetAttachedEntity();

		if (!turret)
		{
			Check(false, "turret for the sight test");
			EndTest();
			return;
		}

		if (m_fTime >= 4 && Once("possess"))
			Possess(m_aSeats[1].GetOccupant());

		if (m_fTime >= 6 && Once("ads"))
		{
			TurretControllerComponent tc = TurretCtrl();
			if (tc)
			{
				tc.SetWeaponADS(true);
				tc.SetWeaponADSInput(true);
			}
		}

		// FIXLIST 9: first sight = iron sight on the KwK (plain 3D sight), "change sights" -> 4x20 scope
		if (m_fTime >= 7 && Once("iron"))
		{
			BaseSightsComponent sights = TurretCtrl().GetCurrentSights();
			string kind = "none";
			if (sights)
				kind = sights.Type().ToString();

			Check(sights && !SCR_2DSightsComponent.Cast(sights), "first turret sight is the iron sight (" + kind + ")");
			CameraBase icam = GetGame().GetCameraManager().CurrentCamera();
			if (icam)
			{
				vector im[4];
				icam.GetWorldTransform(im);
				Log(string.Format("iron sight camera at %1, vertical FOV %2", m_Vehicle.CoordToLocal(im[3]), icam.GetVerticalFOV()));
			}

			Shot("sight_iron");
		}

		if (m_fTime >= 7.4 && Once("switch"))
		{
			TurretControllerComponent stc = TurretCtrl();
			if (stc && stc.GetTurretComponent())
				stc.GetTurretComponent().SwitchNextSights();
		}

		if (m_fTime >= 7.9 && Once("scopecheck"))
		{
			BaseSightsComponent sights2 = TurretCtrl().GetCurrentSights();
			Check(SCR_2DSightsComponent.Cast(sights2) != null, "change sights switches to the 4x20 scope");
		}

		if (m_fTime >= 8 && Once("measure"))
		{
			CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
			vector cm[4];
			cam.GetWorldTransform(cm);
			m_fDriverFov = cam.GetVerticalFOV();
			Log(string.Format("ADS camera at %1 (vehicle space), forward %2, vertical FOV %3", m_Vehicle.CoordToLocal(cm[3]),
				m_Vehicle.VectorToLocal(cm[2]), m_fDriverFov));

			array<Managed> wslots = {};
			turret.FindComponents(WeaponSlotComponent, wslots);
			foreach (Managed m : wslots)
			{
				WeaponSlotComponent ws = WeaponSlotComponent.Cast(m);
				if (ws && ws.GetWeaponEntity())
				{
					m_aExtra.Insert(ws.GetWeaponEntity());
					LogBoreOffset(ws.GetWeaponEntity().GetPrefabData().GetPrefabName(), cm[3], cm[2], ws.GetWeaponEntity());

					// big ammo boxes (user 2026-10-13): KwK 150, coax 750 rounds loaded at spawn
					BaseWeaponComponent wc = BaseWeaponComponent.Cast(ws.GetWeaponEntity().FindComponent(BaseWeaponComponent));
					BaseMagazineComponent wmag;
					if (wc && wc.GetCurrentMuzzle())
						wmag = wc.GetCurrentMuzzle().GetMagazine();

					if (wmag)
					{
						int want = 150;
						if (ws.GetWeaponEntity().GetPrefabData().GetPrefabName().Contains("MG34"))
							want = 750;

						Check(wmag.GetAmmoCount() >= want - 1, string.Format("%1 loaded with %2 rounds (want %3)",
							ws.GetWeaponEntity().GetPrefabData().GetPrefabName(), wmag.GetAmmoCount(), want));
					}
				}
			}

			Shot("sight_ads_current");
		}

		// candidate sight positions relative to v_gun_01 (current -0.18 0.11 -0.30)
		array<vector> cands = {Vector(-0.18, 0.11, -0.30), Vector(0, 0.11, -0.30), Vector(0, 0.20, -0.30), Vector(0.12, 0.12, -0.30)};
		for (int c = 0; c < cands.Count(); c++)
		{
			if (m_fTime >= 9 + c * 1.5 && Once("cand" + c))
			{
				Animation tanim = turret.GetAnimation();
				vector gm[4];
				tanim.GetBoneMatrix(tanim.GetBoneIndex("v_gun_01"), gm);
				vector gunWorld[4];
				turret.GetWorldTransform(gunWorld);
				vector pos = turret.CoordToParent(gm[3] + gm[0] * cands[c][0] + gm[1] * cands[c][1] + gm[2] * cands[c][2]);
				vector dir = turret.VectorToParent(gm[2]).Normalized();
				foreach (IEntity w : m_aExtra)
				{
					LogBoreOffset(string.Format("candidate %1 %2 / %3", c, cands[c], w.GetPrefabData().GetPrefabName()), pos, dir, w);
				}

				vector vm[4];
				Math3D.DirectionAndUpMatrix(dir, vector.Up, vm);
				vm[3] = pos;
				LevelCam(vector.Zero, m_fDriverFov);
				m_ScriptCam.SetWorldTransform(vm);
			}

			if (m_fTime >= 9.75 + c * 1.5 && Once("candshot" + c))
				Shot(string.Format("sight_candidate_%1", c));
		}

		// lowest gun position (user 2026-10-13: aim down to the hull roof edge): pitch reached + side/rear views
		if (m_fTime >= 16 && Once("depress"))
		{
			TurretControllerComponent dtc = TurretCtrl();
			if (dtc)
				dtc.SetAimingAngles(0, -60);
		}

		if (m_fTime >= 19 && Once("depress_log"))
		{
			foreach (IEntity w2 : m_aExtra)
			{
				vector wd = m_Vehicle.VectorToLocal(w2.GetTransformAxis(2));
				float pitch = Math.Asin(Math.Clamp(wd[1], -1, 1)) * Math.RAD2DEG;
				Animation wa = w2.GetAnimation();
				vector muzzleLocal = m_Vehicle.CoordToLocal(w2.GetOrigin());
				if (wa)
				{
					vector mm[4];
					wa.GetBoneMatrix(wa.GetBoneIndex("barrel_muzzle"), mm);
					muzzleLocal = m_Vehicle.CoordToLocal(w2.CoordToParent(mm[3]));
				}

				Log(string.Format("lowest aim: %1 pitch %2 deg, muzzle at %3 (vehicle space)", w2.GetPrefabData().GetPrefabName(),
					pitch, muzzleLocal));
			}

			vector sm[4];
			LevelCam(Vector(-2.2, 1.65, 0.9), 50);
			m_ScriptCam.GetWorldTransform(sm);
			Math3D.DirectionAndUpMatrix(m_Vehicle.VectorToParent(Vector(1, -0.05, 0).Normalized()), vector.Up, sm);
			m_ScriptCam.SetWorldTransform(sm);
		}

		if (m_fTime >= 20 && Once("depress_shot"))
			Shot("gun_lowest_side");

		if (m_fTime >= 20.5 && Once("depress_cam2"))
			LevelCam(Vector(-0.30, 1.90, -0.80), 60);

		if (m_fTime >= 21.5 && Once("depress_shot2"))
			Shot("gun_lowest_gunner_view");

		if (m_fTime >= 23 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! World position of a crew member's bone.
	protected vector CrewBone(IEntity crew, string bone)
	{
		Animation anim = crew.GetAnimation();
		if (!anim)
			return crew.GetOrigin() + vector.Up * 1.0;

		vector m[4];
		anim.GetBoneMatrix(anim.GetBoneIndex(bone), m);
		return crew.CoordToParent(m[3]);
	}

	//------------------------------------------------------------------------------------------------
	//! FIXLIST 13 (driver shot through the plate): what does a bullet ray from 10 m hit first on its way to the crew?
	//! exposed = the ray is meant to reach the body (driver's head straight through the open visor slot)
	protected void ArmorRay(string who, vector target, vector dirLocal, bool exposed = false)
	{
		vector dir = m_Vehicle.VectorToParent(dirLocal.Normalized());
		TraceParam tp = new TraceParam();
		tp.Start = target - dir * 10;
		tp.End = target + dir * 0.3;
		tp.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		tp.LayerMask = EPhysicsLayerDefs.Projectile;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		string ent = "nothing";
		bool crewHit;
		if (tp.TraceEnt)
		{
			ent = tp.TraceEnt.ClassName();
			if (ChimeraCharacter.Cast(tp.TraceEnt))
				crewHit = true;
		}

		float distBefore = (1 - frac) * 10.3 - 0.3;
		Log(string.Format("armor ray %1 from %2: first hit %3 collider '%4' material '%5' %6 m before the target",
			who, dirLocal, ent, tp.ColliderName, tp.TraceMaterial, distBefore));
		if (exposed)
			Check(crewHit, string.Format("%1 from %2 is reachable through the open visor slot", who, dirLocal));
		else
			Check(!crewHit, string.Format("%1 from %2 is covered by the hull/turret before the body", who, dirLocal));
	}

	//------------------------------------------------------------------------------------------------
	//! Info only: first vehicle collider on a ray towards a point given in vehicle space (crew ignored: the trace
	//! excludes nothing, so a crew hit is logged as such).
	protected void LogScan(string side, vector localTarget, vector dirLocal)
	{
		vector target = m_Vehicle.CoordToParent(localTarget);
		vector dir = m_Vehicle.VectorToParent(dirLocal.Normalized());
		TraceParam tp = new TraceParam();
		tp.Start = target - dir * 10;
		tp.End = target;
		tp.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		tp.LayerMask = EPhysicsLayerDefs.Projectile;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		string what = "nothing";
		vector hitLocal;
		if (tp.TraceEnt)
		{
			what = tp.TraceEnt.ClassName() + " '" + tp.ColliderName + "'";
			hitLocal = m_Vehicle.CoordToLocal(tp.Start + (tp.End - tp.Start) * frac);
		}

		Log(string.Format("scan %1 h %2: %3 at %4", side, localTarget[1], what, hitLocal));
	}

	//------------------------------------------------------------------------------------------------
	//! Info only: is the gunner's head covered from this direction (open-top turret)?
	protected void LogHeadExposure(vector target, vector dirLocal)
	{
		vector dir = m_Vehicle.VectorToParent(dirLocal.Normalized());
		TraceParam tp = new TraceParam();
		tp.Start = target - dir * 10;
		tp.End = target + dir * 0.3;
		tp.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		tp.LayerMask = EPhysicsLayerDefs.Projectile;
		GetGame().GetWorld().TraceMove(tp, null);
		string what = "nothing";
		if (tp.TraceEnt)
			what = tp.TraceEnt.ClassName() + " '" + tp.ColliderName + "'";

		Log(string.Format("info: gunner head from %1 first hit %2 (open top - exposed by design)", dirLocal, what));
	}

	//------------------------------------------------------------------------------------------------
	protected void TickArmor()
	{
		if (m_fTime >= 5 && Once("rays"))
		{
			IEntity driver = m_aSeats[0].GetOccupant();
			IEntity gunner = m_aSeats[1].GetOccupant();
			array<vector> dirs = {Vector(0, 0, -1), Vector(1, 0, 0), Vector(-1, 0, 0), Vector(0, 0, 1), Vector(1, 0, -1),
				Vector(-1, 0, -1), Vector(0, -0.35, -1), Vector(1, -0.2, 1)};
			// targets in vehicle space, for replaying the rays offline against the exported colliders (ucx_probe.py)
			if (driver)
				Log(string.Format("armor target driver Head %1 Spine3 %2", m_Vehicle.CoordToLocal(CrewBone(driver, "Head")),
					m_Vehicle.CoordToLocal(CrewBone(driver, "Spine3"))));
			if (gunner)
				Log(string.Format("armor target gunner Head %1 Spine3 %2", m_Vehicle.CoordToLocal(CrewBone(gunner, "Head")),
					m_Vehicle.CoordToLocal(CrewBone(gunner, "Spine3"))));
			// height scan at the gunner's seat: where do the in-game hull colliders really end (offline the exported
			// pieces cover the gunner's chest, in game they did not - 2026-10-14)
			for (float h = 0.90; h < 1.60; h += 0.05)
			{
				LogScan("left", Vector(-0.29, h, -0.59), Vector(1, 0, 0));
				LogScan("rear", Vector(-0.29, h, -0.59), Vector(0, 0, 1));
			}
			foreach (vector d : dirs)
			{
				if (driver)
				{
					// from the front (level and from above) the head is in line with the open visor slot (user
					// 2026-10-14: the slot must not stop bullets)
					ArmorRay("driver head", CrewBone(driver, "Head"), d, d == Vector(0, 0, -1) || d == Vector(0, -0.35, -1));
					ArmorRay("driver chest", CrewBone(driver, "Spine3"), d);
				}

				// open-top turret: the gunner's head is above the walls by design (like the real 222), so it is
				// logged but only his chest must be covered
				if (gunner && d[1] > -0.1)
				{
					ArmorRay("gunner chest", CrewBone(gunner, "Spine3"), d);
					LogHeadExposure(CrewBone(gunner, "Head"), d);
				}
			}
		}

		if (m_fTime >= 6 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Exterior rider seats (cargo compartments of the hull) for the riders mode.
	protected void CollectRiders()
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		if (mgr)
			mgr.GetCompartments(slots);

		foreach (int i, BaseCompartmentSlot s : slots)
		{
			if (!s.Type().ToString().Contains("Cargo"))
				continue;

			m_aSeats.Insert(s);
			m_aSeatNames.Insert(string.Format("rider#%1", i));
		}

		Check(m_aSeats.Count() == 4, string.Format("4 rider seats (found %1)", m_aSeats.Count()));
	}

	//------------------------------------------------------------------------------------------------
	//! Hips of each rider in vehicle space: fender tops are 1.08 m (front) and 1.00 m (rear), Hips ~0.08-0.15 above.
	protected void LogRiders()
	{
		foreach (int i, BaseCompartmentSlot s : m_aSeats)
		{
			IEntity occ = s.GetOccupant();
			if (!occ || !occ.GetAnimation())
				continue;

			Animation anim = occ.GetAnimation();
			TNodeId hips = anim.GetBoneIndex("Hips");
			TNodeId head = anim.GetBoneIndex("Head");
			vector hm[4], em[4];
			anim.GetBoneMatrix(hips, hm);
			anim.GetBoneMatrix(head, em);
			vector hipsLocal = m_Vehicle.CoordToLocal(occ.CoordToParent(hm[3]));
			vector headLocal = m_Vehicle.CoordToLocal(occ.CoordToParent(em[3]));
			vector faceLocal = m_Vehicle.VectorToLocal(occ.GetTransformAxis(2));
			Log(string.Format("%1 hips %2 head %3 facing %4", m_aSeatNames[i], hipsLocal, headLocal, faceLocal));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TickRiders()
	{
		if (m_fTime >= 7 && Once("log"))
			LogRiders();
		if (m_fTime >= 7 && Once("cam1"))
			SetCam(Vector(-6.5, 1.6, 0), Vector(0, 1.1, 0));
		if (m_fTime >= 8 && Once("shot1"))
			Shot("riders_left");
		if (m_fTime >= 8.5 && Once("cam2"))
			SetCam(Vector(6.5, 1.6, 0), Vector(0, 1.1, 0));
		if (m_fTime >= 9.5 && Once("shot2"))
			Shot("riders_right");
		if (m_fTime >= 10 && Once("cam3"))
			SetCam(Vector(0, 1.8, 6.5), Vector(0, 1.1, 0));
		if (m_fTime >= 11 && Once("shot3"))
			Shot("riders_front");
		if (m_fTime >= 11.5 && Once("cam4"))
			SetCam(Vector(0, 1.8, -6.5), Vector(0, 1.1, 0));
		if (m_fTime >= 12.5 && Once("shot4"))
			Shot("riders_rear");
		if (m_fTime >= 13 && Once("cam5"))
			SetCam(Vector(-4.5, 3.5, 4.5), Vector(0, 1.0, 0));
		if (m_fTime >= 14 && Once("shot5"))
			Shot("riders_high_front_left");
		if (m_fTime >= 14.5 && Once("cam6"))
			SetCam(Vector(-2.6, 1.3, 1.45), Vector(-0.85, 1.2, 1.45));
		if (m_fTime >= 15.5 && Once("shot6"))
			Shot("riders_close_front_left");
		if (m_fTime >= 16 && Once("cam7"))
			SetCam(Vector(-2.6, 1.3, -1.45), Vector(-0.88, 1.15, -1.45));
		if (m_fTime >= 17 && Once("shot7"))
			Shot("riders_close_rear_left");
		if (m_fTime >= 18 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsWatched(ResourceName prefab)
	{
		return prefab.Contains("SdKfz222") || prefab.Contains("Jackal") || prefab.Contains("BRDM2/BRDM2.et");
	}

	//------------------------------------------------------------------------------------------------
	protected string LabelText(SCR_EditableEntityUIInfo info)
	{
		array<EEditableEntityLabel> labels = {};
		info.GetEntityLabels(labels);
		string text;
		foreach (EEditableEntityLabel label : labels)
		{
			text += typename.EnumToString(EEditableEntityLabel, label) + " ";
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs where the 222 drops out on its way into the GM content browser: catalog -> placing list -> browser infos
	//! -> label/blacklist filter -> search "222"; then opens the browser for a screenshot.
	protected void GMBrowserCheck(int attempt)
	{
		SCR_ContentBrowserEditorComponent browser = SCR_ContentBrowserEditorComponent.Cast(SCR_ContentBrowserEditorComponent.GetInstance(SCR_ContentBrowserEditorComponent, true));
		if (!browser || browser.GetInfoCount() == 0)
		{
			if (attempt < 20)
			{
				Log("content browser not ready, waiting");
				GetGame().GetCallqueue().CallLater(GMBrowserCheck, 1000, false, attempt + 1);
				return;
			}

			Check(false, "content browser ready");
			EndTest();
			return;
		}

		// 1. catalogs (what SCR_PlaceableEntitiesRegistryFromCatalog reads)
		SCR_EntityCatalogManagerComponent catalogs = SCR_EntityCatalogManagerComponent.GetInstance();
		array<ResourceName> catalogPrefabs = {};
		if (catalogs)
			catalogs.GetFilteredEditorPrefabsOfAllFactions(EEntityCatalogType.VEHICLE, EEditorMode.EDIT, catalogPrefabs, null, null, true, true);

		int found222;
		foreach (ResourceName prefab : catalogPrefabs)
		{
			if (IsWatched(prefab))
				Log("catalog VEHICLE/EDIT: " + prefab);

			if (prefab.Contains("SdKfz222"))
				found222++;
		}

		Log(string.Format("catalog VEHICLE/EDIT entries: %1", catalogPrefabs.Count()));
		Check(found222 == 3, string.Format("222 in vehicle catalogs (found %1 of 3)", found222));

		// 2. GM placing list (registries) + 3. browser infos and filter
		SCR_PlacingEditorComponentClass placing = SCR_PlacingEditorComponentClass.Cast(SCR_PlacingEditorComponentClass.GetInstance(SCR_PlacingEditorComponent, true));
		array<ResourceName> placeable = {};
		if (placing)
			placing.GetPrefabs(placeable, true);

		array<EEditableEntityLabel> blackList = {};
		browser.GetValidBlackListedLabels(blackList);
		string blackText;
		foreach (EEditableEntityLabel blackLabel : blackList)
		{
			blackText += typename.EnumToString(EEditableEntityLabel, blackLabel) + " ";
		}

		Log(string.Format("placing list %1 prefabs, browser infos %2, filtered %3, blacklisted labels: %4, active labels %5",
			placeable.Count(), browser.GetInfoCount(), browser.GetFilteredPrefabCount(), blackText, browser.GetActiveLabelCount()));

		int placed222, shown222;
		for (int i = 0; i < placeable.Count(); i++)
		{
			if (!IsWatched(placeable[i]))
				continue;

			SCR_EditableEntityUIInfo info = browser.GetInfo(i);
			bool shown = browser.IsPrefabIDAvailable(i);
			if (placeable[i].Contains("SdKfz222"))
			{
				placed222++;
				if (info && shown)
					shown222++;

				if (info)
					Check(info.HasEntityLabel(EEditableEntityLabel.ENTITYTYPE_VEHICLE), "ENTITYTYPE_VEHICLE label on " + placeable[i]);
			}

			if (info)
				Log(string.Format("placing #%1 %2 name '%3' shown=%4 labels %5", i, placeable[i], info.GetName(), shown, LabelText(info)));
			else
				Log(string.Format("placing #%1 %2 NO UI INFO", i, placeable[i]));
		}

		Check(placed222 == 3, string.Format("222 in GM placing list (found %1 of 3)", placed222));
		Check(shown222 == 3, string.Format("222 shown by the content browser filter (%1 of 3)", shown222));

		// 4. search "222" the way the browser does
		browser.SetCurrentSearch("222");
		browser.FilterEntries();
		int hits = browser.GetFilteredPrefabCount();
		for (int h = 0; h < hits; h++)
		{
			int id = browser.GetFilteredPrefabID(h);
			SCR_EditableEntityUIInfo hitInfo = browser.GetInfo(id);
			string hitName;
			if (hitInfo)
				hitName = hitInfo.GetName();

			Log(string.Format("search '222' hit #%1 %2 '%3'", id, browser.GetResourceNamePrefabID(id), hitName));
		}

		// info only: the GM search is unreliable (user), the fix is checked on the Vehicle tab instead
		Log(string.Format("info: search '222' finds %1 entries", hits));

		// 5. Vehicle tab (browser state 3 = label ENTITYTYPE_VEHICLE in vanilla EditorModeEdit.et)
		browser.SetCurrentSearch(string.Empty);
		browser.OpenBrowser(3);
		GetGame().GetCallqueue().CallLater(GMBrowserVehicleTab, 3000);
	}

	//------------------------------------------------------------------------------------------------
	//! With the Vehicle tab open: find the 222 in the filtered list and turn to its page for the screenshot.
	protected void GMBrowserVehicleTab()
	{
		SCR_ContentBrowserEditorComponent browser = SCR_ContentBrowserEditorComponent.Cast(SCR_ContentBrowserEditorComponent.GetInstance(SCR_ContentBrowserEditorComponent, true));
		if (!browser)
		{
			Check(false, "content browser for the Vehicle tab");
			EndTest();
			return;
		}

		int perPage = browser.GetPageEntryCount();
		int count = browser.GetFilteredPrefabCount();
		int found, firstPos = -1;
		for (int f = 0; f < count; f++)
		{
			ResourceName prefab = browser.GetResourceNamePrefabID(browser.GetFilteredPrefabID(f));
			if (!prefab.Contains("SdKfz222"))
				continue;

			found++;
			if (firstPos < 0)
				firstPos = f;

			int page = 1;
			if (perPage > 0)
				page = f / perPage + 1;

			Log(string.Format("Vehicle tab position %1 (page %2): %3", f, page, prefab));
		}

		Log(string.Format("Vehicle tab: %1 entries, %2 per page, state %3", count, perPage, browser.GetBrowserStateIndex()));
		Check(found == 3, string.Format("222 in the GM Vehicle tab (%1 of 3)", found));
		if (firstPos >= 0 && perPage > 0)
		{
			browser.SetPageIndex(firstPos / perPage);
			browser.FilterEntries();
		}

		GetGame().GetCallqueue().CallLater(GMBrowserShot, 2000);
	}

	//------------------------------------------------------------------------------------------------
	protected void GMBrowserShot()
	{
		Shot("gm_browser_vehicle_tab");
		GetGame().GetCallqueue().CallLater(EndTest, 2000);
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		Log(string.Format("TEST COMPLETE mode=%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("skztestkeep"))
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
		if (System.IsCLIParam("skztest") && !System.IsConsoleApp())
			SKZ_AutoTest.Start();
	}
}
