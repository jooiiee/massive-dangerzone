//! Automated in-game test of the Jackal (development aid; runs only with -jmktest, stays in published builds).
//! Runs only when the game is started with -jmktest[=mode]. Modes:
//!   spawn   (default) armed Jackal with a full crew (driver, 2 rear, seated front-left M249 gunner, Mk19 top
//!           gunner) on the airfield runway: exterior Game Master camera shots, both guns fire, trunk contents,
//!           scripted drive (wheels must spin, forward), first-person views
//!   manual  armed Jackal on the runway with the GM camera on it, nothing else; the game stays open
//!   getin   empty Jackal with a coloured sphere on every action context (get-in prompts, gunner contexts),
//!           logged with colour + name, and side/top shots for the user to mark corrections
//!   paint   tan, green and black Jackal side by side on the runway (paint variants), exterior shots
//!   compass empty Jackal: dash compass close-ups at the real heading, then forced 0 (N under the mark) and 90 (E)
//!   pintle  empty Jackal: close-ups of the front-left M249 mount, then with only the M249 gunner seated
//!   mk19    crewed Jackal: Mk19 muzzle/magazine state + weapon bones, fire check, gunner view with and without ADS
//!   probe_uh1  like probe, for the UH-1H door gunner mount only
//!   probe   spawn vanilla reference vehicles/weapons and log every bone of them and their slot children
//!           (positions used to place the Jackal's seats, turret pivots and hand points)
//! Logs "[JMK]" lines with PASS/FAIL verdicts, ends with "TEST COMPLETE ... failures=N" and closes the
//! game unless -jmktestkeep is given. Screenshots go to <profile>\profile\JMK_<n>_<tag>.bmp.
class JMK_AutoTest
{
	protected static ref JMK_AutoTest s_Instance;

	protected string m_sMode;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};
	protected ref array<IEntity> m_aProbes = {};
	protected ref array<vector> m_aRunwayMarks = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("jmktest", mode);
		s_Instance = new JMK_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[JMK] scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Begin, 10000);
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the mouse pointer in the bottom-left corner: from the middle it hovers over a spawned vehicle and the GM info
	//! card covers the screenshots (user rule 2026-10-12). The GM hover traces the world under the pointer even over the
	//! toolbars, so the corner must show ground in every frame (A-29 session: bottom-left was clean in all close-ups).
	//! Called only when a camera is set and right before each shot (same frame) - a 500 ms loop froze 2 "run now" launches
	//! while the user was active (2026-10-12). Always on for screenshot runs, run-now included (orchestrator rule
	//! 2026-10-13); -noparkcursor only for runs without screenshots.
	//! Per shot it picks the first corner / edge midpoint whose ray from the current camera hits no entity (only terrain,
	//! sky or nothing) - an eye-level shot from a gunner seat had the vehicle under the bottom-left corner (FAV D13).
	static void ParkCursor()
	{
		if (System.IsCLIParam("noparkcursor"))
			return;

		InputManager input = GetGame().GetInputManager();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!input || !workspace || !input.GetMouseDeviceHandler())
			return;

		// native (render-target) pixels: GetWidth/GetHeight, ProjScreenToWorldNative and SetCursorPosition all use them
		float w = workspace.GetWidth();
		float h = workspace.GetHeight();
		array<float> xs = {2, 2, w - 2, w - 2, w * 0.5, w * 0.5, 2, w - 2};
		array<float> ys = {h - 2, 2, h - 2, 2, h - 2, 2, h * 0.5, h * 0.5};
		BaseWorld world = GetGame().GetWorld();
		foreach (int i, float x : xs)
		{
			vector dir;
			vector start = workspace.ProjScreenToWorldNative(x, ys[i], dir, world, -1);
			TraceParam tp = new TraceParam();
			tp.Start = start;
			tp.End = start + dir * 500;
			tp.Flags = TraceFlags.ENTS | TraceFlags.WORLD | TraceFlags.OCEAN;
			world.TraceMove(tp, null);
			if (!IsEditableUnder(tp.TraceEnt))
			{
				input.GetMouseDeviceHandler().SetCursorPosition(x, ys[i]);
				PrintFormat("[JMK] ParkCursor: spot %1 (%2, %3)", i, x, ys[i]);
				return;
			}
		}
		PrintFormat("[JMK] ParkCursor: no clear corner in this shot (pointer over an entity everywhere) - reframe it");
		input.GetMouseDeviceHandler().SetCursorPosition(2, h - 2);
	}

	//------------------------------------------------------------------------------------------------
	//! Same test as the GM hover (SCR_CursorEditorUIComponent.TraceEntity): the card opens only over an entity that is,
	//! or hangs under, an SCR_EditableEntityComponent owner - terrain, runway pieces and decals are fine.
	static bool IsEditableUnder(IEntity ent)
	{
		if (!ent || ent.IsInherited(GenericTerrainEntity))
			return false;

		GenericEntity ge = GenericEntity.Cast(ent);
		while (ge)
		{
			if (ge.FindComponent(SCR_EditableEntityComponent))
				return true;

			ge = GenericEntity.Cast(ge.GetParent());
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! After a camera move: park once the new view is in place (parking before the move picked a spot for the OLD view,
	//! the pointer then sat on the vehicle and the card stayed open into the shot - FAV D20 m249_mount)
	static void ParkCursorAfterCameraMove()
	{
		GetGame().GetCallqueue().CallLater(ParkCursor, 300, false);
	}

	//------------------------------------------------------------------------------------------------
	//! E8/E9 probe (Mk19 on the Jackal ring, the FAV and the Rally S1203): configured aiming limits vs the angle the turret
	//! really reaches, the barrel bone pitch in the world, and the sight bones the inherited M2 graph animates by name
	//! (w_sight / w_sight_slider = the Mk19 model's folding leaf "ranging" sight). One line per state, tag [MK19AIM].
	static void Mk19AimLog(TurretControllerComponent tc, string tag)
	{
		if (!tc)
		{
			PrintFormat("[MK19AIM] %1: no turret controller", tag);
			return;
		}

		TurretComponent turret = tc.GetTurretComponent();
		vector limH, limV;
		turret.GetAimingLimits(limH, limV);
		vector aimDir = turret.GetAimingDirectionWorld();
		PrintFormat("[MK19AIM] %1: limits H %2 V %3 | aiming rotation %4 wanted %5 | aim pitch world %6 deg | ADS %7 sights %8",
			tag, limH, limV, turret.GetAimingRotation(), turret.GetAimingRotationWanted(),
			(Math.Asin(aimDir[1]) * Math.RAD2DEG).ToString(6, 1), tc.IsWeaponADS(), tc.GetCurrentSights());

		if (!tc.GetWeaponManager() || !tc.GetWeaponManager().GetCurrentWeapon())
			return;

		IEntity we = tc.GetWeaponManager().GetCurrentWeapon().GetOwner();
		Animation anim = we.GetAnimation();
		if (!anim)
			return;

		array<string> names = {};
		anim.GetBoneNames(names);
		array<string> bones = {"w_turret_vertical", "w_sight", "w_sight_slider"};
		foreach (string b : bones)
		{
			if (!names.Contains(b))
			{
				PrintFormat("[MK19AIM] %1:   bone %2 missing", tag, b);
				continue;
			}

			vector bm[4];
			anim.GetBoneMatrix(anim.GetBoneIndex(b), bm);
			vector fwdWorld = we.VectorToParent(bm[2]);
			PrintFormat("[MK19AIM] %1:   %2 pos %3 y %4 z %5 | z pitch world %6 deg", tag, b, bm[3], bm[1], bm[2],
				(Math.Asin(fwdWorld[1]) * Math.RAD2DEG).ToString(6, 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! E8/E9 timeline, shared by the Jackal (ring) and FAV (top gunner) harnesses: idle, forced full depression and
	//! elevation (beyond any limit), firing, then the player in the seat aiming down the sights.
	//! Returns a step name when the caller should take a screenshot, "" otherwise.
	static string Mk19AimStep(TurretControllerComponent tc, float t, array<string> done, out bool possess, out bool finished)
	{
		possess = false;
		finished = false;
		array<float> at = {6, 6.5, 8.5, 9, 11, 11.5, 12.5, 13.5, 14, 15.5, 16.5, 17};
		array<string> steps = {"idle", "cmd_down", "down", "cmd_up", "up", "cmd_level_fire", "firing", "fire_off", "possess",
			"ads_on", "ads", "end"};
		foreach (int i, string step : steps)
		{
			if (t < at[i] || done.Contains("aim_" + step))
				continue;

			done.Insert("aim_" + step);
			if (step == "cmd_down" && tc)
				tc.SetAimingAngles(0, -45 * Math.DEG2RAD);
			else if (step == "cmd_up" && tc)
				tc.SetAimingAngles(0, 60 * Math.DEG2RAD);
			else if (step == "cmd_level_fire" && tc)
			{
				tc.SetAimingAngles(0, 0);
				tc.SetFireWeaponWanted(true);
			}
			else if (step == "fire_off" && tc)
				tc.SetFireWeaponWanted(false);
			else if (step == "possess")
				possess = true;
			else if (step == "ads_on" && tc)
			{
				tc.SetWeaponADSInput(true);
				tc.SetWeaponADS(true);
			}
			else if (step == "end")
				finished = true;
			else
			{
				Mk19AimLog(tc, step);
				return step;
			}
		}
		if (tc && t >= 15.5 && t < 16.5)
			tc.SetWeaponADSInput(true);
		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[JMK] t=%1 %2", m_fTime.ToString(5, 1), msg);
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
		// variant prefix (runs do not overwrite each other) and only file-name-safe characters
		tag.Replace("#", "_");
		tag.Replace(":", "_");
		string path = string.Format("$profile:JMK_%1_%2_%3", m_sVariant, m_iShot, tag);
		ParkCursor();
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	//! Ground position `dist` metres in front of the start camera, `side` metres to its right.
	protected void GroundFrame(float dist, float side, out vector mat[4])
	{
		BaseWorld world = GetGame().GetWorld();
		vector cam[4];
		world.GetCurrentCamera(cam);
		vector fwd = cam[2];
		fwd[1] = 0;
		fwd.Normalize();
		if (fwd.LengthSq() < 0.1)
			fwd = vector.Forward;

		Math3D.DirectionAndUpMatrix(fwd, vector.Up, mat);
		vector pos = cam[3] + fwd * dist + mat[0] * side;
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 60, pos[2]);
		tp.End = Vector(pos[0], ground - 5, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		float frac = world.TraceMove(tp, null);
		pos[1] = tp.Start[1] - frac * 65 + 0.3;
		mat[3] = pos;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnAt(ResourceName res, float dist, float side)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		GroundFrame(dist, side, params.Transform);
		IEntity e = GetGame().SpawnEntityPrefab(Resource.Load(res), GetGame().GetWorld(), params);
		Check(e != null, "spawned " + res);
		return e;
	}

	//------------------------------------------------------------------------------------------------
	protected void Begin()
	{
		if (m_sMode == "manual")
		{
			BeginManual();
			return;
		}

		if (m_sMode == "mk19")
		{
			m_sVariant = "mk19";
			BeginSpawn();
			return;
		}

		if (m_sMode == "mk19aim")
		{
			m_sVariant = "mk19aim";
			BeginSpawn();
			return;
		}

		if (m_sMode == "paint")
		{
			m_sVariant = "paint";
			BeginManual();
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		if (m_sMode == "compass")
		{
			m_sVariant = "compass";
			BeginManual();
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		if (m_sMode == "getin")
		{
			m_sVariant = "getin";
			BeginManual();
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		if (m_sMode == "pintle")
		{
			m_sVariant = "pintle";
			BeginManual();
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		if (m_sMode == "" || m_sMode == "spawn")
		{
			m_sMode = "spawn";
			BeginSpawn();
			return;
		}

		if (m_sMode == "probe_uh1")
		{
			// seated door-gunner pose candidate: UH-1H M60D mount bones (gunner sits at the mount's Scene_Root)
			m_aProbes.Insert(SpawnAt("{DDDD9B51F1234DF3}Prefabs/Vehicles/Helicopters/UH1H/UH1H_armed.et", 30, 0));
			m_sMode = "probe";
		}
		else if (m_sMode == "probe")
		{
			// vanilla Humvee with ring M2, UAZ with pintle PKM, the MK19 mod's Humvee, a loose M249
			m_aProbes.Insert(SpawnAt("{3EA6F47D95867114}Prefabs/Vehicles/Wheeled/M998/M1025_armed_M2HB.et", 30, -12));
			m_aProbes.Insert(SpawnAt("{0B4DEA8078B78A9B}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469_PKM.et", 30, 0));
			m_aProbes.Insert(SpawnAt("{5C54423CC80D1C96}Prefabs/Vehicles/Wheeled/M998/M1025_armed_Mk19_f.et", 30, 12));
			m_aProbes.Insert(SpawnAt("{D2B48DEBEF38D7D7}Prefabs/Weapons/MachineGuns/M249/MG_M249.et", 20, 0));
		}

		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fTime += 0.25;
		if (m_sMode == "spawn")
		{
			TickSpawn();
			return;
		}

		if (m_sMode == "mk19")
		{
			TickMk19();
			return;
		}

		if (m_sMode == "mk19aim")
		{
			TickMk19Aim();
			return;
		}

		if (m_sMode == "pintle")
		{
			TickPintle();
			return;
		}

		if (m_sMode == "getin")
		{
			TickGetIn();
			return;
		}

		if (m_sMode == "compass")
		{
			TickCompass();
			return;
		}

		if (m_sMode == "paint")
		{
			TickPaint();
			return;
		}

		if (m_sMode == "probe")
		{
			if (m_fTime >= 4 && Once("dump"))
			{
				foreach (IEntity e : m_aProbes)
				{
					if (e)
						DumpEntity(e, 0);
				}
			}

			if (m_fTime >= 5 && Once("end"))
				EndTest();

			return;
		}

		if (Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// spawn mode
	//------------------------------------------------------------------------------------------------
	static const ResourceName JACKAL = "{F433B47C6AF94F58}Prefabs/Vehicles/Wheeled/Jackal/Jackal_MK19_M249.et";
	static const ResourceName CREW = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";

	protected IEntity m_Vehicle;
	protected ResourceName m_Prefab = JACKAL;
	protected string m_sVariant = "armed";
	protected ref array<IEntity> m_aCrew = {};
	protected ref array<BaseCompartmentSlot> m_aSeats = {};
	protected ref array<string> m_aSeatNames = {};
	protected int m_iBoardTries;
	protected int m_iAmmoPintle;
	protected int m_iAmmoRing;
	protected IEntity m_DroppedBox;

	//------------------------------------------------------------------------------------------------
	protected void BeginSpawn()
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		// flat ground: the airfield runway (the start camera once put the car on a rocky slope, where it rolled back)
		// flat ground: the airfield runway (the start camera once put the car on a rocky slope, where it rolled back)
		vector start, dir;
		if (FindRunway(GetGame().GetWorld(), start, dir))
		{
			Math3D.DirectionAndUpMatrix(dir, vector.Up, params.Transform);
			params.Transform[3] = GroundAt(start);
		}
		else
		{
			GroundFrame(25, 0, params.Transform);
		}

		m_Vehicle = GetGame().SpawnEntityPrefab(Resource.Load(m_Prefab), GetGame().GetWorld(), params);
		Check(m_Vehicle != null, "Jackal spawned");
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		vector side = params.Transform[0];
		vector spawnPos = params.Transform[3];
		DumpSlots(m_Vehicle);
		CollectSeats();
		Check(m_aSeats.Count() == 5, string.Format("5 crew positions (found %1)", m_aSeats.Count()));
		for (int i = 0; i < m_aSeats.Count(); i++)
		{
			params.Transform[3] = GroundAt(spawnPos + side * (4 + i));
			m_aCrew.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params));
		}

		GetGame().GetCallqueue().CallLater(Board, 1500);
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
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
	//! Finds the longest pair of runway marking decals and returns start position + heading along it.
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
		Log(string.Format("runway %1 m from %2 heading %3", best, a, dir));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Manual session for the user: the armed Jackal on the runway, Game Master camera on it, nothing automated and the
	//! game stays open (no EndTest).
	protected void BeginManual()
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector start, dir;
		if (FindRunway(GetGame().GetWorld(), start, dir))
		{
			Math3D.DirectionAndUpMatrix(dir, vector.Up, params.Transform);
			params.Transform[3] = GroundAt(start);
		}
		else
		{
			GroundFrame(25, 0, params.Transform);
		}

		m_Vehicle = GetGame().SpawnEntityPrefab(Resource.Load(m_Prefab), GetGame().GetWorld(), params);
		Check(m_Vehicle != null, "Jackal spawned for manual testing");
		if (m_Vehicle)
			GetGame().GetCallqueue().CallLater(ManualCam, 1500);
	}

	//------------------------------------------------------------------------------------------------
	protected void ManualCam()
	{
		SetCam(Vector(-7, 3.5, 7), Vector(0, 1.2, 0));
		Log("manual session ready - no automated steps");
	}

	//------------------------------------------------------------------------------------------------
	//! Vehicle compartments plus the compartments of the turrets in its slots.
	protected void CollectSeats()
	{
		AddSeats(m_Vehicle, "vehicle");
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		array<EntitySlotInfo> infos = {};
		slots.GetSlotInfos(infos);
		foreach (EntitySlotInfo info : infos)
		{
			IEntity e = info.GetAttachedEntity();
			if (e && e.FindComponent(TurretControllerComponent))
				AddSeats(e, info.GetSourceName());
		}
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
			// a turret's compartments can also be listed by the vehicle once registered: skip duplicates
			if (m_aSeats.Contains(s))
				continue;

			m_aSeats.Insert(s);
			m_aSeatNames.Insert(string.Format("%1#%2:%3", tag, i, s.Type().ToString()));
			Log(string.Format("seat %1#%2 %3", tag, i, s.Type().ToString()));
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

			// character root in vehicle space: feet must be inside the vehicle (y > 0.8), not under it
			vector local = m_Vehicle.CoordToLocal(occ.GetOrigin());
			Log(string.Format("seat %1 occupant at %2", m_aSeatNames[i], local));
			Check(local[1] > 0.8, "occupant of " + m_aSeatNames[i] + " is inside the vehicle");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent TurretCtrl(string slotName)
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName(slotName);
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
	protected void TickSpawn()
	{
		if (!m_Vehicle)
		{
			Check(false, "vehicle still exists");
			EndTest();
			return;
		}

		// exterior views (Game Master camera, vehicle space: x right, y up, z forward)
		if (m_fTime >= 6 && Once("cam1"))
			SetCam(Vector(-5.5, 2.8, 6.5), Vector(0, 1.3, 0.3));
		if (m_fTime >= 7 && Once("shot1"))
			Shot("front_left");
		if (m_fTime >= 7.5 && Once("cam2"))
			SetCam(Vector(-9, 1.7, 0), Vector(0, 1.4, 0));
		if (m_fTime >= 8.5 && Once("shot2"))
			Shot("left");
		if (m_fTime >= 9 && Once("cam3"))
			SetCam(Vector(5.5, 3, -6.5), Vector(0, 1.3, -0.3));
		if (m_fTime >= 10 && Once("shot3"))
			Shot("rear_right");
		if (m_fTime >= 10.5 && Once("cam4"))
			SetCam(Vector(-2.4, 2.6, 4.2), Vector(-0.5, 1.9, 2.0));
		if (m_fTime >= 11.5 && Once("shot4"))
			Shot("pintle_close");
		if (m_fTime >= 12 && Once("cam5"))
			SetCam(Vector(-1.2, 2.6, 4.6), Vector(-0.45, 1.75, 1.9));
		if (m_fTime >= 13 && Once("shot5"))
			Shot("gunner_front");
		if (m_fTime >= 13.5 && Once("cam6"))
			SetCam(Vector(4.5, 2.4, 3.5), Vector(0.2, 1.5, 1.2));
		if (m_fTime >= 14.5 && Once("shot6"))
			Shot("driver_side");
		if (m_fTime >= 14.6 && Once("cam7"))
			SetCam(Vector(-0.5385, 2.05, 1.55), Vector(-0.5385, 1.95, 4.5));
		if (m_fTime >= 14.9 && Once("shot7"))
			Shot("along_gun");

		// weapons: both gunners fire for 2 s
		if (m_fTime >= 15 && Once("fire_on"))
		{
			m_iAmmoPintle = Ammo(TurretCtrl("PintleTurret"));
			m_iAmmoRing = Ammo(TurretCtrl("RingTurret"));
			Log(string.Format("ammo before: M249 %1, Mk19 %2", m_iAmmoPintle, m_iAmmoRing));
			if (TurretCtrl("RingTurret"))
				TurretCtrl("RingTurret").SetFireWeaponWanted(true);
			SetCam(Vector(-7, 3, 5), Vector(0, 1.8, 2));
			if (TurretCtrl("PintleTurret"))
				TurretCtrl("PintleTurret").SetFireWeaponWanted(true);
		}
		if (m_fTime >= 16 && Once("shot_fire"))
			Shot("firing");
		if (m_fTime >= 17 && Once("fire_off"))
		{
			if (TurretCtrl("PintleTurret"))
				TurretCtrl("PintleTurret").SetFireWeaponWanted(false);
			if (TurretCtrl("RingTurret"))
				TurretCtrl("RingTurret").SetFireWeaponWanted(false);
		}
		if (m_fTime >= 18 && Once("ammo_after"))
		{
			int pintle = Ammo(TurretCtrl("PintleTurret"));
			int ring = Ammo(TurretCtrl("RingTurret"));
			Log(string.Format("ammo after: M249 %1, Mk19 %2", pintle, ring));
			Check(pintle >= 0 && pintle < m_iAmmoPintle, "M249 fired");
			Check(ring >= 0 && ring < m_iAmmoRing, "Mk19 fired");
			DumpTrunk();
		}

		// drive: AI driver seated, the test feeds throttle straight into the simulation
		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(m_Vehicle.FindComponent(VehicleWheeledSimulation));
		CarControllerComponent car = CarControllerComponent.Cast(m_Vehicle.FindComponent(CarControllerComponent));
		if (m_fTime >= 18.5 && Once("drive_on"))
		{
			// the AI driver holds the controls (scripted throttle stayed at 0 km/h): switch its AI off for the drive
			IEntity driver = m_aSeats[0].GetOccupant();
			if (driver)
			{
				AIControlComponent ai = AIControlComponent.Cast(driver.FindComponent(AIControlComponent));
				if (ai)
					ai.DeactivateAI();
			}
			DumpBones(m_Vehicle, {"jk_wheel_L01", "jk_rot_L01", "jk_susp_L01", "jk_wheel_R02"});
			if (car)
			{
				car.ForceStartEngine();
				car.SetPersistentHandBrake(false);
			}
		}
		if (m_fTime >= 19 && m_fTime < 26 && sim)
		{
			sim.SetBreak(0, false);
			sim.SetGear(2);
			sim.SetThrottle(0.8);
			vector m[4];
			m_Vehicle.GetWorldTransform(m);
			SetCamWorld(m[3] - m[0] * 8 + m[2] * 2 + Vector(0, 1.8, 0), m[3] + Vector(0, 1.2, 0));
		}
		if (m_fTime >= 23 && Once("drive_shot"))
		{
			Shot("driving_left");
			DumpBones(m_Vehicle, {"jk_wheel_L01", "jk_rot_L01", "jk_susp_L01", "jk_wheel_R02"});
			vector vel = m_Vehicle.GetPhysics().GetVelocity();
			vector vm[4];
			m_Vehicle.GetWorldTransform(vm);
			float fwdSpeed = vector.Dot(vel, vm[2]) * 3.6;
			Log(string.Format("speed %1 km/h (along the vehicle forward axis %2 km/h), rpm %3, gear %4", (vel.Length() * 3.6).ToString(5, 1), fwdSpeed.ToString(5, 1), sim.EngineGetRPM(), sim.GetGear()));
			Check(fwdSpeed > 5, "drives forward in gear 2");
		}
		if (m_fTime >= 25.5 && Once("drive_check"))
			Check(m_Vehicle.GetPhysics().GetVelocity().Length() > 2, "Jackal drives (speed > 7 km/h)");
		if (m_fTime >= 26 && Once("drive_off") && sim)
		{
			sim.SetThrottle(0);
			sim.SetBreak(1, true);
		}

		// first-person views from the crew positions
		if (m_fTime >= 29 && Once("pov_driver"))
			Possess(m_aSeats[0].GetOccupant());
		if (m_fTime >= 31 && Once("shot_driver"))
			Shot("pov_driver");
		for (int i = 1; i < m_aSeats.Count(); i++)
		{
			float t = 31 + i * 2.5;
			if (m_fTime >= t && Once("pov_" + i))
				Possess(m_aSeats[i].GetOccupant());
			if (m_fTime >= t + 2 && Once("shot_pov_" + i))
				Shot("pov_" + m_aSeatNames[i].Substring(0, Math.Min(12, m_aSeatNames[i].Length())));
		}

		if (m_fTime >= 31 + m_aSeats.Count() * 2.5 + 1 && Once("third"))
		{
			IEntity gunner = m_aSeats[m_aSeats.Count() - 1].GetOccupant();
			if (gunner)
			{
				CameraHandlerComponent camHandler = CameraHandlerComponent.Cast(gunner.FindComponent(CameraHandlerComponent));
				if (camHandler)
					camHandler.SetThirdPerson(true);
			}
		}
		if (m_fTime >= 31 + m_aSeats.Count() * 2.5 + 3 && Once("shot_third"))
			Shot("third_person_last_gunner");
		if (m_fTime >= 31 + m_aSeats.Count() * 2.5 + 4 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// mk19 mode
	//------------------------------------------------------------------------------------------------
	protected int RingSeat()
	{
		// the vehicle lists the turret compartments as its own once they are registered: match by owner entity
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("RingTurret");
		if (!info || !info.GetAttachedEntity())
			return -1;

		foreach (int i, BaseCompartmentSlot s : m_aSeats)
		{
			if (s.GetOwner() == info.GetAttachedEntity())
				return i;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! Mk19 weapon state: muzzle type, magazine, chamber, fire mode, sights points (weapon space).
	protected void LogMk19(TurretControllerComponent tc)
	{
		if (!tc || !tc.GetWeaponManager() || !tc.GetWeaponManager().GetCurrentWeapon())
		{
			Check(false, "Mk19 weapon present");
			return;
		}

		BaseWeaponComponent weapon = tc.GetWeaponManager().GetCurrentWeapon();
		IEntity we = weapon.GetOwner();
		Log("Mk19 weapon entity " + we.GetPrefabData().GetPrefabName());
		BaseMuzzleComponent muzzle = weapon.GetCurrentMuzzle();
		if (muzzle)
		{
			string mag = "none";
			if (muzzle.GetMagazine())
				mag = muzzle.GetMagazine().GetOwner().GetPrefabData().GetPrefabName();

			string fm = "none";
			if (muzzle.GetCurrentFireMode())
				fm = typename.EnumToString(EWeaponFiremodeType, muzzle.GetCurrentFireMode().GetFiremodeType());

			Log(string.Format("Mk19 muzzle type %1, ammo %2/%3, chambered %4, barrels %5, fire mode %6 (%7 modes), magazine %8",
				typename.EnumToString(EMuzzleType, muzzle.GetMuzzleType()), muzzle.GetAmmoCount(), muzzle.GetMaxAmmoCount(),
				muzzle.IsCurrentBarrelChambered(), muzzle.GetBarrelsCount(), fm, muzzle.GetFireModesCount(), mag));
		}

		BaseSightsComponent sights = tc.GetCurrentSights();
		if (sights)
		{
			string owner = "?";
			if (sights.GetOwner() && sights.GetOwner().GetPrefabData())
				owner = sights.GetOwner().GetPrefabData().GetPrefabName();

			Log(string.Format("Mk19 current sights on %1: rear %2 front %3 (weapon space rear %4 front %5)", owner,
				we.CoordToLocal(sights.GetSightsRearPosition()), we.CoordToLocal(sights.GetSightsFrontPosition()),
				sights.GetSightsRearPosition(true), sights.GetSightsFrontPosition(true)));
		}

		DumpEntity(we, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void LogAdsCamera(TurretControllerComponent tc)
	{
		vector m[4];
		float fov;
		if (!tc.GetCurrentSightsCameraTransform(m, fov))
		{
			Log("no sights camera transform");
			return;
		}

		IEntity we = tc.GetWeaponManager().GetCurrentWeapon().GetOwner();
		Log(string.Format("ADS %1: camera in weapon space %2 dir %3, fov %4", tc.IsWeaponADS(), we.CoordToLocal(m[3]), we.VectorToLocal(m[2]), fov));
	}

	//------------------------------------------------------------------------------------------------
	//! -jmktest=mk19aim: E8 (depression limit) + E9 ("ranging sight") probe on the ring Mk19, side view of the gun
	protected void TickMk19Aim()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		TurretControllerComponent ring = TurretCtrl("RingTurret");
		if (m_fTime >= 5.5 && Once("aim_cam"))
			SetCam(Vector(-2.6, 2.9, 1.2), Vector(0, 2.55, 0.4));
		bool possess, finished;
		string step = Mk19AimStep(ring, m_fTime, m_aDone, possess, finished);
		if (step != "" && step != "ads")
			Shot("aim_" + step);
		if (possess)
		{
			int seat = RingSeat();
			if (seat >= 0)
				Possess(m_aSeats[seat].GetOccupant());
		}
		if (step == "ads")
			Shot("aim_ads_view");
		if (finished)
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void TickMk19()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		TurretControllerComponent ring = TurretCtrl("RingTurret");
		int seat = RingSeat();

		// front-left M249 gunner (UH-1H door-gunner pose): side and front-left close-ups
		if (m_fTime >= 2.4 && Once("cam_pintle_side"))
			SetCam(Vector(-4.5, 1.9, 2.0), Vector(-0.4, 1.3, 2.0));
		if (m_fTime >= 3.2 && Once("shot_pintle_side"))
			Shot("m249_gunner_side");
		if (m_fTime >= 3.3 && Once("cam_pintle_low"))
			SetCam(Vector(-3.2, 0.9, 3.4), Vector(-0.5, 1.2, 1.9));
		if (m_fTime >= 4 && Once("shot_pintle_low"))
			Shot("m249_gunner_legs");
		if (m_fTime >= 4.2 && Once("cam_pintle_front"))
			SetCam(Vector(-1.8, 2.4, 4.4), Vector(-0.45, 1.6, 1.8));
		if (m_fTime >= 5 && Once("shot_pintle_front"))
			Shot("m249_gunner_front");

		// dropped Mk19 box: spawned 1.2 m above the ground beside the car - must land on the ground (collision)
		if (m_fTime >= 1 && Once("drop_box"))
		{
			EntitySpawnParams bp = new EntitySpawnParams();
			bp.TransformMode = ETransformMode.WORLD;
			m_Vehicle.GetWorldTransform(bp.Transform);
			bp.Transform[3] = GroundAt(m_Vehicle.CoordToParent(Vector(-2.4, 0, 0.5))) + Vector(0, 1.2, 0);
			m_DroppedBox = GetGame().SpawnEntityPrefab(Resource.Load("{AAB6A7B10E7C74C6}Prefabs/Weapons/Magazines/JMK_Box_40x53_Mk19_32rnd.et"), GetGame().GetWorld(), bp);
		}
		if (m_fTime >= 5 && Once("box_check") && m_DroppedBox)
		{
			vector bpos = m_DroppedBox.GetOrigin();
			// surface under the box (runway objects stand above the terrain), the box itself excluded from the trace
			TraceParam tp = new TraceParam();
			tp.Start = bpos + Vector(0, 3, 0);
			tp.End = bpos - Vector(0, 5, 0);
			tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			tp.Exclude = m_DroppedBox;
			float ground = tp.Start[1] - GetGame().GetWorld().TraceMove(tp, null) * 8;
			Log(string.Format("dropped Mk19 box %1 m above the ground", (bpos[1] - ground).ToString(5, 2)));
			// info only: a box spawned by script does not start simulating (it stays where it was spawned), so this is no
			// drop test; the collision check is the absence of "RigidBody ... without geometry" in the log
			Log("(info) script-spawned boxes do not simulate - no drop verdict");
			SetCamWorld(bpos + m_Vehicle.VectorToParent(Vector(-1.2, 0.6, 0.4)), bpos);
		}
		if (m_fTime >= 5.4 && Once("shot_box"))
			Shot("box_dropped");
		if (m_fTime >= 5.5 && Once("cam_side"))
			SetCam(Vector(-2.6, 2.9, 1.2), Vector(0, 2.55, 0.4));
		if (m_fTime >= 6 && Once("shot_side"))
			Shot("ring_side");

		if (m_fTime >= 6.5 && Once("state"))
		{
			Check(seat >= 0 && m_aSeats[seat].GetOccupant() != null, "Mk19 gunner seated");
			LogMk19(ring);
			m_iAmmoRing = Ammo(ring);
			if (ring)
				ring.SetFireWeaponWanted(true);
			SetCam(Vector(-8, 3.5, -2), Vector(0, 2, 6));
		}
		if (m_fTime >= 7.3 && Once("shot_fire"))
			Shot("mk19_firing");
		if (m_fTime >= 8 && Once("shot_fire2"))
			Shot("mk19_firing2");
		if (m_fTime >= 9 && Once("fire_off"))
		{
			if (ring)
				ring.SetFireWeaponWanted(false);
			int after = Ammo(ring);
			Log(string.Format("Mk19 ammo %1 -> %2", m_iAmmoRing, after));
			Check(after >= 0 && after < m_iAmmoRing, "Mk19 ammo used");
			LogRingGunner("before turn");
			if (ring)
				ring.SetAimingAngles(1.2, 0.35);	// turned AND elevated: D11, the ammo box must follow the gun
		}
		if (m_fTime >= 11 && Once("turned"))
		{
			LogRingGunner("after turn");
			SetCam(Vector(-2.4, 3.3, 2.6), Vector(0, 2.5, 0.7));	// front-left, above the ring: gun + box visible (D11)
		}
		if (m_fTime >= 11.8 && Once("shot_turned"))
			Shot("ring_turned");

		if (m_fTime >= 12.5 && Once("possess") && seat >= 0)
			Possess(m_aSeats[seat].GetOccupant());
		if (m_fTime >= 14.5 && Once("shot_hip"))
		{
			Shot("mk19_gunner_view");
			if (ring)
				LogAdsCamera(ring);
		}
		if (m_fTime >= 15 && Once("ads_on") && ring)
		{
			ring.SetWeaponADSInput(true);
			ring.SetWeaponADS(true);
		}
		if (m_fTime >= 15.5 && m_fTime < 16.5 && ring)
			ring.SetWeaponADSInput(true);
		if (m_fTime >= 16.5 && Once("shot_ads"))
		{
			Shot("mk19_ads");
			if (ring)
				LogAdsCamera(ring);
		}

		// reference: the M249 on the pintle (its ADS works for the user) - same possess + ADS method
		if (m_fTime >= 17 && Once("ads_off"))
		{
			if (ring)
			{
				ring.SetWeaponADSInput(false);
				ring.SetWeaponADS(false);
			}
			SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
			IEntity pintleEnt = slots.GetSlotByName("PintleTurret").GetAttachedEntity();
			foreach (BaseCompartmentSlot s : m_aSeats)
			{
				if (s.GetOwner() == pintleEnt)
					Possess(s.GetOccupant());
			}
		}
		TurretControllerComponent pintle = TurretCtrl("PintleTurret");
		if (m_fTime >= 19 && Once("pintle_ads_on") && pintle)
		{
			pintle.SetWeaponADSInput(true);
			pintle.SetWeaponADS(true);
		}
		if (m_fTime >= 19.5 && m_fTime < 20.5 && pintle)
			pintle.SetWeaponADSInput(true);
		if (m_fTime >= 20.5 && Once("shot_pintle_ads"))
		{
			Shot("m249_ads_reference");
			if (pintle)
				Log("M249 ADS " + pintle.IsWeaponADS());
		}
		if (m_fTime >= 21.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// paint mode: the green and black variants parked left of the tan one (vehicle space x -4 and -8)
	//------------------------------------------------------------------------------------------------
	protected void TickPaint()
	{
		if (!m_Vehicle)
			return;

		if (m_fTime >= 1 && Once("spawn_paints"))
		{
			array<ResourceName> paints = {"{38DCFB30DCD51F83}Prefabs/Vehicles/Wheeled/Jackal/Jackal_MK19_M249_Green.et", "{9F1944ED6CD99B18}Prefabs/Vehicles/Wheeled/Jackal/Jackal_MK19_M249_Black.et"};
			foreach (int i, ResourceName res : paints)
			{
				EntitySpawnParams params = new EntitySpawnParams();
				params.TransformMode = ETransformMode.WORLD;
				m_Vehicle.GetWorldTransform(params.Transform);
				params.Transform[3] = GroundAt(m_Vehicle.CoordToParent(Vector(-4 * (i + 1), 0, 0)));
				IEntity e = GetGame().SpawnEntityPrefab(Resource.Load(res), GetGame().GetWorld(), params);
				Check(e != null, "spawned " + res);
			}
		}
		if (m_fTime >= 3 && Once("c1"))
			SetCam(Vector(4, 3.2, 9), Vector(-4, 1.0, 0));
		if (m_fTime >= 4 && Once("s1"))
			Shot("paints_front");
		if (m_fTime >= 4.2 && Once("c2"))
			SetCam(Vector(-12, 3.0, -8), Vector(-4, 1.0, 0));
		if (m_fTime >= 5 && Once("s2"))
			Shot("paints_rear");
		if (m_fTime >= 5.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// compass mode
	//------------------------------------------------------------------------------------------------
	protected JMK_CompassComponent FindCompass()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("Compass");
		if (!info || !info.GetAttachedEntity())
			return null;

		return JMK_CompassComponent.Cast(info.GetAttachedEntity().FindComponent(JMK_CompassComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected void TickCompass()
	{
		if (!m_Vehicle)
			return;

		JMK_CompassComponent compass = FindCompass();
		vector c = Vector(0.004, 1.89, 2.209);
		if (m_fTime >= 2 && Once("found"))
		{
			Check(compass != null, "dash compass present");
			SetCam(c + Vector(0.12, 0.05, -0.32), c);
		}
		if (m_fTime >= 2.8 && Once("real"))
		{
			if (compass)
				Log(string.Format("compass shows heading %1", compass.GetShownHeading()));
			Shot("compass_real_heading");
			if (compass)
				compass.SetDebugHeading(0);
		}
		if (m_fTime >= 3.4 && Once("h0"))
		{
			Shot("compass_000_N");
			if (compass)
				compass.SetDebugHeading(90);
		}
		if (m_fTime >= 4.0 && Once("h90"))
		{
			Shot("compass_090_E");
			if (compass)
				compass.SetDebugHeading(-1);
			SetCam(Vector(0.29, 1.92, 1.5), c);
		}
		if (m_fTime >= 4.8 && Once("driver"))
			Shot("compass_from_driver_seat");
		if (m_fTime >= 5.3 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// getin mode: markers on all action contexts
	//------------------------------------------------------------------------------------------------
	protected ref array<ref Shape> m_aMarkers = {};
	protected ref array<int> m_aMarkerColours = {0xFFFF2020, 0xFF20FF20, 0xFF2060FF, 0xFFFFFF20, 0xFFFF20FF, 0xFF20FFFF, 0xFFFFFFFF, 0xFFFF9020};
	protected ref array<string> m_aMarkerNames = {"red", "green", "blue", "yellow", "magenta", "cyan", "white", "orange"};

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
			int i = m_aMarkers.Count() % 8;
			vector pos = ctx.GetOrigin();
			m_aMarkers.Insert(Shape.CreateSphere(m_aMarkerColours[i], ShapeFlags.VISIBLE | ShapeFlags.NOOUTLINE | ShapeFlags.NOZBUFFER, pos, 0.06));
			Log(string.Format("marker %1 %2: %3 context '%4' at %5 (vehicle space), radius %6, %7 actions", m_aMarkers.Count(), m_aMarkerNames[i], tag, ctx.GetContextName(), m_Vehicle.CoordToLocal(pos), ctx.GetRadius(), ctx.GetActionsCount()));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TickGetIn()
	{
		if (!m_Vehicle)
			return;

		if (m_fTime >= 2 && Once("markers"))
		{
			SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
			MarkContexts(m_Vehicle, "vehicle");
			MarkContexts(slots.GetSlotByName("PintleTurret").GetAttachedEntity(), "pintle(M249)");
			MarkContexts(slots.GetSlotByName("RingTurret").GetAttachedEntity(), "ring(Mk19)");
		}

		if (m_fTime >= 2.2 && Once("c1"))
			SetCam(Vector(-5.5, 2.4, 0.3), Vector(0, 1.3, 0.3));
		if (m_fTime >= 3 && Once("s1"))
			Shot("markers_left");
		if (m_fTime >= 3.2 && Once("c2"))
			SetCam(Vector(-3.2, 2.6, 4.2), Vector(-0.3, 1.4, 1.2));
		if (m_fTime >= 4 && Once("s2"))
			Shot("markers_front_left");
		if (m_fTime >= 4.2 && Once("c3"))
			SetCam(Vector(5.5, 2.4, 0.3), Vector(0, 1.3, 0.3));
		if (m_fTime >= 5 && Once("s3"))
			Shot("markers_right");
		if (m_fTime >= 5.2 && Once("c4"))
			SetCam(Vector(0.01, 7.5, 0.3), Vector(0, 0, 0.3));
		if (m_fTime >= 6 && Once("s4"))
			Shot("markers_top");
		if (m_fTime >= 6.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// pintle mode: mount close-ups (vehicle space; pintle plate at (-0.54, 1.66, 2.34), gun pivot 0.18 above it)
	//------------------------------------------------------------------------------------------------
	protected void PintleShots(string tag, float t0)
	{
		vector p = Vector(-0.54, 1.85, 2.2);
		if (m_fTime >= t0 && Once(tag + "c1"))
			SetCam(p + Vector(-1.3, 0.15, 0.1), p);
		if (m_fTime >= t0 + 0.8 && Once(tag + "s1"))
			Shot(tag + "_left");
		if (m_fTime >= t0 + 1 && Once(tag + "c2"))
			SetCam(p + Vector(-0.7, 0.35, 1.2), p);
		if (m_fTime >= t0 + 1.8 && Once(tag + "s2"))
			Shot(tag + "_front_left");
		if (m_fTime >= t0 + 2 && Once(tag + "c3"))
			SetCam(p + Vector(0.6, 0.45, -0.9), p);
		if (m_fTime >= t0 + 2.8 && Once(tag + "s3"))
			Shot(tag + "_rear_right");
		if (m_fTime >= t0 + 3 && Once(tag + "c4"))
			SetCam(p + Vector(-0.9, 0.05, 0.6), p + Vector(0, -0.1, 0));
		if (m_fTime >= t0 + 3.8 && Once(tag + "s4"))
			Shot(tag + "_low_left");
	}

	//------------------------------------------------------------------------------------------------
	protected void TickPintle()
	{
		if (!m_Vehicle)
			return;

		PintleShots("empty", 2);
		if (m_fTime >= 6.2 && Once("seat_gunner"))
		{
			CollectSeats();
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			m_Vehicle.GetWorldTransform(params.Transform);
			params.Transform[3] = GroundAt(m_Vehicle.CoordToParent(Vector(-3, 0, 2)));
			IEntity c = GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params);
			SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
			IEntity pintle = slots.GetSlotByName("PintleTurret").GetAttachedEntity();
			foreach (BaseCompartmentSlot s : m_aSeats)
			{
				if (s.GetOwner() == pintle)
					ChimeraCharacter.Cast(c).GetCompartmentAccessComponent().GetInVehicle(pintle, s, true, -1, ECloseDoorAfterActions.INVALID, false);
			}
		}
		PintleShots("gunner", 9);
		if (m_fTime >= 13.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Ring gunner and ring bone heading in vehicle space: the gunner must turn with v_turret_01.
	protected void LogRingGunner(string tag)
	{
		int seat = RingSeat();
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("RingTurret");
		if (seat < 0 || !m_aSeats[seat].GetOccupant() || !info || !info.GetAttachedEntity())
			return;

		IEntity gunner = m_aSeats[seat].GetOccupant();
		IEntity turret = info.GetAttachedEntity();
		vector g[4];
		gunner.GetWorldTransform(g);
		vector ringDir = "0 0 1";
		Animation anim = turret.GetAnimation();
		if (anim)
		{
			vector b[4];
			anim.GetBoneMatrix(anim.GetBoneIndex("v_turret_01"), b);
			ringDir = turret.VectorToParent(b[2]);   // turret parent = the vehicle (slot child)
		}

		Log(string.Format("ring gunner %1: pos %2 facing %3, ring facing %4", tag, m_Vehicle.CoordToLocal(g[3]), m_Vehicle.VectorToLocal(g[2]), ringDir));
	}

	//------------------------------------------------------------------------------------------------
	//! Logs the trunk contents (pre-filled MultiSlots: ammo boxes, wrenches, dressings).
	protected void DumpTrunk()
	{
		SCR_UniversalInventoryStorageComponent trunk = SCR_UniversalInventoryStorageComponent.Cast(m_Vehicle.FindComponent(SCR_UniversalInventoryStorageComponent));
		if (!trunk)
		{
			Check(false, "trunk storage exists");
			return;
		}

		array<IEntity> items = {};
		trunk.GetAll(items);
		map<string, int> counts = new map<string, int>();
		foreach (IEntity item : items)
		{
			string n = item.GetPrefabData().GetPrefabName();
			counts.Set(n, counts.Get(n) + 1);
		}

		foreach (string n, int c : counts)
			Log(string.Format("trunk %1 x %2", c, n));

		Check(items.Count() >= 30, string.Format("trunk pre-filled (%1 items)", items.Count()));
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
		ParkCursorAfterCameraMove();		// once per camera move, so the hover card is gone by the shot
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
	//! Logs the entity, its transform relative to its parent and all its bones (model space), then recurses
	//! into child entities (turrets, weapons, wheels, slot parts).
	protected void DumpEntity(IEntity e, int depth)
	{
		string name = "?";
		if (e.GetPrefabData())
			name = e.GetPrefabData().GetPrefabName();

		vector lt[4];
		e.GetLocalTransform(lt);
		Log(string.Format("ENT d=%1 %2 local pos %3 fwd %4", depth, name, lt[3], lt[2]));

		Animation anim = e.GetAnimation();
		if (anim)
		{
			array<string> bones = {};
			anim.GetBoneNames(bones);
			foreach (string b : bones)
			{
				vector m[4];
				anim.GetBoneMatrix(anim.GetBoneIndex(b), m);
				Log(string.Format("BONE d=%1 %2 pos %3 fwd %4 up %5", depth, b, m[3], m[2], m[1]));
			}
		}

		IEntity child = e.GetChildren();
		while (child)
		{
			DumpEntity(child, depth + 1);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		Log(string.Format("TEST COMPLETE mode=%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("jmktestkeep"))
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
		if (System.IsCLIParam("jmktest") && !System.IsConsoleApp())
			JMK_AutoTest.Start();
	}
}
