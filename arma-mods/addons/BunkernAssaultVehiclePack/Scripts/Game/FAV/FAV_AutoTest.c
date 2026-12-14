//! Automated in-game test of the FAV (development aid; runs only with -favtest, stays in published builds).
//! Runs only when the game is started with -favtest[=mode]. Modes:
//!   spawn       (default) FAV with a full crew (driver, passenger, raised rear gunner seat): exterior Game
//!               Master camera shots, trunk contents, scripted drive (wheels must spin), first-person views
//!   manual  both FAVs on the runway, the user plays a rifleman next to them; the game stays open
//!   probe   spawn vanilla reference vehicles/weapons and log every bone of them and their slot children
//!           (positions used to place the FAV's seats, turret pivots and hand points)
//! Logs "[FAV]" lines with PASS/FAIL verdicts, ends with "TEST COMPLETE ... failures=N" and closes the
//! game unless -favtestkeep is given. Screenshots go to <profile>\profile\FAV_<n>_<tag>.bmp.
class FAV_AutoTest
{
	protected static ref FAV_AutoTest s_Instance;

	protected string m_sMode;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};
	protected ref array<IEntity> m_aProbes = {};
	protected float m_fYaw;		//!< heading offset from the start camera
	protected vector m_vOffset;	//!< world offset from the start camera to a dry, flat test area

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("favtest", mode);
		s_Instance = new FAV_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[FAV] scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Begin, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[FAV] t=%1 %2", m_fTime.ToString(5, 1), msg);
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
		string path = string.Format("$profile:FAV_%1_%2", m_iShot, tag);
		JMK_AutoTest.ParkCursor();		// GM hover card off the shot (once, not on a loop)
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

		float c = Math.Cos(m_fYaw * Math.DEG2RAD);
		float sn = Math.Sin(m_fYaw * Math.DEG2RAD);
		fwd = Vector(fwd[0] * c - fwd[2] * sn, 0, fwd[0] * sn + fwd[2] * c);

		Math3D.DirectionAndUpMatrix(fwd, vector.Up, mat);
		vector pos = cam[3] + m_vOffset + fwd * dist + mat[0] * side;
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

		if (m_sMode == "" || m_sMode == "spawn" || m_sMode == "details" || m_sMode == "mk19aim" || m_sMode == "mk19can" || m_sMode == "seats" || m_sMode == "g13")
		{
			if (m_sMode == "")
				m_sMode = "spawn";
			BeginSpawn();
			return;
		}

		if (m_sMode == "probe")
		{
			// vanilla Humvee with ring M2, UAZ with pintle PKM, the MK19 mod's Humvee, a loose M249
			m_aProbes.Insert(SpawnAt("{3EA6F47D95867114}Prefabs/Vehicles/Wheeled/M998/M1025_armed_M2HB.et", 30, -12));
			m_aProbes.Insert(SpawnAt("{0B4DEA8078B78A9B}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469_PKM.et", 30, 0));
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

		if (m_sMode == "details")
		{
			TickDetails();
			return;
		}

		if (m_sMode == "mk19aim")
		{
			TickMk19Aim();
			return;
		}

		if (m_sMode == "mk19can")
		{
			TickMk19Can();
			return;
		}

		if (m_sMode == "seats")
		{
			TickSeats();
			return;
		}

		if (m_sMode == "g13")
		{
			TickG13();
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
	static const ResourceName FAV_BASE = "{C26FF312BD8E8DD9}Prefabs/Vehicles/Wheeled/ChenowthFAV/ChenowthFAV_base.et";
	static const ResourceName FAV_TAN = "{F05CB6C782DBBF6E}Prefabs/Vehicles/Wheeled/ChenowthFAV/ChenowthFAV_Tan.et";
	protected IEntity m_Tan;
	protected CameraBase m_ScriptCam;		// views while the player sits in a seat (the GM camera is gone then)
	static const ResourceName REF_M151 = "{F649585ABB3706C4}Prefabs/Vehicles/Wheeled/M151A2/M151A2.et";
	static const ResourceName REF_S105 = "{5555DCAFADB8CE2A}Prefabs/Vehicles/Wheeled/S105/S105_rally.et";
	protected IEntity m_Ref;		//!< vanilla M151A2 driven with the same scripted inputs (A/B for handling)
	protected IEntity m_RefRally;	//!< vanilla S105 rally (the user's baseline is the WCS rally S105 "Rally Rebel")
	protected ref array<vector> m_aRunwayMarks = {};
	protected ref map<IEntity, int> m_mGear = new map<IEntity, int>();
	protected float m_fTopFav;
	protected float m_fTopRally;
	protected float m_fTopM151;
	protected float m_fT100Fav = -1;
	protected ref map<IEntity, float> m_mBrakeV0 = new map<IEntity, float>();
	protected ref map<IEntity, float> m_mTurnMax = new map<IEntity, float>();
	static const ResourceName CREW = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";

	protected IEntity m_Vehicle;
	protected ResourceName m_Prefab = FAV_BASE;
	protected ref array<IEntity> m_aCrew = {};
	protected ref array<BaseCompartmentSlot> m_aSeats = {};
	protected ref array<string> m_aSeatNames = {};
	protected int m_iBoardTries;
	protected int m_iAmmoPintle;
	protected int m_iAmmoMk19;

	//------------------------------------------------------------------------------------------------
	protected void BeginSpawn()
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		// the start camera can be over the sea or face a rocky slope: search rings around it (up to 1.5 km) for a
		// dry, clear and fairly flat area: 21 samples (10-40 m ahead, +-3 m across, no trees/bushes/rocks) within 2.5 m height, all above sea level
		BaseWorld world = GetGame().GetWorld();
		array<float> probeDist = {10, 15, 20, 25, 30, 35, 40};
		bool found;
		bool runway;
		vector rwStart, rwDir;
		if (FindRunway(world, rwStart, rwDir))
		{
			runway = true;
			found = true;
		}
		for (int r = 0; r <= 1500 && !found; r += 60)
		{
			int steps = Math.Max(1, Math.Min(24, r / 15));
			for (int k = 0; k < steps && !found; k++)
			{
				float ang = Math.PI2 * k / steps;
				m_vOffset = Vector(Math.Cos(ang) * r, 0, Math.Sin(ang) * r);
				bool dry = true;
				float lo = 1e9;
				float hi = -1e9;
				foreach (float d : probeDist)
				{
					for (int sd = -3; sd <= 3; sd += 3)
					{
						GroundFrame(d, sd, params.Transform);
						float y = world.GetSurfaceY(params.Transform[3][0], params.Transform[3][2]);
						if (y < world.GetOceanBaseHeight() + 0.5)
							dry = false;
						// GroundFrame traces down through entities too: a hit well above the terrain is a tree, bush or rock
						if (params.Transform[3][1] - 0.3 - y > 0.4)
							dry = false;
						lo = Math.Min(lo, y);
						hi = Math.Max(hi, y);
					}
				}
				found = dry && hi - lo < 2.5;
			}
		}
		Check(found, string.Format("dry flat test area found (runway %1, offset %2)", runway, m_vOffset));
		if (runway)
		{
			Math3D.DirectionAndUpMatrix(rwDir, vector.Up, params.Transform);
			params.Transform[3] = GroundAt(rwStart);
		}
		else
		{
			GroundFrame(25, 0, params.Transform);
		}
		vector frame[4];
		for (int fi = 0; fi < 4; fi++)
			frame[fi] = params.Transform[fi];
		m_Vehicle = GetGame().SpawnEntityPrefab(Resource.Load(m_Prefab), GetGame().GetWorld(), params);
		Check(m_Vehicle != null, "FAV spawned");
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		m_Tan = SpawnBeside(FAV_TAN, frame, 9);		// desert tan scheme next to it (parked)
		m_RefRally = SpawnBeside(REF_S105, frame, -9);	// race references, same start line
		m_Ref = SpawnBeside(REF_M151, frame, -18);
		if (m_sMode == "seats")
		{
			m_Uaz = SpawnBeside(REF_UAZ_PKM, frame, -27);		// vanilla reference: pintle gunner -> driver switch
			GroundFrame(25, 9, params.Transform);
			m_UazGunner = GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params);
		}
		DumpSlots(m_Vehicle);
		CollectSeats();
		Check(m_aSeats.Count() == 3, string.Format("3 crew positions (found %1)", m_aSeats.Count()));
		for (int i = 0; i < m_aSeats.Count(); i++)
		{
			GroundFrame(25, 5 + i, params.Transform);
			m_aCrew.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params));
		}

		GetGame().GetCallqueue().CallLater(Board, 1500);
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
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
			if (!ch || i >= m_aSeats.Count() || (m_sMode == "seats" && i == 0))
				continue;

			if (m_aSeats[i].GetOccupant() == ch)
			{
				seated++;
				continue;
			}

			ch.GetCompartmentAccessComponent().GetInVehicle(m_aSeats[i].GetOwner(), m_aSeats[i], true, -1, ECloseDoorAfterActions.INVALID, false);
		}

		if (m_sMode == "seats")
		{
			seated++;		// the empty driver seat
			BaseCompartmentSlot uazTurret = UazTurretSeat();
			if (uazTurret && m_UazGunner && uazTurret.GetOccupant() != m_UazGunner)
				ChimeraCharacter.Cast(m_UazGunner).GetCompartmentAccessComponent().GetInVehicle(uazTurret.GetOwner(), uazTurret, true, -1, ECloseDoorAfterActions.INVALID, false);
		}

		if (seated < m_aSeats.Count() && m_iBoardTries < 12)
		{
			m_iBoardTries++;
			GetGame().GetCallqueue().CallLater(Board, 500);
			return;
		}

		foreach (int i, BaseCompartmentSlot s : m_aSeats)
		{
			if (m_sMode == "seats" && i == 0)
				Check(s.GetOccupant() == null, "driver seat left empty");
			else
				Check(s.GetOccupant() != null, "crew in " + m_aSeatNames[i]);
		}
	}

	//------------------------------------------------------------------------------------------------
	// seats mode (E13, user DEV 2026-10-14: "there is no interact point for switching seat to driver when you're
	// already in"): driver seat empty, player possessed in the M249 seat, then the Mk19 seat, then (reference) the
	// vanilla UAZ PKM gunner seat; logs the driver's switch-seat action (shown / can perform), the seat contexts
	// (distance, angle from the view, line of sight) and what the interaction handler collects
	//------------------------------------------------------------------------------------------------
	static const ResourceName REF_UAZ_PKM = "{0B4DEA8078B78A9B}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469_PKM.et";
	protected IEntity m_Uaz;
	protected IEntity m_UazGunner;

	//------------------------------------------------------------------------------------------------
	protected BaseCompartmentSlot UazTurretSeat()
	{
		if (!m_Uaz)
			return null;

		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Uaz.FindComponent(SlotManagerComponent));
		if (!slots)
			return null;

		array<EntitySlotInfo> infos = {};
		slots.GetSlotInfos(infos);
		foreach (EntitySlotInfo info : infos)
		{
			IEntity e = info.GetAttachedEntity();
			if (!e || !e.FindComponent(TurretControllerComponent))
				continue;

			SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(e.FindComponent(SCR_BaseCompartmentManagerComponent));
			if (!mgr)
				continue;

			array<BaseCompartmentSlot> comps = {};
			mgr.GetCompartments(comps);
			if (!comps.IsEmpty())
				return comps[0];
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseCompartmentSlot SeatOnSlot(string slotName)
	{
		TurretControllerComponent tc = TurretCtrl(slotName);
		if (!tc)
			return null;

		foreach (BaseCompartmentSlot s : m_aSeats)
		{
			if (s.GetOwner() == tc.GetOwner())
				return s;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void ProbeSwitchSeat(IEntity root, string tag)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!ch || !root)
		{
			Check(false, tag + ": player and vehicle present");
			return;
		}

		vector cam[4];
		GetGame().GetCameraManager().CurrentCamera().GetWorldTransform(cam);
		Log(string.Format("%1: player in vehicle %2, camera at %3 (vehicle space), looking %4", tag, ch.IsInVehicle(), root.CoordToLocal(cam[3]), root.VectorToLocal(cam[2])));

		array<IEntity> owners = {root};
		SlotManagerComponent slots = SlotManagerComponent.Cast(root.FindComponent(SlotManagerComponent));
		if (slots)
		{
			array<EntitySlotInfo> infos = {};
			slots.GetSlotInfos(infos);
			foreach (EntitySlotInfo info : infos)
			{
				IEntity e = info.GetAttachedEntity();
				if (e && e.FindComponent(BaseActionsManagerComponent))
					owners.Insert(e);
			}
		}

		bool driverShown;
		foreach (IEntity owner : owners)
		{
			BaseActionsManagerComponent am = BaseActionsManagerComponent.Cast(owner.FindComponent(BaseActionsManagerComponent));
			if (!am)
				continue;

			array<BaseUserAction> actions = {};
			am.GetActionsList(actions);
			foreach (BaseUserAction a : actions)
			{
				SCR_SwitchSeatAction sw = SCR_SwitchSeatAction.Cast(a);
				if (!sw)
					continue;

				BaseCompartmentSlot cs = sw.GetCompartmentSlot();
				string seat = "?";
				bool occupied;
				if (cs)
				{
					seat = cs.Type().ToString();
					occupied = cs.GetOccupant() != null;
				}
				bool shown = sw.CanBeShownScript(ch);
				bool perform = sw.CanBePerformedScript(ch);
				Log(string.Format("%1: switch-seat action to %2 on %3 (occupied %4): CanBeShown %5, CanBePerformed %6", tag, seat, owner.GetPrefabData().GetPrefabName(), occupied, shown, perform));
				if (PilotCompartmentSlot.Cast(cs) && shown && perform)
					driverShown = true;
			}

			array<UserActionContext> contexts = {};
			am.GetContextList(contexts);
			foreach (UserActionContext ctx : contexts)
			{
				string n = ctx.GetContextName();
				if (n != "driver" && n != "pintle_gunner" && n != "gunner" && n != "codriver" && n != "cargo" && !n.StartsWith("door"))
					continue;

				vector pos = ctx.GetOrigin();
				vector d = pos - cam[3];
				float dist = d.Length();
				float ang = Math.Acos(Math.Clamp(vector.Dot(d.Normalized(), cam[2]), -1, 1)) * Math.RAD2DEG;
				TraceParam tp = new TraceParam();
				tp.Start = cam[3];
				tp.End = pos;
				tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
				tp.Exclude = ch;
				float frac = GetGame().GetWorld().TraceMove(tp, null);
				string hit = "clear";
				if (frac < 1 && tp.TraceEnt)
					hit = string.Format("BLOCKED at %1 by an entity (%2)", frac, tp.TraceEnt.ClassName());
				else if (frac < 1)
					hit = string.Format("BLOCKED at %1 (terrain)", frac);
				Log(string.Format("%1: context '%2' at %3, radius %4, %5 actions, line-of-sight check %6, distance %7, %8 deg off the view, line %9",
					tag, n, root.CoordToLocal(pos), ctx.GetRadius(), ctx.GetActionsCount(), ctx.ShouldCheckLineOfSight(), dist, ang, hit));
			}
		}

		SCR_InteractionHandlerComponent ih = SCR_InteractionHandlerComponent.Cast(GetGame().GetPlayerController().FindComponent(SCR_InteractionHandlerComponent));
		if (ih)
		{
			array<UserActionContext> lists = {};
			ih.GetNearbyAvailableContextList(lists);
			string avail;
			foreach (UserActionContext c : lists)
				avail += c.GetContextName() + " ";
			lists.Clear();
			ih.GetNearbyShowableContextList(lists);
			string showable;
			foreach (UserActionContext c2 : lists)
				showable += c2.GetContextName() + " ";
			string current = "none";
			if (ih.GetCurrentContext())
				current = ih.GetCurrentContext().GetContextName();
			Log(string.Format("%1: handler nearby available [%2], showable [%3], current %4", tag, avail, showable, current));
		}

		Log(string.Format("%1: switch to the driver allowed by the action itself: %2", tag, driverShown));
	}

	//------------------------------------------------------------------------------------------------
	//! -favtest=g13: close-ups for DEV round 3 (FIXLIST G1/G3/G5/G6) on the crewed black FAV: Mk19 green post + plate at
	//! rest / -25 / +35 deg (G1), the side-pack bars (G3), the engine from the user's rear angle and from above (G5),
	//! front lamps with presence + high beams on (G6)
	protected void TickG13()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		TurretControllerComponent mk19 = TurretCtrl("Mk19Turret");
		if (m_fTime >= 5 && Once("c_post"))
			SetCam(Vector(1.15, 1.62, 0.3), Vector(0, 1.52, 0.02));		// right side: the ammo can is on the left
		if (m_fTime >= 6 && Once("s_post"))
			Shot("g1_post_side_idle");
		if (m_fTime >= 6.2 && Once("a_down") && mk19)
			mk19.SetAimingAngles(0, -25 * Math.DEG2RAD);
		if (m_fTime >= 8 && Once("s_down"))
			Shot("g1_post_side_down25");
		if (m_fTime >= 8.2 && Once("a_up") && mk19)
			mk19.SetAimingAngles(0, 35 * Math.DEG2RAD);
		if (m_fTime >= 10 && Once("s_up"))
			Shot("g1_post_side_up35");
		if (m_fTime >= 10.2 && Once("c_front"))
		{
			if (mk19)
				mk19.SetAimingAngles(0, 0);
			SetCamWorld(m_Tan.CoordToParent(Vector(0.95, 1.36, 0.4)), m_Tan.CoordToParent(Vector(0, 1.5, 0.02)));	// empty tan FAV, low right
		}
		if (m_fTime >= 11.5 && Once("s_front"))
			Shot("g1_tan_post_right_low");
		if (m_fTime >= 11.7 && Once("c_bl"))
			SetCamWorld(m_Tan.CoordToParent(Vector(0.35, 2.35, 0.6)), m_Tan.CoordToParent(Vector(0, 1.45, 0.0)));	// tan, plate from above
		if (m_fTime >= 12.7 && Once("s_bl"))
			Shot("g1_tan_plate_above");
		if (m_fTime >= 12.9 && Once("c_br"))
			SetCamWorld(m_Tan.CoordToParent(Vector(-1.45, 1.55, -0.75)), m_Tan.CoordToParent(Vector(-0.55, 1.45, -1.45)));	// tan, left pack bars
		if (m_fTime >= 13.9 && Once("s_br"))
			Shot("g3_tan_bars_left");
		if (m_fTime >= 14.1 && Once("c_er"))
			SetCamWorld(m_Tan.CoordToParent(Vector(1.45, 1.55, -0.75)), m_Tan.CoordToParent(Vector(0.55, 1.45, -1.45)));	// tan, right pack bars
		if (m_fTime >= 15.1 && Once("s_er"))
			Shot("g3_tan_bars_right");
		if (m_fTime >= 15.3 && Once("c_et"))
			SetCamWorld(m_Tan.CoordToParent(Vector(0, 1.05, -3.2)), m_Tan.CoordToParent(Vector(0, 0.72, -1.6)));	// tan, engine from the rear
		if (m_fTime >= 16.3 && Once("s_et"))
			Shot("g5_tan_engine_rear");
		if (m_fTime >= 16.5 && Once("lights"))
		{
			BaseLightManagerComponent lm = BaseLightManagerComponent.Cast(m_Vehicle.FindComponent(BaseLightManagerComponent));
			Check(lm != null, "light manager");
			if (lm)
			{
				lm.SetLightsState(ELightType.Presence, true);
				lm.SetLightsState(ELightType.HiBeam, true);
				array<BaseLightSlot> slots = {};
				Log(string.Format("G6 light slots %1, presence %2, hi beams %3", lm.GetLights(slots), lm.GetLightsState(ELightType.Presence), lm.GetLightsState(ELightType.HiBeam)));
			}
			SetCam(Vector(0.4, 1.0, 4.6), Vector(0, 0.85, 1.9));
		}
		if (m_fTime >= 18 && Once("s_hb"))
			Shot("g6_hibeams_front");
		// G5c: the V8's capped exhaust cones + 45 deg tail pipes (they open forward under the top-gunner seat)
		if (m_fTime >= 18.2 && Once("c_ex"))
			SetCamWorld(m_Tan.CoordToParent(Vector(0.95, 0.42, -0.95)), m_Tan.CoordToParent(Vector(0.15, 0.47, -1.32)));
		if (m_fTime >= 19.2 && Once("s_ex"))
			Shot("g5_tan_exhaust_right_low");
		if (m_fTime >= 19.4 && Once("c_ex2"))
			SetCamWorld(m_Tan.CoordToParent(Vector(-0.95, 0.42, -0.95)), m_Tan.CoordToParent(Vector(-0.15, 0.47, -1.32)));
		if (m_fTime >= 20.4 && Once("s_ex2"))
			Shot("g5_tan_exhaust_left_low");
		if (m_fTime >= 20.9 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void TickSeats()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		BaseCompartmentSlot m249 = SeatOnSlot("PintleTurret");
		BaseCompartmentSlot mk19 = SeatOnSlot("Mk19Turret");
		if (m_fTime >= 7 && Once("p_m249") && m249)
			Possess(m249.GetOccupant());
		if (m_fTime >= 9.5 && Once("probe_m249"))
		{
			ProbeSwitchSeat(m_Vehicle, "M249 seat");
			Shot("seats_m249_view");
		}
		if (m_fTime >= 10 && Once("p_mk19") && mk19)
			Possess(mk19.GetOccupant());
		if (m_fTime >= 12.5 && Once("probe_mk19"))
		{
			ProbeSwitchSeat(m_Vehicle, "Mk19 seat");
			Shot("seats_mk19_view");
		}
		if (m_fTime >= 13 && Once("p_uaz"))
		{
			BaseCompartmentSlot uaz = UazTurretSeat();
			Check(uaz && uaz.GetOccupant() == m_UazGunner, "UAZ PKM gunner seated");
			if (uaz)
				Possess(uaz.GetOccupant());
		}
		if (m_fTime >= 15.5 && Once("probe_uaz"))
		{
			ProbeSwitchSeat(m_Uaz, "UAZ PKM seat (vanilla)");
			Shot("seats_uaz_view");
		}
		if (m_fTime >= 16.5 && Once("end"))
			EndTest();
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

		if (m_fTime >= 5 && Once("crew_bones"))
			LogCrewBones();

		// exterior views (Game Master camera, vehicle space: x right, y up, z forward)
		if (m_fTime >= 6 && Once("cam1"))
			SetCam(Vector(-4.5, 2.4, 5.0), Vector(0, 1.0, 0));
		if (m_fTime >= 7 && Once("shot1"))
			Shot("front_left");
		if (m_fTime >= 7.5 && Once("cam2"))
			SetCam(Vector(-7, 1.4, -0.1), Vector(0, 1.0, -0.1));
		if (m_fTime >= 8.5 && Once("shot2"))
			Shot("left");
		if (m_fTime >= 9 && Once("cam3"))
			SetCam(Vector(4.5, 2.6, -5.0), Vector(0, 1.0, -0.5));
		if (m_fTime >= 10 && Once("shot3"))
			Shot("rear_right");
		if (m_fTime >= 10.5 && Once("cam4"))
			SetCam(Vector(-2.2, 2.3, 2.2), Vector(0, 0.8, -0.4));
		if (m_fTime >= 11.5 && Once("shot4"))
			Shot("seats_close");
		if (m_fTime >= 12 && Once("cam5"))
			SetCam(Vector(-3.0, 1.9, -0.7), Vector(0, 1.55, -0.7));
		if (m_fTime >= 13 && Once("shot5"))
			Shot("gunner_side");
		if (m_fTime >= 13.5 && Once("cam6"))
			SetCam(Vector(2.8, 1.8, 1.2), Vector(-0.3, 0.9, -0.2));
		if (m_fTime >= 14.5 && Once("shot6"))
			Shot("driver_side");

		if (m_fTime >= 14.7 && m_Tan && Once("cam_tan"))
			SetCamWorld(m_Tan.CoordToParent(Vector(-4.5, 2.4, 5.0)), m_Tan.CoordToParent(Vector(0, 1.0, 0)));
		if (m_fTime >= 15.5 && m_Tan && Once("shot_tan"))
			Shot("tan_variant");
		if (m_fTime >= 15 && Once("trunk"))
			DumpTrunk();

		// M249 pintle: the gunner fires for 1.5 s, the belt must go down
		if (m_fTime >= 15.6 && Once("fire_on"))
		{
			m_iAmmoPintle = Ammo(TurretCtrl("PintleTurret"));
			Log(string.Format("M249 ammo before: %1", m_iAmmoPintle));
			SetCam(Vector(4.5, 2.2, 3.5), Vector(0.4, 1.2, 0.3));
			if (TurretCtrl("PintleTurret"))
				TurretCtrl("PintleTurret").SetFireWeaponWanted(true);
		}
		if (m_fTime >= 16.5 && Once("shot_fire"))
			Shot("m249_firing");
		if (m_fTime >= 17.1 && Once("fire_off"))
		{
			if (TurretCtrl("PintleTurret"))
				TurretCtrl("PintleTurret").SetFireWeaponWanted(false);
		}
		if (m_fTime >= 17.8 && Once("ammo_after"))
		{
			int after = Ammo(TurretCtrl("PintleTurret"));
			Log(string.Format("M249 ammo after: %1", after));
			Check(after >= 0 && after < m_iAmmoPintle, "M249 fired");
		}

		// Mk19 (top gunner): fires for 0.9 s, the belt must go down
		if (m_fTime >= 18 && Once("mk19_on"))
		{
			m_iAmmoMk19 = Ammo(TurretCtrl("Mk19Turret"));
			Log(string.Format("Mk19 ammo before: %1", m_iAmmoMk19));
			SetCam(Vector(-4.5, 3.0, 2.5), Vector(0, 1.7, -0.4));
			if (TurretCtrl("Mk19Turret"))
				TurretCtrl("Mk19Turret").SetFireWeaponWanted(true);
		}
		if (m_fTime >= 18.5 && Once("shot_mk19"))
			Shot("mk19_firing");
		if (m_fTime >= 18.9 && Once("mk19_off"))
		{
			if (TurretCtrl("Mk19Turret"))
				TurretCtrl("Mk19Turret").SetFireWeaponWanted(false);
		}
		if (m_fTime >= 19.6 && Once("mk19_after"))
		{
			int mk19After = Ammo(TurretCtrl("Mk19Turret"));
			Log(string.Format("Mk19 ammo after: %1", mk19After));
			Check(mk19After >= 0 && mk19After < m_iAmmoMk19, "Mk19 fired");
		}

		// first-person views from the crew positions (before the race: the possessed gunner then rides along)
		if (m_fTime >= 19 && Once("pov_driver"))
			Possess(m_aSeats[0].GetOccupant());
		if (m_fTime >= 21 && Once("shot_driver"))
			Shot("pov_driver");
		for (int i = 1; i < m_aSeats.Count(); i++)
		{
			float t = 21 + i * 2.5;
			if (m_fTime >= t && Once("pov_" + i))
				Possess(m_aSeats[i].GetOccupant());
			if (m_fTime >= t + 0.8 && Once("shot_pov_" + i))
				Shot("pov_seat" + i);
			// turret seats: aim down the sights (black/odd ADS views were the Jackal's Mk19 problem)
			TurretControllerComponent seatTurret = TurretControllerComponent.Cast(m_aSeats[i].GetOwner().FindComponent(TurretControllerComponent));
			if (seatTurret && m_fTime >= t + 1 && m_fTime < t + 2.1)
			{
				seatTurret.SetWeaponADSInput(true);
				if (Once("ads_on_" + i))
					seatTurret.SetWeaponADS(true);
			}
			if (seatTurret && m_fTime >= t + 2 && Once("shot_ads_" + i))
				Shot("ads_seat" + i);
			if (seatTurret && m_fTime >= t + 2.2 && Once("ads_off_" + i))
			{
				seatTurret.SetWeaponADSInput(false);
				seatTurret.SetWeaponADS(false);
			}
		}
		if (m_fTime >= 30 && Once("third"))
		{
			IEntity gunner = m_aSeats[m_aSeats.Count() - 1].GetOccupant();
			if (gunner)
			{
				CameraHandlerComponent camHandler = CameraHandlerComponent.Cast(gunner.FindComponent(CameraHandlerComponent));
				if (camHandler)
					camHandler.SetThirdPerson(true);
			}
		}
		if (m_fTime >= 31.5 && Once("shot_third"))
			Shot("third_person_last_gunner");

		// race on the runway: FAV vs vanilla S105 rally vs M151A2, 25 s flat out with scripted upshifts
		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(m_Vehicle.FindComponent(VehicleWheeledSimulation));
		if (m_fTime >= 32.5 && Once("drive_on"))
		{
			array<IEntity> racers = {m_Vehicle, m_RefRally, m_Ref};
			foreach (IEntity r : racers)
			{
				if (!r)
					continue;
				CarControllerComponent rc = CarControllerComponent.Cast(r.FindComponent(CarControllerComponent));
				if (rc)
				{
					rc.ForceStartEngine();
					rc.SetPersistentHandBrake(false);
				}
			}
			// with a driver seated (AI on or off) the car controller holds the brakes against the scripted throttle
			// (test 14: FAV 16 km/h at 2100 rpm in 1st gear while the empty references raced) - race empty like them
			IEntity drv = m_aSeats[0].GetOccupant();
			if (drv)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(drv);
				Log("driver removed for the race");
			}
		}
		if (m_fTime >= 33.5 && m_fTime < 58.5 && sim)
		{
			float vFav = DriveFlatOut(m_Vehicle);
			float vRally = DriveFlatOut(m_RefRally);
			float vM151 = DriveFlatOut(m_Ref);
			m_fTopFav = Math.Max(m_fTopFav, vFav);
			m_fTopRally = Math.Max(m_fTopRally, vRally);
			m_fTopM151 = Math.Max(m_fTopM151, vM151);
			if (m_fT100Fav < 0 && vFav >= 100)
				m_fT100Fav = m_fTime - 33.5;
			if (Math.AbsFloat(m_fTime - Math.Round(m_fTime)) < 0.01)
				Log(string.Format("race t=%1 FAV %2 km/h (gear %3, %4 rpm) | S105 rally %5 | M151 %6", (m_fTime - 33.5).ToString(4, 0), vFav.ToString(5, 1), sim.GetGear(), sim.EngineGetRPM().ToString(4, 0), vRally.ToString(5, 1), vM151.ToString(5, 1)));
		}
		if (m_fTime >= 45 && Once("drive_shot"))
			Shot("racing");
		if (m_fTime >= 58.5 && Once("drive_check"))
		{
			Log(string.Format("top speed (25 s): FAV %1 km/h, S105 rally %2, M151 %3; FAV 0-100 km/h: %4 s", m_fTopFav.ToString(5, 1), m_fTopRally.ToString(5, 1), m_fTopM151.ToString(5, 1), m_fT100Fav.ToString(4, 1)));
			Check(m_fTopFav > 7, "FAV drives (speed > 7 km/h)");
			Check(m_fTopFav > m_fTopM151, "FAV faster than the M151A2");
			Check(m_fTopFav >= 0.95 * m_fTopRally, "FAV keeps up with the S105 rally (>= 95 % of its 25 s speed)");
			array<IEntity> racers2 = {m_Vehicle, m_RefRally, m_Ref};
			foreach (IEntity r2 : racers2)
			{
				if (!r2)
					continue;
				VehicleWheeledSimulation rs = VehicleWheeledSimulation.Cast(r2.FindComponent(VehicleWheeledSimulation));
				if (rs && r2.GetPhysics())
					m_mBrakeV0.Set(r2, r2.GetPhysics().GetVelocity().Length());
			}
		}

		// E10 (user DEV 2026-10-13: "a lot more grip when braking and turning"): full service brake from the race speed
		// (mean deceleration until stopped), then a full-lock turn at ~50 km/h (lateral acceleration = speed x yaw rate).
		// The FAV turns right, the S105 rally left (away from each other); the M151 only brakes.
		array<IEntity> cars = {m_Vehicle, m_RefRally, m_Ref};
		array<string> carNames = {"FAV", "S105 rally", "M151"};
		if (m_fTime >= 58.5 && m_fTime < 66)
		{
			foreach (int ci, IEntity car : cars)
			{
				if (!car || !car.GetPhysics() || !m_mBrakeV0.Contains(car))
					continue;
				VehicleWheeledSimulation bs = VehicleWheeledSimulation.Cast(car.FindComponent(VehicleWheeledSimulation));
				bs.SetThrottle(0);
				bs.SetBreak(1, false);
				float bv = car.GetPhysics().GetVelocity().Length();
				if (bv < 0.3 && Once("stopped" + ci))
				{
					float bt = m_fTime - 58.5;
					float v0 = m_mBrakeV0.Get(car);
					Log(string.Format("E10 braking: %1 from %2 km/h stopped in %3 s, mean deceleration %4 m/s2 (%5 g)", carNames[ci],
						(v0 * 3.6).ToString(5, 1), bt.ToString(4, 2), (v0 / bt).ToString(4, 2), (v0 / bt / 9.81).ToString(4, 2)));
				}
			}
		}
		if (m_fTime >= 66 && m_fTime < 76)
		{
			foreach (int ti, IEntity tcar : cars)
			{
				if (!tcar || !tcar.GetPhysics() || ti == 2)
					continue;
				VehicleWheeledSimulation ts = VehicleWheeledSimulation.Cast(tcar.FindComponent(VehicleWheeledSimulation));
				float tv = tcar.GetPhysics().GetVelocity().Length();
				CarControllerComponent tcc = CarControllerComponent.Cast(tcar.FindComponent(CarControllerComponent));
				if (tcc)
				{
					tcc.SetPersistentHandBrake(false);	// set by the controller when the empty car stopped
					if (Once("restart" + ti))
						tcc.ForceStartEngine();				// the empty car's engine stops after the full stop
				}
				if (Math.AbsFloat(m_fTime - 67) < 0.01)
					Log(string.Format("E10 turn setup: %1 engine on %2, gear %3, rpm %4", carNames[ti], ts.EngineIsOn(), ts.GetGear(), ts.EngineGetRPM()));
				ts.SetBreak(0, false);
				ts.SetGear(2);
				ts.SetClutch(1);
				if (tv * 3.6 < 50)
					ts.SetThrottle(0.8);
				else
					ts.SetThrottle(0.25);
				float steer = 0;
				if (m_fTime >= 69)
				{
					steer = 1;
					if (ti == 1)
						steer = -1;
				}
				ts.SetSteering(steer);
				if (m_fTime >= 72.5)
				{
					float yawRate = Math.AbsFloat(tcar.GetPhysics().GetAngularVelocity()[1]);
					float lat = tv * yawRate;
					if (!m_mTurnMax.Contains(tcar) || lat > m_mTurnMax.Get(tcar))
						m_mTurnMax.Set(tcar, lat);
					if (Math.AbsFloat(m_fTime - Math.Round(m_fTime)) < 0.01)
						Log(string.Format("E10 turn: %1 %2 km/h, yaw %3 rad/s, lateral %4 m/s2 (%5 g)", carNames[ti],
							(tv * 3.6).ToString(5, 1), yawRate.ToString(4, 2), lat.ToString(4, 2), (lat / 9.81).ToString(4, 2)));
				}
			}
		}
		if (m_fTime >= 76 && Once("turn_summary"))
		{
			foreach (int si, IEntity scar : cars)
			{
				if (scar && m_mTurnMax.Contains(scar))
					Log(string.Format("E10 turn max: %1 lateral %2 m/s2 (%3 g)", carNames[si], m_mTurnMax.Get(scar).ToString(4, 2),
						(m_mTurnMax.Get(scar) / 9.81).ToString(4, 2)));
			}
		}
		if (m_fTime >= 76.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Script camera (vehicle space eye/target) for views while the player is possessed - pattern from BCO_AutoTest.
	//! D9: where the ADS camera sits in the weapon's own space (compare with the Jackal's mk19-mode log line).
	protected void LogAdsCamera(TurretControllerComponent tc)
	{
		vector m[4];
		float fov;
		if (!tc || !tc.GetCurrentSightsCameraTransform(m, fov))
		{
			Log("no sights camera transform");
			return;
		}

		IEntity we = tc.GetWeaponManager().GetCurrentWeapon().GetOwner();
		Log(string.Format("ADS %1: camera in weapon space %2 dir %3, fov %4", tc.IsWeaponADS(), we.CoordToLocal(m[3]), we.VectorToLocal(m[2]), fov));
	}

	//------------------------------------------------------------------------------------------------
	//! D6: the steering bone as the M151A2 graph poses it, and where the wheel model really sits (vehicle space).
	protected void LogSteering()
	{
		Animation anim = m_Vehicle.GetAnimation();
		if (anim)
		{
			array<string> names = {};
			anim.GetBoneNames(names);
			if (names.Contains("sk_steering_wheel"))
			{
				vector bm[4];
				anim.GetBoneMatrix(anim.GetBoneIndex("sk_steering_wheel"), bm);
				Log(string.Format("steering bone pos %1 x %2 y %3 z %4", bm[3], bm[0], bm[1], bm[2]));
			}
			else
				Log("steering bone sk_steering_wheel missing");
		}

		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("SteeringWheel");
		if (!info || !info.GetAttachedEntity())
		{
			Log("steering wheel slot empty");
			return;
		}

		vector wm[4];
		info.GetAttachedEntity().GetWorldTransform(wm);
		Log(string.Format("steering wheel entity pos %1 x %2 y %3 z %4", m_Vehicle.CoordToLocal(wm[3]),
			m_Vehicle.VectorToLocal(wm[0]), m_Vehicle.VectorToLocal(wm[1]), m_Vehicle.VectorToLocal(wm[2])));
	}

	//------------------------------------------------------------------------------------------------
	protected void ScriptCam(vector eyeLocal, vector targetLocal)
	{
		vector eye = m_Vehicle.CoordToParent(eyeLocal);
		vector dir = m_Vehicle.CoordToParent(targetLocal) - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		if (!m_ScriptCam)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			for (int i = 0; i < 4; i++)
				params.Transform[i] = m[i];
			m_ScriptCam = CameraBase.Cast(GetGame().SpawnEntity(CameraBase, GetGame().GetWorld(), params));
			if (!m_ScriptCam)
			{
				Log("could not create a script camera");
				return;
			}
		}
		m_ScriptCam.SetWorldTransform(m);
		GetGame().GetCameraManager().SetCamera(m_ScriptCam);
	}

	//------------------------------------------------------------------------------------------------
	//! -favtest=mk19aim: E8 (depression limit) + E9 ("ranging sight") probe on the top gunner's Mk19 (shared timeline in
	//! JMK_AutoTest.Mk19AimStep), side view of the gun
	protected void TickMk19Aim()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		TurretControllerComponent mk19 = TurretCtrl("Mk19Turret");
		if (m_fTime >= 5.5 && Once("aim_cam"))
			SetCam(Vector(-3.4, 1.7, -0.3), Vector(0, 1.45, -0.1));
		bool possess, finished;
		string step = JMK_AutoTest.Mk19AimStep(mk19, m_fTime, m_aDone, possess, finished);
		if (step != "" && step != "ads")
			Shot("aim_" + step);
		if (possess && m_aSeats.Count() > 1)
			Possess(m_aSeats[1].GetOccupant());
		if (step == "ads")
			Shot("aim_ads_view");
		if (finished)
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! -favtest=mk19can: E3 - the Mk19 ammo can vs the gun's can cradle (shared JMK_HGL_Mk19_Pintle, so the same on the
	//! Jackal and the Rally S1203). Close-ups around the can of the EMPTY tan FAV (no gunner in the way): rear (gunner
	//! view), left side, top, front-left; the can's transform in the weapon's w_turret_vertical bone space is logged.
	protected void TickMk19Can()
	{
		if (!m_Tan)
		{
			EndTest();
			return;
		}

		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Tan.FindComponent(SlotManagerComponent));
		EntitySlotInfo info;
		if (slots)
			info = slots.GetSlotByName("Mk19Turret");
		TurretControllerComponent tc;
		if (info && info.GetAttachedEntity())
			tc = TurretControllerComponent.Cast(info.GetAttachedEntity().FindComponent(TurretControllerComponent));
		if (!tc || !tc.GetWeaponManager() || !tc.GetWeaponManager().GetCurrentWeapon())
		{
			if (m_fTime >= 8 && Once("no_mk19"))
			{
				Check(false, "tan FAV Mk19 weapon found");
				EndTest();
			}
			return;
		}

		BaseWeaponComponent wpn = tc.GetWeaponManager().GetCurrentWeapon();
		IEntity we = wpn.GetOwner();
		IEntity can;
		if (wpn.GetCurrentMagazine())
			can = wpn.GetCurrentMagazine().GetOwner();
		if (!can)
		{
			if (m_fTime >= 8 && Once("no_can"))
			{
				Check(false, "Mk19 magazine entity found");
				EndTest();
			}
			return;
		}

		if (m_fTime >= 4 && Once("can_log"))
		{
			vector cm[4], wm[4];
			can.GetWorldTransform(cm);
			we.GetWorldTransform(wm);
			Log(string.Format("Mk19 can in weapon space: pos %1 x %2 y %3 z %4 | weapon scale %5", we.CoordToLocal(cm[3]),
				we.VectorToLocal(cm[0]), we.VectorToLocal(cm[1]), we.VectorToLocal(cm[2]), we.GetScale()));
			Animation anim = we.GetAnimation();
			if (anim)
			{
				vector bm[4];
				anim.GetBoneMatrix(anim.GetBoneIndex("w_turret_vertical"), bm);
				Log(string.Format("w_turret_vertical in weapon space: pos %1", bm[3]));
			}
		}
		// E9: leaf sight bones on the unmanned (tan) gun vs the manned (black) one
		if (m_fTime >= 4.5 && Once("leaf_log"))
		{
			JMK_AutoTest.Mk19AimLog(tc, "unmanned_tan");
			JMK_AutoTest.Mk19AimLog(TurretCtrl("Mk19Turret"), "manned_black");
		}

		// cameras around the can, in the tan FAV's frame (x right, y up, z forward)
		vector c = m_Tan.CoordToLocal(can.GetOrigin());
		array<string> names = {"can_rear_gunner", "can_left_side", "can_top", "can_front_left", "can_rear_low"};
		array<vector> eyes = {c + Vector(0.25, 0.35, -0.9), c + Vector(-0.9, 0.12, 0.05), c + Vector(0.02, 0.9, 0.05),
			c + Vector(-0.6, 0.3, 0.7), c + Vector(-0.25, -0.05, -0.75)};
		foreach (int i, string name : names)
		{
			float t = 5 + i * 1.5;
			if (m_fTime >= t && Once("ccam" + i))
				SetCamWorld(m_Tan.CoordToParent(eyes[i]), m_Tan.CoordToParent(c + Vector(0, 0.06, 0)));
			if (m_fTime >= t + 1 && Once("cshot" + i))
				Shot(name);
		}
		if (m_fTime >= 5 + names.Count() * 1.5 + 0.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! -favtest=details: crew seated, bone log (feet vs floor, FIXLIST F11), then close-ups of the FIXLIST F1-F13 work
	//! (vehicle space: x right, y up, z forward). The tan FAV parked 9 m to the right has no crew: prop shots use it.
	protected void TickDetails()
	{
		if (!m_Vehicle)
		{
			Check(false, "vehicle still exists");
			EndTest();
			return;
		}

		if (m_fTime >= 5 && Once("crew_bones"))
			LogCrewBones();
		if (m_fTime >= 6 && Once("steering_log"))
			LogSteering();

		// name, eye, target, on the crewed (black) FAV or the empty tan one
		array<string> names = {"engine_rear", "engine_right", "rack_packs", "jerrycan_left", "front_coil_right",
			"rear_coil_right", "steering_side", "steering_above", "mk19_mount", "m249_mount", "mk19_gunner_hands",
			"m249_gunner_hands", "driver_feet_low", "passenger_feet_low", "extinguisher", "radio_shelf", "ammo_cans",
			"spare_wheel", "shovel_left", "seat_frames", "shovel_right", "spare_wheel_m249_gunner_eye", "bags_left", "bags_right",
			"bags_photo_angle"};
		array<vector> eyes = {Vector(-1.4, 1.2, -3.2), Vector(1.7, 0.9, -1.75), Vector(1.0, 2.3, -2.7), Vector(-1.9, 1.2, -2.6),
			Vector(1.6, 1.3, 2.2), Vector(1.3, 1.9, -0.6), Vector(-1.5, 1.25, 0.2), Vector(-0.9, 2.0, -0.4),
			Vector(-1.2, 2.0, 0.5), Vector(1.3, 1.6, 1.6), Vector(-1.9, 1.8, -0.1), Vector(1.8, 1.4, 0.6),
			Vector(-1.7, 0.55, 0.0), Vector(1.7, 0.55, 0.0), Vector(-0.9, 1.9, -1.6), Vector(1.4, 1.6, -1.3),
			Vector(-1.4, 1.6, -1.3), Vector(1.8, 1.9, 2.9), Vector(-1.9, 1.1, 0.6), Vector(1.2, 1.8, -0.3), Vector(1.9, 1.1, 0.6),
			Vector(0.36, 1.20, 0.12), Vector(-2.4, 2.0, -0.6), Vector(2.4, 2.0, -0.6), Vector(-3.2, 1.5, 2.8)};
		array<vector> targets = {Vector(0, 0.72, -1.72), Vector(0, 0.70, -1.72), Vector(0, 1.15, -1.55),
			Vector(-0.62, 0.85, -1.86), Vector(0.58, 0.65, 1.35), Vector(0.62, 0.85, -1.10), Vector(-0.36, 1.0, 0.05),
			Vector(-0.36, 1.0, 0.05), Vector(0, 1.50, -0.25), Vector(0.36, 1.0, 0.66), Vector(0, 1.35, -0.55),
			Vector(0.36, 1.05, 0.25), Vector(-0.36, 0.55, 0.15), Vector(0.36, 0.55, 0.15), Vector(-0.56, 0.65, -0.86),
			Vector(0.47, 0.85, -1.10), Vector(-0.45, 0.85, -1.10), Vector(0, 0.95, 1.40), Vector(-0.70, 0.70, -0.10),
			Vector(0, 1.0, -0.6), Vector(0.70, 0.70, -0.10), Vector(0.20, 0.95, 4.0),
			Vector(-0.55, 1.70, -1.35), Vector(0.55, 1.70, -1.35), Vector(0, 1.2, -0.8)};
		array<bool> onTan = {true, true, true, true, true, true, false, false, true, true, false, false, false, false, true,
			true, true, true, true, true, true, true, true, true, true};
		foreach (int i, string name : names)
		{
			float t = 7 + i * 1.5;
			if (m_fTime >= t && Once("dcam" + i))
			{
				IEntity veh = m_Vehicle;
				if (onTan[i] && m_Tan)
					veh = m_Tan;
				SetCamWorld(veh.CoordToParent(eyes[i]), veh.CoordToParent(targets[i]));
			}
			if (m_fTime >= t + 1 && Once("dshot" + i))
				Shot("detail_" + name);
		}

		// idle AI gunners rest their hands (test 2026-10-12: hands 0.2-0.3 m below the grips). Hands vs grips again
		// (a) while the AI gunners fire, (b) with the player in each gunner seat; side views (seat 2 = M249, 1 = Mk19)
		float tp = 7 + names.Count() * 1.5 + 1;
		vector m249Eye = Vector(1.6, 1.25, 0.0);
		vector m249Tgt = Vector(0.36, 1.0, 0.1);
		vector mk19Eye = Vector(-1.8, 1.7, -0.6);
		vector mk19Tgt = Vector(0, 1.45, -0.75);
		if (m_fTime >= tp && Once("ai_fire_on"))
		{
			SetCam(m249Eye, m249Tgt);
			if (TurretCtrl("PintleTurret"))
				TurretCtrl("PintleTurret").SetFireWeaponWanted(true);
			if (TurretCtrl("Mk19Turret"))
				TurretCtrl("Mk19Turret").SetFireWeaponWanted(true);
		}
		if (m_fTime >= tp + 0.75 && Once("ai_fire_bones"))
		{
			Log("AI gunners firing:");
			LogCrewBones();
		}
		if (m_fTime >= tp + 1 && Once("ai_fire_shot1"))
			Shot("ai_firing_m249_gunner");
		if (m_fTime >= tp + 1.25 && Once("ai_fire_cam2"))
			SetCam(mk19Eye, mk19Tgt);
		if (m_fTime >= tp + 2 && Once("ai_fire_shot2"))
			Shot("ai_firing_mk19_gunner");
		if (m_fTime >= tp + 2.25 && Once("ai_fire_off"))
		{
			if (TurretCtrl("PintleTurret"))
				TurretCtrl("PintleTurret").SetFireWeaponWanted(false);
			if (TurretCtrl("Mk19Turret"))
				TurretCtrl("Mk19Turret").SetFireWeaponWanted(false);
		}

		array<int> playerSeats = {1, 2};	// Mk19 first: its ADS shot must come before any script camera
		foreach (int k, int seat : playerSeats)
		{
			float ts = tp + 3 + k * 4;
			if (seat >= m_aSeats.Count())
				continue;

			if (m_fTime >= ts && Once("possess" + k))
				Possess(m_aSeats[seat].GetOccupant());
			// D9: the Mk19 seat as the player, aim down the sights, log the camera in weapon space + screenshot
			if (seat == 1 && m_fTime >= ts + 0.5 && m_fTime < ts + 1.4)
			{
				TurretControllerComponent mk19tc = TurretCtrl("Mk19Turret");
				if (mk19tc)
				{
					mk19tc.SetWeaponADSInput(true);
					if (Once("mk19_ads_on"))
						mk19tc.SetWeaponADS(true);
				}
			}
			if (seat == 1 && m_fTime >= ts + 1.25 && Once("mk19_ads_shot"))
			{
				LogAdsCamera(TurretCtrl("Mk19Turret"));
				Shot("player_mk19_ads");
			}
			if (seat == 1 && m_fTime >= ts + 1.4 && Once("mk19_ads_off"))
			{
				TurretControllerComponent mk19off = TurretCtrl("Mk19Turret");
				if (mk19off)
				{
					mk19off.SetWeaponADSInput(false);
					mk19off.SetWeaponADS(false);
				}
			}
			if (m_fTime >= ts + 1.5 && Once("pcam" + k))
			{
				if (seat == 2)
					ScriptCam(m249Eye, m249Tgt);
				else
					ScriptCam(mk19Eye, mk19Tgt);
			}
			if (m_fTime >= ts + 2.5 && Once("player_bones" + k))
			{
				Log(string.Format("player in seat %1:", seat));
				LogCrewBones();
			}
			if (m_fTime >= ts + 3 && Once("player_shot" + k))
				Shot("player_gunner_seat" + seat);
		}

		if (m_fTime >= tp + 3 + playerSeats.Count() * 4 + 0.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Manual session for the user: both FAVs on the runway, the user plays a US rifleman next to them; nothing
	//! automated and the game stays open (no EndTest).
	protected void BeginManual()
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector rwStart, rwDir;
		if (FindRunway(GetGame().GetWorld(), rwStart, rwDir))
		{
			Math3D.DirectionAndUpMatrix(rwDir, vector.Up, params.Transform);
			params.Transform[3] = GroundAt(rwStart);
		}
		else
		{
			GroundFrame(25, 0, params.Transform);
		}
		vector frame[4];
		for (int fi = 0; fi < 4; fi++)
			frame[fi] = params.Transform[fi];

		m_Vehicle = GetGame().SpawnEntityPrefab(Resource.Load(FAV_BASE), GetGame().GetWorld(), params);
		Check(m_Vehicle != null, "FAV spawned for the manual session");
		m_Tan = SpawnBeside(FAV_TAN, frame, 8);
		// the player: a US rifleman 5 m to the left of the black FAV, facing it
		EntitySpawnParams pp = new EntitySpawnParams();
		pp.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(frame[0], vector.Up, pp.Transform);
		pp.Transform[3] = GroundAt(frame[3] - frame[0] * 5);
		IEntity player = GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), pp);
		Check(player != null, "player character spawned");
		GetGame().GetCallqueue().CallLater(PossessManual, 1500, false, player);
	}

	//------------------------------------------------------------------------------------------------
	protected void PossessManual(IEntity player)
	{
		Possess(player);
		Log("manual session ready - you are the rifleman next to the FAVs; nothing automated");
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnBeside(ResourceName res, vector frame[4], float side)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		for (int i = 0; i < 3; i++)
			params.Transform[i] = frame[i];
		params.Transform[3] = GroundAt(frame[3] + frame[0] * side);
		IEntity e = GetGame().SpawnEntityPrefab(Resource.Load(res), GetGame().GetWorld(), params);
		Check(e != null, "spawned " + res);
		return e;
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
	//! Longest pair of runway marking decals (from the Jackal's test): start 60 m in, heading along the runway.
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
	//! Full throttle with scripted upshifts at 85 percent of the engine's max rpm; returns the speed in km/h.
	protected float DriveFlatOut(IEntity veh)
	{
		if (!veh || !veh.GetPhysics())
			return 0;

		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(veh.FindComponent(VehicleWheeledSimulation));
		if (!sim)
			return 0;

		int gear = 2;
		if (m_mGear.Contains(veh))
			gear = m_mGear.Get(veh);
		int top = 1 + sim.GearboxForwardGearsCount();
		if (sim.EngineGetRPM() > 0.85 * sim.EngineGetRPMMax() && gear < top)	// 0.9 never came: WCS throttle curve cuts above 7800 rpm
			gear++;
		m_mGear.Set(veh, gear);
		sim.SetBreak(0, false);
		sim.SetGear(gear);
		sim.SetClutch(1);
		sim.SetThrottle(1);
		return veh.GetPhysics().GetVelocity().Length() * 3.6;
	}

	//------------------------------------------------------------------------------------------------
	//! Seat calibration: hip/head/foot positions of every occupant in vehicle space (x right, y up, z fwd).
	protected void LogCrewBones()
	{
		foreach (int i, BaseCompartmentSlot s : m_aSeats)
		{
			IEntity occ = s.GetOccupant();
			if (!occ || !occ.GetAnimation())
				continue;

			array<string> names = {};
			occ.GetAnimation().GetBoneNames(names);
			array<string> wanted = {"Hips", "Spine3", "Head", "LeftKnee", "LeftFoot", "RightFoot", "LeftHand", "RightHand"};
			foreach (string b : wanted)
			{
				if (!names.Contains(b))
				{
					Log(string.Format("crew %1 bone %2 missing", i, b));
					continue;
				}

				vector m[4];
				occ.GetAnimation().GetBoneMatrix(occ.GetAnimation().GetBoneIndex(b), m);
				vector local = m_Vehicle.CoordToLocal(occ.CoordToParent(m[3]));
				Log(string.Format("crew %1 %2 bone %3 %4", i, m_aSeatNames[i], b, local));
			}
			Log(string.Format("crew %1 root %2", i, m_Vehicle.CoordToLocal(occ.GetOrigin())));

			// turret seats: the grip points the hands should reach (IK targets of the 6T5-style pintle)
			IEntity turret = s.GetOwner();
			if (turret == m_Vehicle || !turret.GetAnimation())
				continue;

			array<string> grips = {"snap_hand_left", "snap_hand_right", "snap_hand_left_gl", "snap_hand_right_gl"};
			foreach (string g : grips)
			{
				TNodeId gid = turret.GetAnimation().GetBoneIndex(g);
				array<string> tnames = {};
				turret.GetAnimation().GetBoneNames(tnames);
				if (!tnames.Contains(g))
					continue;

				vector gm[4];
				turret.GetAnimation().GetBoneMatrix(gid, gm);
				Log(string.Format("crew %1 grip %2 %3", i, g, m_Vehicle.CoordToLocal(turret.CoordToParent(gm[3]))));
			}
		}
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

		Check(items.Count() >= 5, string.Format("trunk pre-filled (%1 items)", items.Count()));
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
		JMK_AutoTest.ParkCursorAfterCameraMove();		// once the new view is in place, so the hover card is gone by the shot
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
		if (!System.IsCLIParam("favtestkeep"))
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
		if (System.IsCLIParam("favtest") && !System.IsConsoleApp())
			FAV_AutoTest.Start();
	}
}
