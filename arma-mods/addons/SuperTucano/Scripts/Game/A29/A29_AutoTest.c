//! Automated in-game test of the A-29 (development aid). Runs only when the game is started with
//! -a29test=<mode> (framework-free build - the flight modes come back with the flight framework; the PFC-era harness
//! with air start, take-off, belly landing, perf, handling, crash, brake, trees and prop modes is in
//! SuperTucano_DevTools/archive/A29_PFC_full_2026-10-14.zip):
//!   cockpit seat cameras, first-person views from both seats, instruments (compass, attitude ball, lamps, LCD),
//!          get-out onto the wing / get-in into the seat for both seats with screenshots
//!   hinges Game Master camera close-ups of the gear, airbrake and control surfaces in fixed poses
//!   rearm  expends all stores, parks a US ammo truck (vanilla vehicle-weapon support station) at the
//!          nose and runs the vanilla belt / rocket / bomb resupply and pylon refund / attach actions
//!          as a ground-crew character, checking the ammunition after each step
//!   takeoff Aviation Toolkit basic flight: engine start, take-off flaps, take-off roll, rotation, lift-off, gear and
//!          flaps up, climb, then aileron / rudder / elevator response checks (third-person screenshots)
//!   manual aircraft on the runway with the pilot possessed, nothing else (the user flies)
//! Telemetry is logged with the "[A29TEST]" prefix (verdicts as "[A29TEST] ... PASS/FAIL") and
//! screenshots are written to the profile folder. The game closes itself at the end unless
//! -a29testkeep is given.
class A29_AutoTest
{
	static const ResourceName PLANE = "{9C4824AEE72D8569}Prefabs/Vehicles/Planes/A29/A29_SuperTucano_COIN_US.et";
	static const ResourceName PILOT = "{42A502E3BB727CEB}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliPilot.et";
	static const ResourceName CREW = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const ResourceName AMMO_TRUCK = "{92264FF932676C13}Prefabs/Vehicles/Wheeled/M923A1/M923A1_ammo.et";

	protected static ref A29_AutoTest s_Instance;

	protected string m_sMode;
	protected bool m_bGround;
	protected bool m_bRearm;
	protected bool m_bCockpit;
	protected bool m_bHinges;
	protected int m_iFails;
	protected bool m_bHolding;
	protected IEntity m_Plane;
	protected IEntity m_Pilot;
	protected vector m_vSpawn[4];
	protected float m_fTime;
	protected float m_fTargetAlt;
	protected int m_iShot;
	protected int m_iBoardTries;
	protected ref array<string> m_aDone = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("a29test", mode);
		s_Instance = new A29_AutoTest();
		s_Instance.m_sMode = mode;
		s_Instance.m_bRearm = (mode == "rearm");
		s_Instance.m_bCockpit = (mode == "cockpit");
		s_Instance.m_bHinges = (mode == "hinges");
		s_Instance.m_bGround = true;     // every mode of this build starts on the runway
		Print("[A29TEST] scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Spawn, 10000);
		// park once after the spawn, then before every screenshot (Shot) - no repeating loop: a 500 ms loop is
		// suspected of freezing launches made while the user is active (CLAUDE.md, 2026-10-13)
		GetGame().GetCallqueue().CallLater(ParkCursor, 12000);
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the mouse pointer in the bottom-left window corner: from the middle it hovers over the aircraft and the GM
	//! info card covers the screenshots (user rule 2026-10-12). The hover traces the world under the pointer even over
	//! GM UI bars, so the corner must show ground in every shot: the right edge and the top bar both hit the wing or
	//! nose in the nose close-ups; the bottom-left corner is runway in all of them. Not in manual mode (the user plays)
	//! and not with -noparkcursor ("run now" launches).
	static void ParkCursor()
	{
		if (System.IsCLIParam("noparkcursor") || (s_Instance && s_Instance.m_sMode == "manual"))
			return;

		InputManager input = GetGame().GetInputManager();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!input || !workspace || !input.GetMouseDeviceHandler())
			return;

		input.GetMouseDeviceHandler().SetCursorPosition(2, workspace.GetHeight() - 2);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[A29TEST] t=%1 %2", m_fTime.ToString(5, 1), msg);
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

	protected ref array<vector> m_aRunwayMarks = {};
	protected vector m_vRunwayA;
	protected vector m_vRunwayDir;
	protected bool m_bHasRunway;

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

		if (best < 600)
			return false;

		dir = (b - a);
		dir[1] = 0;
		dir.Normalize();
		start = a + dir * 30;
		m_vRunwayA = a;
		m_vRunwayDir = dir;
		m_bHasRunway = true;
		Log(string.Format("runway %1 m from %2 heading %3", best, a, dir));
		return true;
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

		vector pos = cam[3] + fwd * 150;
		if (m_bGround)
		{
			vector rwStart, rwDir;
			if (FindRunway(world, rwStart, rwDir))
			{
				pos = rwStart;
				fwd = rwDir;
			}
		}

		float ground = world.GetSurfaceY(pos[0], pos[2]);
		if (m_bGround)
		{
			// runways are entities above the terrain: trace down onto whatever is there
			TraceParam tp = new TraceParam();
			tp.Start = Vector(pos[0], ground + 60, pos[2]);
			tp.End = Vector(pos[0], ground - 5, pos[2]);
			tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			float frac = world.TraceMove(tp, null);
			ground = tp.Start[1] - frac * 65;
			pos[1] = ground + 0.3;
		}
		else
			pos[1] = Math.Max(ground, 0) + 600;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, params.Transform);
		params.Transform[3] = pos;
		for (int i = 0; i < 4; i++)
			m_vSpawn[i] = params.Transform[i];

		m_Plane = GetGame().SpawnEntityPrefab(Resource.Load(PLANE), world, params);
		if (!m_Plane)
		{
			Log("FAIL could not spawn plane");
			return;
		}

		m_fTargetAlt = pos[1];
		Log("plane spawned at " + pos.ToString() + " ground " + ground);
		if (m_bHinges)
		{
			GetGame().GetCallqueue().CallLater(StartHinges, 1500);
			return;
		}

		if (m_bRearm)
		{
			// ground crew beside the right wing tip
			params.Transform[3] = pos + m_vSpawn[0] * 7 + m_vSpawn[2] * 2;
			m_Crew = GetGame().SpawnEntityPrefab(Resource.Load(CREW), world, params);
			GetGame().GetCallqueue().CallLater(StartRearm, 1500);
			return;
		}

		// beyond the right wing tip (5.9 m): standing under the wing, the lowered aircraft hit and killed the pilot
		params.Transform[3] = pos + m_vSpawn[0] * 7;
		m_Pilot = GetGame().SpawnEntityPrefab(Resource.Load(PILOT), world, params);

		if (!m_bGround)
		{
			m_bHolding = true;
			GetGame().GetCallqueue().CallLater(Hold, 50, true);
		}

		GetGame().GetCallqueue().CallLater(Board, 1500);
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the plane at the air-start point, level and at speed, until the test begins.
	protected void Hold()
	{
		if (!m_bHolding || !m_Plane)
		{
			GetGame().GetCallqueue().Remove(Hold);
			return;
		}

		SuppressImpacts(2);
		m_Plane.SetWorldTransform(m_vSpawn);
		Physics physics = m_Plane.GetPhysics();
		if (physics)
		{
			physics.SetVelocity(vector.Zero);
			physics.SetAngularVelocity(vector.Zero);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Board()
	{
		ChimeraCharacter pilot = ChimeraCharacter.Cast(m_Pilot);
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Plane.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!pilot || !mgr)
		{
			Log("FAIL no pilot or compartment manager");
			return;
		}

		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		BaseCompartmentSlot pilotSlot;
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (!pilotSlot && PilotCompartmentSlot.Cast(slot))
				pilotSlot = slot;
		}

		bool ok = pilot.GetCompartmentAccessComponent().GetInVehicle(m_Plane, pilotSlot, true, -1, ECloseDoorAfterActions.INVALID, false);
		Log("GetInVehicle " + ok);
		if (!ok && m_iBoardTries < 10)
		{
			m_iBoardTries++;
			GetGame().GetCallqueue().CallLater(Board, 500);
			return;
		}

		Possess(pilot);
		DumpSlots();
		GetGame().GetCallqueue().CallLater(StartTests, 2500);
	}

	//------------------------------------------------------------------------------------------------
	//! Scripted teleports / velocity changes must not count as crashes.
	protected void SuppressImpacts(float seconds)
	{
		A29_SystemsComponent sys = A29_SystemsComponent.Cast(m_Plane.FindComponent(A29_SystemsComponent));
		if (sys)
			sys.SuppressImpactDetection(seconds);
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
	protected void DumpSlots()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Plane.FindComponent(SlotManagerComponent));
		if (slots)
		{
			array<EntitySlotInfo> infos = {};
			slots.GetSlotInfos(infos);
			foreach (EntitySlotInfo info : infos)
			{
				IEntity e = info.GetAttachedEntity();
				string desc = "none";
				if (e)
					desc = e.GetPrefabData().GetPrefabName();

				Log(string.Format("slot %1 (%2) -> %3", info.GetSourceName(), info.Type().ToString(), desc));
			}
		}

		IEntity child = m_Plane.GetChildren();
		while (child)
		{
			string name = "?";
			if (child.GetPrefabData())
				name = child.GetPrefabData().GetPrefabName();

			Log("child " + name);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpBones(array<string> names)
	{
		Animation anim = m_Plane.GetAnimation();
		if (!anim)
		{
			Log("no animation (plane destroyed?)");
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
	//! Engine on, parking brake checked and released, then the mode's tick.
	protected void StartTests()
	{
		// a new aircraft starts with the parking brake set (item 27): check it, then release it like a pilot
		A29_SystemsComponent parkSys = A29_SystemsComponent.Cast(m_Plane.FindComponent(A29_SystemsComponent));
		if (parkSys)
			parkSys.SetEngineOn(true);

		if (parkSys && Once("park_check"))
		{
			Check(parkSys.IsParkBrakeSet(), "a new aircraft starts with the parking brake set");
			parkSys.SetParkBrake(false);
		}

		Log("engine on " + (parkSys && parkSys.IsEngineOn()));
		if (m_sMode == "manual")
		{
			Log("manual mode: aircraft on the runway, pilot possessed - the test does nothing else");
			return;
		}

		GetGame().GetCallqueue().CallLater(Tick, 250, true);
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
	protected IEntity GetHardpoints()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Plane.FindComponent(SlotManagerComponent));
		if (slots)
		{
			array<EntitySlotInfo> infos = {};
			slots.GetSlotInfos(infos);
			foreach (EntitySlotInfo info : infos)
			{
				IEntity e = info.GetAttachedEntity();
				if (e && e.FindComponent(TurretControllerComponent))
					return e;
			}
		}

		IEntity child = m_Plane.GetChildren();
		while (child)
		{
			if (child.FindComponent(TurretControllerComponent))
				return child;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected string AmmoReport()
	{
		IEntity hp = GetHardpoints();
		if (!hp)
			return "no hardpoints";

		array<Managed> comps = {};
		hp.FindComponents(WeaponSlotComponent, comps);
		string s;
		foreach (Managed m : comps)
		{
			WeaponSlotComponent slot = WeaponSlotComponent.Cast(m);
			array<BaseMuzzleComponent> muzzles = {};
			slot.GetMuzzlesList(muzzles);
			int ammo = -1;
			if (!muzzles.IsEmpty() && muzzles[0])
				ammo = muzzles[0].GetAmmoCount();

			s += string.Format("[%1:%2] ", slot.GetWeaponSlotIndex(), ammo);
		}

		return s;
	}

	//------------------------------------------------------------------------------------------------
	protected void Fire(bool on)
	{
		IEntity hp = GetHardpoints();
		if (!hp)
			return;

		TurretControllerComponent tc = TurretControllerComponent.Cast(hp.FindComponent(TurretControllerComponent));
		if (tc)
			tc.SetFireWeaponWanted(on);
	}

	//------------------------------------------------------------------------------------------------
	protected void SelectGroup(int group)
	{
		IEntity hp = GetHardpoints();
		if (!hp)
			return;

		FireModeManagerComponent fm = FireModeManagerComponent.Cast(hp.FindComponent(FireModeManagerComponent));
		if (fm)
			fm.RequestSetWeaponsGroup(group, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Shot(string tag)
	{
		m_iShot++;
		string path = string.Format("$profile:A29_%1_%2", m_iShot, tag);
		ParkCursor();
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		float dt = 0.25;
		m_fTime += dt;
		if (!m_Plane)
		{
			Log("plane gone");
			GetGame().GetCallqueue().Remove(Tick);
			return;
		}

		if (m_bCockpit)
		{
			if (Once("ck_hold"))
			{
				m_bHolding = true;
				GetGame().GetCallqueue().CallLater(Hold, 50, true);
			}

			TickCockpit();
			return;
		}

		if (m_sMode == "takeoff")
		{
			TickTakeoff();
			return;
		}

		if (m_sMode == "taxi")
		{
			TickTaxi();
			return;
		}

		Log("FAIL no test for mode '" + m_sMode + "' in this build");
		m_iFails++;
		EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// Take-off test (Aviation Toolkit, step 7): commands go through A29_FlightComponent.SetInputOverride /
	// SetThrottle and A29_SystemsComponent, like a pilot's keys. Elevator command -1 = nose up.
	//------------------------------------------------------------------------------------------------
	protected int m_iToPhase;
	protected float m_fToPhaseT;
	protected float m_fToLiftOffT = -1;
	protected float m_fToGearUpT = -1;
	protected float m_fToMaxKmh;
	protected float m_fToMaxAGL;
	protected float m_fToMaxRPM;
	protected float m_fToMaxFlap;
	protected float m_fToMaxAileronSig;
	protected float m_fToRef;
	protected float m_fToHdgTarget;
	protected float m_fToPrevHdg;

	//------------------------------------------------------------------------------------------------
	protected float BankRightDeg()
	{
		vector right = m_Plane.VectorToParent(vector.Right);
		return -Math.Asin(Math.Clamp(right[1], -1, 1)) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	protected float HeadingDeg()
	{
		vector fwd = m_Plane.VectorToParent(vector.Forward);
		return Math.Atan2(fwd[0], fwd[2]) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	protected float PitchDeg()
	{
		vector fwd = m_Plane.VectorToParent(vector.Forward);
		return Math.Asin(Math.Clamp(fwd[1], -1, 1)) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! Elevator command holding a pitch attitude: P on the attitude, D on the physics pitch rate (nose-up = -local X).
	protected float PitchHold(float target, float gain = 0.1)
	{
		float qUp = -m_Plane.VectorToLocal(m_Plane.GetPhysics().GetAngularVelocity())[0] * Math.RAD2DEG;
		return Math.Clamp(-gain * (target - PitchDeg()) + 0.02 * qUp, -1, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Rudder (and nose-wheel steering) holding the runway heading: rudder command +1 = yaw LEFT, so a drift to the
	//! right (heading growing) needs a positive command. Damped with the heading rate.
	protected float HoldHeading(float dt)
	{
		float hdg = HeadingDeg();
		float err = Math.Repeat(hdg - m_fToHdgTarget + 180, 360) - 180;
		float rate = (Math.Repeat(hdg - m_fToPrevHdg + 180, 360) - 180) / dt;
		m_fToPrevHdg = hdg;
		return Math.Clamp(0.08 * err + 0.04 * rate, -1, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected float WingsLevel()
	{
		return Math.Clamp(-0.05 * BankRightDeg(), -0.7, 0.7);
	}

	//------------------------------------------------------------------------------------------------
	protected void ToPhase(int phase, string what)
	{
		m_iToPhase = phase;
		m_fToPhaseT = m_fTime;
		Log("phase " + phase + ": " + what);
	}

	//------------------------------------------------------------------------------------------------
	protected void TickTakeoff()
	{
		A29_FlightComponent flight = A29_FlightComponent.Cast(m_Plane.FindComponent(A29_FlightComponent));
		A29_SystemsComponent sys = A29_SystemsComponent.Cast(m_Plane.FindComponent(A29_SystemsComponent));
		SignalsManagerComponent signals = SignalsManagerComponent.Cast(m_Plane.FindComponent(SignalsManagerComponent));
		if (!flight || !sys || !flight.GetFDM() || !m_Plane.GetPhysics())
		{
			Check(false, "the A-29 has A29_FlightComponent, A29_SystemsComponent and an FGFDMExec");
			EndTest();
			return;
		}

		FGFDMExec fdm = flight.GetFDM();
		FGFCS fcs = fdm.GetFCS();
		float kmh = m_Plane.GetPhysics().GetVelocity().Length() * 3.6;
		float agl = A29_PilotUtil.GetAltitudeAGL(m_Plane);
		float rpm = flight.GetFlightEngineRPM();
		float flap = fcs.GetDfPos(OutputForms.ofDeg);
		m_fToMaxKmh = Math.Max(m_fToMaxKmh, kmh);
		m_fToMaxAGL = Math.Max(m_fToMaxAGL, agl);
		m_fToMaxRPM = Math.Max(m_fToMaxRPM, rpm);
		m_fToMaxFlap = Math.Max(m_fToMaxFlap, flap);
		float elevSig = 0;
		if (signals)
		{
			m_fToMaxAileronSig = Math.Max(m_fToMaxAileronSig, Math.AbsFloat(signals.GetSignalValue(signals.FindSignal("AileronAngle"))));
			elevSig = signals.GetSignalValue(signals.FindSignal("ElevatorAngle"));
		}

		float de = 0;
		float da = 0;
		float dr = 0;
		float since = m_fTime - m_fToPhaseT;
		switch (m_iToPhase)
		{
			case 0:     // engine spool + take-off flaps
			{
				if (Once("to_setup"))
				{
					SetView(m_Pilot, true);
					sys.SetSystemsState(true, 1, false);
					flight.SetThrottle(0);
					Log("engine on, flaps TAKE-OFF, throttle idle");
				}

				if (since >= 6)
				{
					Check(flight.IsFlightEngineRunning() && rpm > 500, string.Format("the flight model's engine runs after the start (rpm %1)", rpm.ToString(5, 0)));
					Check(flap > 12, string.Format("flaps reach the take-off setting (%1 deg)", flap.ToString(4, 1)));
					Check(flight.HasWeightOnWheels(), "weight on wheels on the runway");
					flight.SetThrottle(1);
					m_fToHdgTarget = HeadingDeg();
					m_fToPrevHdg = m_fToHdgTarget;
					ToPhase(1, "take-off roll, full throttle");
				}

				break;
			}

			case 1:     // roll, rotate at 150 km/h, hold 8 deg, lift-off
			{
				if (since >= 3 && Once("to_shot_roll"))
					Shot("takeoff_roll");

				// light back stick on the roll (keeps the nose wheel light), rotate at 140 km/h
				// rotation like a pilot: firm back stick to the take-off attitude (the aircraft is pitch-stable, ~60 % stick
				// holds 10 deg; a soft controller left it at 4-5 deg and lift-off near 250 km/h)
				if (kmh > 140)
					de = PitchHold(8, 0.2);
				else if (kmh > 90)
					de = -0.3;

				da = WingsLevel();
				if (agl < 3)
					dr = HoldHeading(0.25);
				if (agl > 15 && m_fToLiftOffT < 0)
				{
					m_fToLiftOffT = m_fTime;
					Log(string.Format("lift-off at %1 km/h after %2 s", kmh.ToString(5, 0), since.ToString(4, 1)));
				}

				if (agl > 40)
				{
					sys.SetSystemsState(false, 1, false);
					m_fToGearUpT = m_fTime;
					ToPhase(2, "gear UP");
				}

				if (since > 60)
				{
					Check(false, string.Format("lift-off within 60 s (max %1 km/h, %2 m)", m_fToMaxKmh.ToString(5, 0), m_fToMaxAGL.ToString(5, 1)));
					EndTest();
					return;
				}

				break;
			}

			case 2:     // climb, flaps up at 80 m, gear/flap checks after 8 s
			{
				de = PitchHold(10);
				da = WingsLevel();
				if (agl > 80 && sys.GetFlapsSetting() != 0)
					sys.SetSystemsState(false, 0, false);

				if (since >= 8 && Once("to_gear_check"))
				{
					Check(fcs.GetGearPos() < 0.05, string.Format("the flight model's gear retracts (pos %1)", fcs.GetGearPos().ToString(4, 2)));
					Check(sys.GetGearPosition() < 0.05, string.Format("the gear animation follows (pos %1)", sys.GetGearPosition().ToString(4, 2)));
					Shot("climb_gear_up");
				}

				if (since >= 10 && agl > 150)
				{
					Check(flap < 2, string.Format("flaps retract (%1 deg)", flap.ToString(4, 1)));
					m_fToRef = BankRightDeg();
					ToPhase(3, "aileron right 0.5 for 1.5 s");
				}

				if (since > 60)
				{
					Check(false, string.Format("climb to 150 m within 60 s after gear up (max %1 m)", m_fToMaxAGL.ToString(5, 1)));
					EndTest();
					return;
				}

				break;
			}

			case 3:     // roll response
			{
				de = PitchHold(5);
				da = 0.5;
				if (since >= 1.5)
				{
					float bank = BankRightDeg();
					Check(bank - m_fToRef > 5, string.Format("aileron right rolls right (bank %1 -> %2 deg)", m_fToRef.ToString(5, 1), bank.ToString(5, 1)));
					ToPhase(4, "wings level, then stick forward 0.3 for 1 s");
				}

				break;
			}

			case 4:     // level out, then pitch response
			{
				if (since < 4)
				{
					de = PitchHold(5);
					da = WingsLevel();
					m_fToRef = PitchDeg();
					break;
				}

				de = 0.3;
				da = WingsLevel();
				if (since >= 5)
				{
					float pitch = PitchDeg();
					Check(pitch - m_fToRef < -2, string.Format("stick forward pitches the nose down (%1 -> %2 deg)", m_fToRef.ToString(5, 1), pitch.ToString(5, 1)));
					ToPhase(5, "level out");
				}

				break;
			}

			case 5:     // level out again
			{
				de = PitchHold(5);
				da = WingsLevel();
				if (since >= 5)
				{
					m_fToRef = HeadingDeg();
					ToPhase(6, "rudder left 0.3 for 1.5 s");
				}

				break;
			}

			case 6:     // yaw response (rudder command +1 = yaw left), wings held level, then the summary
			{
				de = PitchHold(5);
				da = WingsLevel();
				if (since < 1.5)
				{
					dr = 0.3;
					break;
				}

				if (Once("to_yaw_check"))
				{
					float turned = Math.Repeat(HeadingDeg() - m_fToRef + 180, 360) - 180;
					Check(turned < -2, string.Format("rudder left yaws left (heading change %1 deg, negative = left)", turned.ToString(5, 1)));
				}

				if (since >= 5)
				{
					Check(m_fToMaxAileronSig > 2, string.Format("control surface signals move (max AileronAngle %1 deg)", m_fToMaxAileronSig.ToString(5, 1)));
					Check(m_fToMaxKmh > 120, string.Format("take-off roll passes 120 km/h (max %1)", m_fToMaxKmh.ToString(5, 0)));
					Check(m_fToLiftOffT >= 0, "lift-off (> 15 m)");
					Check(m_fToMaxAGL > 150, string.Format("climb (max %1 m)", m_fToMaxAGL.ToString(5, 0)));
					Check(agl > 50, string.Format("still flying at the end (%1 m)", agl.ToString(5, 0)));
					Log(string.Format("max speed %1 km/h, max height %2 m, max engine rpm %3, max flaps %4 deg", m_fToMaxKmh.ToString(5, 0), m_fToMaxAGL.ToString(5, 0), m_fToMaxRPM.ToString(5, 0), m_fToMaxFlap.ToString(4, 1)));
					flight.SetInputOverride(false);
					EndTest();
					return;
				}

				break;
			}
		}

		flight.SetInputOverride(true, de, da, dr, 0);
		if (Math.Repeat(m_fTime, 1) < 0.01)
		{
			Log(string.Format("v %1 km/h agl %2 pitch %3 bank %4 hdg %5 rpm %6 thr %7 gear %8 flaps %9",
				kmh.ToString(5, 0), agl.ToString(6, 1), PitchDeg().ToString(5, 1), BankRightDeg().ToString(5, 1), HeadingDeg().ToString(6, 1),
				rpm.ToString(5, 0), fcs.GetThrottlePos(0).ToString(4, 2), fcs.GetGearPos().ToString(4, 2), flap.ToString(4, 1))
				+ string.Format(" de %1 da %2 dr %3 wow %4 brakeL %5 elevator %6 deg", de.ToString(5, 2), da.ToString(5, 2), dr.ToString(5, 2), flight.HasWeightOnWheels(), fcs.GetBrake(BrakeGroup.bgLeft).ToString(4, 2), elevSig.ToString(5, 1)));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Taxi / take-off-roll steering test (user 2026-10-17: "can't turn left on the runway", gamepad stick, take-off
	// roll). 1) full throttle; above 70 km/h full LEFT rudder 2 s, straight 2 s, full RIGHT rudder 2 s;
	// 2) brake to taxi speed; 3) 30 % throttle, full left 6 s, straight 3 s, full right 6 s. Logs speed, turn rate
	// and the nose-leg steer angle; checks each turn direction.
	//------------------------------------------------------------------------------------------------
	protected float m_fTaxiPrevHdg;
	protected int m_iTaxiPhase;
	protected float m_fTaxiPhaseT;
	protected float m_fTaxiTurn;

	//------------------------------------------------------------------------------------------------
	protected void TaxiPhase(int phase, string what)
	{
		m_iTaxiPhase = phase;
		m_fTaxiPhaseT = m_fTime;
		m_fTaxiTurn = 0;
		Log("taxi phase " + phase + ": " + what);
	}

	//------------------------------------------------------------------------------------------------
	protected void TickTaxi()
	{
		A29_FlightComponent flight = A29_FlightComponent.Cast(m_Plane.FindComponent(A29_FlightComponent));
		if (!flight || !flight.GetFDM())
		{
			Check(false, "the A-29 has A29_FlightComponent and an FGFDMExec");
			EndTest();
			return;
		}

		FGFDMExec fdm = flight.GetFDM();
		float kmh = m_Plane.GetPhysics().GetVelocity().Length() * 3.6;
		float hdg = HeadingDeg();
		float rate = (Math.Repeat(hdg - m_fTaxiPrevHdg + 180, 360) - 180) / 0.25;
		if (m_fTime < 0.3)
			rate = 0;

		m_fTaxiPrevHdg = hdg;
		m_fTaxiTurn += rate * 0.25;

		float steer = 0;
		FGGroundReaction ground = fdm.GetGroundReactions();
		if (ground && ground.GetGearCount() > 2 && ground.GetGear(2))
			steer = ground.GetGear(2).GetSteerAngle() * Math.RAD2DEG;

		float since = m_fTime - m_fTaxiPhaseT;
		float dr = 0;
		float throttle = 0;
		float brake = 0;
		switch (m_iTaxiPhase)
		{
			case 0:     // engine spool
				if (m_fTime >= 6)
					TaxiPhase(1, "full throttle, straight to 70 km/h");
				break;

			case 1:
				throttle = 1;
				if (kmh > 70)
					TaxiPhase(2, string.Format("full LEFT rudder 2 s at %1 km/h", kmh.ToString(4, 0)));
				break;

			case 2:
				throttle = 1;
				dr = 1;
				if (since >= 2)
				{
					Log(string.Format("take-off roll, full LEFT rudder: heading change %1 deg (negative = left), now %2 km/h", m_fTaxiTurn.ToString(6, 1), kmh.ToString(4, 0)));
					Check(m_fTaxiTurn < -3, "full left rudder turns left on the take-off roll");
					TaxiPhase(3, "straight 2 s");
				}
				break;

			case 3:
				throttle = 1;
				if (since >= 2)
					TaxiPhase(4, string.Format("full RIGHT rudder 2 s at %1 km/h", kmh.ToString(4, 0)));
				break;

			case 4:
				throttle = 1;
				dr = -1;
				if (since >= 2)
				{
					Log(string.Format("take-off roll, full RIGHT rudder: heading change %1 deg (negative = left), now %2 km/h", m_fTaxiTurn.ToString(6, 1), kmh.ToString(4, 0)));
					Check(m_fTaxiTurn > 3, "full right rudder turns right on the take-off roll");
					TaxiPhase(5, "brake to taxi speed");
				}
				break;

			case 5:
				brake = 1;
				if (kmh < 12)
					TaxiPhase(6, "taxi 30 %, full LEFT rudder 6 s");
				break;

			case 6:
				throttle = 0.3;
				dr = 1;
				if (since >= 6)
				{
					Log(string.Format("taxi, full LEFT rudder: heading change %1 deg (negative = left)", m_fTaxiTurn.ToString(6, 1)));
					Check(m_fTaxiTurn < -20, "full left rudder turns left while taxiing");
					TaxiPhase(7, "straight 3 s");
				}
				break;

			case 7:
				throttle = 0.3;
				if (since >= 3)
					TaxiPhase(8, "full RIGHT rudder 6 s");
				break;

			case 8:
				throttle = 0.3;
				dr = -1;
				if (since >= 6)
				{
					Log(string.Format("taxi, full RIGHT rudder: heading change %1 deg (negative = left)", m_fTaxiTurn.ToString(6, 1)));
					Check(m_fTaxiTurn > 20, "full right rudder turns right while taxiing");
					flight.SetInputOverride(false);
					flight.SetThrottle(0);
					EndTest();
					return;
				}
				break;
		}

		flight.SetThrottle(throttle);
		flight.SetInputOverride(true, 0, 0, dr, brake);
		if (Math.Repeat(m_fTime, 0.5) < 0.01)
			Log(string.Format("taxi v %1 km/h hdg %2 rate %3 deg/s rudder %4 nose steer %5 deg wow %6 thr %7", kmh.ToString(5, 1), hdg.ToString(6, 1), rate.ToString(6, 1), dr.ToString(5, 2), steer.ToString(6, 1), flight.HasWeightOnWheels(), throttle.ToString(4, 2)));
	}

	//------------------------------------------------------------------------------------------------
	// Belly landing test
	//------------------------------------------------------------------------------------------------
	protected int m_iBellyPass;		//!< 0 = gear-down control landing, 1 = gear-up (belly) landing
	protected int m_iBellyPhase;	//!< 0 approach, 1 run-out, 2 repositioning

	//------------------------------------------------------------------------------------------------
	// Cockpit test: seat cameras (eye points for placement work) and animated get-in / get-out
	//------------------------------------------------------------------------------------------------
	protected IEntity m_Rear;

	//------------------------------------------------------------------------------------------------
	//! Gets out the way a player does: performs the seat's own get-out user action (A29_GetOutAction).
	protected void GetOutBySeatAction(ChimeraCharacter character, bool pilot)
	{
		string seat = "rear";
		if (pilot)
			seat = "pilot";

		BaseCompartmentSlot slot = GetSeat(pilot);
		A29_GetOutAction action;
		if (slot)
			action = A29_GetOutAction.Cast(slot.GetGetOutAction());

		Check(action != null, seat + ": the seat's get-out action is A29_GetOutAction");
		if (action)
		{
			action.PerformAction(m_Plane, character);
			Log(seat + " get out (seat action, teleport onto the wing)");
		}
		else
		{
			Log(seat + " get out (fallback teleport): " + character.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Gets in the way a player does: performs the seat's own get-in user action (A29_GetInAction, straight into the seat).
	protected void GetInBySeatAction(ChimeraCharacter character, bool pilot)
	{
		string seat = "rear";
		if (pilot)
			seat = "pilot";

		BaseCompartmentSlot slot = GetSeat(pilot);
		A29_GetInAction action;
		if (slot)
			action = A29_GetInAction.Cast(slot.GetGetInAction());

		Check(action != null, seat + ": the seat's get-in action is A29_GetInAction");
		if (action)
		{
			action.PerformAction(m_Plane, character);
			Log(seat + " get in (seat action, straight into the seat)");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected BaseCompartmentSlot GetSeat(bool pilot)
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Plane.FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		int n;
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (!PilotCompartmentSlot.Cast(slot))
				continue;

			if ((n == 0) == pilot)
				return slot;

			n++;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs the active camera in aircraft space (eye point, view axes, vertical FOV, screen size).
	protected void LogCamera(string tag)
	{
		CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
		if (!cam)
		{
			Log("no camera");
			return;
		}

		vector m[4];
		cam.GetWorldTransform(m);
		WorkspaceWidget ws = GetGame().GetWorkspace();
		Log(string.Format("CAMERA %1 pos %2 fwd %3 up %4 right %5 vfov %6 screen %7x%8", tag, m_Plane.CoordToLocal(m[3]), m_Plane.VectorToLocal(m[2]), m_Plane.VectorToLocal(m[1]), m_Plane.VectorToLocal(m[0]), cam.GetVerticalFOV(), ws.GetWidth(), ws.GetHeight()));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetView(IEntity character, bool thirdPerson)
	{
		CameraHandlerComponent cam = CameraHandlerComponent.Cast(character.FindComponent(CameraHandlerComponent));
		if (cam)
			cam.SetThirdPerson(thirdPerson);
	}

	//------------------------------------------------------------------------------------------------
	protected string SideOf(IEntity character)
	{
		vector local = m_Plane.CoordToLocal(character.GetOrigin());
		string side = "RIGHT";
		if (local[0] < 0)
			side = "LEFT";

		return string.Format("%1 (aircraft-local %2)", side, local);
	}

	//------------------------------------------------------------------------------------------------
	//! Logs each mounted store's bounding box in aircraft space (pylon / attachment placement work).
	protected void DumpStoreBounds()
	{
		for (int i = 0; i < 6; i++)
		{
			WeaponSlotComponent slot = GetWeaponSlot(i);
			if (!slot || !slot.GetWeaponEntity())
				continue;

			IEntity store = slot.GetWeaponEntity();
			vector mins, maxs;
			store.GetBounds(mins, maxs);
			Log(string.Format("STORE slot %1 %2 origin %3 local bounds %4 .. %5", i, FilePath.StripPath(store.GetPrefabData().GetPrefabName()), m_Plane.CoordToLocal(store.GetOrigin()), mins, maxs));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TickCockpit()
	{
		ChimeraCharacter pilot = ChimeraCharacter.Cast(m_Pilot);
		if (m_fTime >= 1 && Once("ck_fp"))
			SetView(m_Pilot, false);

		if (m_fTime >= 3 && Once("ck_pilot"))
		{
			LogCamera("pilot");
			Shot("cockpit_pilot");
			DumpStoreBounds();
		}

		// compass: card forced to 0 and 90 deg - "N" then "E" must be under the lubber mark
		A29_VisualsComponent ckVis = A29_VisualsComponent.Cast(m_Plane.FindComponent(A29_VisualsComponent));
		if (m_fTime >= 3.2 && Once("ck_compass0"))
			ckVis.SetCompassDebugHeading(0);

		if (m_fTime >= 3.6 && Once("ck_compass0_shot"))
		{
			Shot("compass_000");
			ckVis.SetCompassDebugHeading(90);
		}

		if (m_fTime >= 4.0 && Once("ck_compass90_shot"))
		{
			Shot("compass_090");
			ckVis.SetCompassDebugHeading(-1);
			Log(string.Format("real heading %1", ckVis.GetHeading()));
			// attitude indicator (item 36): 20 deg nose up -> horizon well below the symbol, more sky
			ckVis.SetAdiDebug(true, 20, 0);
		}

		if (m_fTime >= 4.25 && Once("ck_adi_pitch"))
		{
			Shot("adi_pitch_up20");
			// 30 deg right bank -> horizon turned anticlockwise (its right end up)
			ckVis.SetAdiDebug(true, 0, 30);
		}

		if (m_fTime >= 4.5 && Once("ck_adi_bank"))
		{
			Shot("adi_bank_right30");
			ckVis.SetAdiDebug(false);
			ckVis.SetLampDebugMask(1023);        // all ten lamps lit (item 37)
		}

		if (m_fTime >= 4.75 && Once("ck_lamps"))
		{
			Shot("lamps_all_on");
			ckVis.SetLampDebugMask(-1);
			// up-front panel LCD (selected weapon + ammo, replaces the screen text): guns, then rockets and bombs
			Log("LCD: " + ckVis.GetLcdText());
			Check(ckVis.GetLcdText().StartsWith("12,7 MM MG|") && ckVis.GetLcdText().Contains(" RDS"), "LCD shows the gun and its rounds");
			SelectGroup(1);
		}

		if (m_fTime >= 5.05 && Once("ck_lcd_rockets"))
		{
			Shot("lcd_rockets");
			Log("LCD: " + ckVis.GetLcdText());
			Check(ckVis.GetLcdText().StartsWith("70 MM RKT|"), "LCD shows the rockets");
			SelectGroup(2);
		}

		if (m_fTime >= 5.35 && Once("ck_lcd_bombs"))
		{
			Shot("lcd_bombs");
			Log("LCD: " + ckVis.GetLcdText());
			Check(ckVis.GetLcdText().StartsWith("MK 82 BOMB|"), "LCD shows the bombs");
			SelectGroup(0);
		}

		if (m_fTime >= 3.5 && Once("ck_rear_spawn"))
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			params.Transform[3] = m_Plane.CoordToParent(Vector(-4, 0.3, -1));
			m_Rear = GetGame().SpawnEntityPrefab(Resource.Load(PILOT), GetGame().GetWorld(), params);
		}

		ChimeraCharacter rear = ChimeraCharacter.Cast(m_Rear);
		if (m_fTime >= 4.5 && Once("ck_rear_in") && rear)
			Log("rear seat teleport in: " + rear.GetCompartmentAccessComponent().GetInVehicle(m_Plane, GetSeat(false), true, -1, ECloseDoorAfterActions.INVALID, false));

		if (m_fTime >= 5.5 && Once("ck_rear_possess") && rear)
		{
			Possess(rear);
			SetView(rear, false);
		}

		if (m_fTime >= 7.5 && Once("ck_rear_compass0"))
			ckVis.SetCompassDebugHeading(0);

		if (m_fTime >= 8 && Once("ck_rear_cam"))
		{
			LogCamera("rear");
			Shot("cockpit_rear");
			ckVis.SetCompassDebugHeading(90);
		}

		if (m_fTime >= 8.3 && Once("ck_rear_compass90"))
		{
			Shot("rear_compass_090");
			ckVis.SetCompassDebugHeading(-1);
		}

		// animated get-out / get-in, rear seat (watched in third person)
		if (m_fTime >= 8.5 && Once("ck_park"))
		{
			m_bHolding = false;
			A29_SystemsComponent offSys = A29_SystemsComponent.Cast(m_Plane.FindComponent(A29_SystemsComponent));
			if (offSys)
				offSys.SetEngineOn(false);

			Log("hold released, engine off (parking brake)");
		}

		if (m_fTime >= 9 && Once("ck_rear_out") && rear)
		{
			SetView(rear, true);
			GetOutBySeatAction(rear, false);
		}

		if (m_fTime >= 10 && Once("ck_rear_out_shot"))
			Shot("rear_getting_out");

		// the wing lift runs on a 0.2 s poll once the get-out animation ends (~5 s): wait for it, as for the pilot
		// (a fixed t=14 check raced it and read 0.42 m 33 ms before the lift, 2026-10-12)
		if (m_fTime >= 14 && rear && (m_fTime >= 16 || (!rear.GetCompartmentAccessComponent().IsGettingOut() && m_Plane.CoordToLocal(rear.GetOrigin())[1] > 1.3)) && Once("ck_rear_side"))
		{
			Log("rear seat exit side: " + SideOf(rear));
			Check(m_Plane.CoordToLocal(rear.GetOrigin())[0] < 0 && !rear.IsInVehicle(), "rear seat: get out on the left side");
			Check(m_Plane.CoordToLocal(rear.GetOrigin())[1] > 1.3, string.Format("rear seat: get out standing on the wing (height %1 m)", m_Plane.CoordToLocal(rear.GetOrigin())[1].ToString(4, 2)));
			GetInBySeatAction(rear, false);
		}

		if (m_fTime >= 14.6 && Once("ck_rear_in1"))
			Shot("rear_getting_in_1");

		if (m_fTime >= 15.4 && Once("ck_rear_in2"))
			Shot("rear_getting_in_2");

		if (m_fTime >= 16.4 && Once("ck_rear_in3"))
			Shot("rear_getting_in_3");

		if (m_fTime >= 20 && Once("ck_rear_seated") && rear)
			Check(rear.IsInVehicle() && !rear.GetCompartmentAccessComponent().IsGettingIn(), "rear seat: get-in completes");

		// pilot
		if (m_fTime >= 21 && Once("ck_pilot_out") && pilot)
		{
			Possess(pilot);
			SetView(pilot, true);
			GetOutBySeatAction(pilot, true);
		}

		if (m_fTime >= 22 && Once("ck_pilot_out_shot"))
			Shot("pilot_getting_out");

		// checked 1.5 s after the teleport exit: the spawned test pilot's AI walks off the wing a few seconds later
		// (a player stands still) - at t=30 it was 6 m in front of the aircraft (2026-10-13)
		if (m_fTime >= 22.5 && pilot && (m_fTime >= 24 || (!pilot.GetCompartmentAccessComponent().IsGettingOut() && m_Plane.CoordToLocal(pilot.GetOrigin())[1] > 1.3)) && Once("ck_pilot_side"))
		{
			Log("pilot exit side: " + SideOf(pilot));
			Check(m_Plane.CoordToLocal(pilot.GetOrigin())[0] < 0 && !pilot.IsInVehicle(), "pilot: get out on the left side");
			Check(m_Plane.CoordToLocal(pilot.GetOrigin())[1] > 1.3, string.Format("pilot: get out standing on the wing (height %1 m)", m_Plane.CoordToLocal(pilot.GetOrigin())[1].ToString(4, 2)));
			GetInBySeatAction(pilot, true);
		}

		if (m_fTime >= 26.6 && Once("ck_pilot_in1"))
			Shot("pilot_getting_in_1");

		if (m_fTime >= 27.4 && Once("ck_pilot_in2"))
			Shot("pilot_getting_in_2");

		if (m_fTime >= 28.4 && Once("ck_pilot_in3"))
			Shot("pilot_getting_in_3");

		if (m_fTime >= 32 && Once("ck_pilot_seated") && pilot)
		{
			Check(pilot.IsInVehicle() && !pilot.GetCompartmentAccessComponent().IsGettingIn(), "pilot: get-in completes");
			SetView(pilot, false);
		}

		if (m_fTime >= 34 && Once("ck_after"))
		{
			LogCamera("pilot_after");
			Shot("cockpit_pilot_after");
		}

		if (m_fTime >= 34.5 && Once("ck_end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// Performance test: top speed (thrust / drag / acceleration), roll and pitch rate, stall speed
	//------------------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	// Handling test (FIXLIST #40-#43): air start, full power, autopilot between the steps
	//------------------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	// Hinge test: Game Master camera close-ups of every moving part in fixed poses (no crew needed)
	//------------------------------------------------------------------------------------------------
	protected ref array<ref Shape> m_aMarkers = {};

	//------------------------------------------------------------------------------------------------
	//! Points the Game Master camera from eyeLocal at targetLocal (aircraft space).
	protected void SetCam(vector eyeLocal, vector targetLocal)
	{
		SCR_ManualCamera cam = SCR_CameraEditorComponent.GetCameraInstance();
		if (!cam)
		{
			Log("no editor camera");
			return;
		}

		vector eye = m_Plane.CoordToParent(eyeLocal);
		vector dir = m_Plane.CoordToParent(targetLocal) - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		cam.SetInputEnabled(false);
		cam.SetWorldTransform(m);
		cam.SetDirty(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartHinges()
	{
		GetGame().GetCallqueue().CallLater(TickHinges, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Views (eye, target) in aircraft space.
	protected void HingeView(int view)
	{
		switch (view)
		{
			case 0: SetCam(Vector(6.5, 1.0, -0.1), Vector(2.0, 0.9, -0.1)); break;      // right main gear, from the side
			case 1: SetCam(Vector(0.5, 1.3, 9.5), Vector(0, 0.9, 0)); break;           // front
			case 2: SetCam(Vector(4.0, 0.9, 3.0), Vector(0, 0.8, 3.0)); break;          // nose gear, from the side
			case 3: SetCam(Vector(3.5, 0.25, -0.6), Vector(0, 1.0, -0.6)); break;       // underside: airbrake
			case 4: SetCam(Vector(6.0, 4.5, -11.0), Vector(0, 1.5, -3.0)); break;       // rear three-quarter: surfaces
			case 5: SetCam(Vector(-6.0, 4.5, -11.0), Vector(0, 1.5, -3.0)); break;      // rear three-quarter, left
			case 6: SetCam(Vector(-2.6, 0.35, 2.3), Vector(1.5, 0.9, 2.5)); break;      // nose-gear door, from low left (centre ray passes under the door: no tooltip)
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TickHinges()
	{
		m_fTime += 0.25;
		if (!m_Plane)
		{
			EndTest();
			return;
		}

		A29_SystemsComponent sys = A29_SystemsComponent.Cast(m_Plane.FindComponent(A29_SystemsComponent));
		A29_VisualsComponent vis = A29_VisualsComponent.Cast(m_Plane.FindComponent(A29_VisualsComponent));
		// (time, action): views 0-3 with the gear down, gear up + landing flaps + airbrake, views again,
		// then every control surface at +20 and -20 deg from both rear quarters
		if (m_fTime >= 1 && Once("h_v0")) HingeView(0);
		if (m_fTime >= 2 && Once("h_s0")) { Shot("gear_down_side"); HingeView(1); }
		if (m_fTime >= 3 && Once("h_s1")) { Shot("gear_down_front"); HingeView(2); }
		if (m_fTime >= 4 && Once("h_s2")) { Shot("nose_gear_down"); HingeView(3); }
		if (m_fTime >= 5 && Once("h_s3")) { Shot("underside_airbrake_in"); HingeView(6); }
		if (m_fTime >= 6 && Once("h_s3b"))
		{
			Shot("nose_door_open");
			sys.SetSystemsState(false, 2, true);
			Log("gear up, landing flaps, airbrake out");
		}

		if (m_fTime >= 13 && Once("h_v0b")) HingeView(0);
		if (m_fTime >= 14 && Once("h_s4")) { Shot("gear_up_side"); HingeView(1); }
		if (m_fTime >= 15 && Once("h_s5")) { Shot("gear_up_front"); HingeView(2); }
		if (m_fTime >= 16 && Once("h_s6")) { Shot("nose_gear_up"); HingeView(3); }
		if (m_fTime >= 17 && Once("h_s7")) { Shot("underside_airbrake_out"); HingeView(6); }
		if (m_fTime >= 18 && Once("h_s7b"))
		{
			Shot("nose_door_closed");
			sys.SetSystemsState(true, 0, false);
			vis.SetHingeDebugAngle(20);
			HingeView(4);
		}

		if (m_fTime >= 19 && Once("h_s8")) { Shot("surfaces_plus20_right"); HingeView(5); }
		if (m_fTime >= 20 && Once("h_s9")) { Shot("surfaces_plus20_left"); vis.SetHingeDebugAngle(-20); HingeView(4); }
		if (m_fTime >= 21 && Once("h_s10")) { Shot("surfaces_minus20_right"); HingeView(5); }
		if (m_fTime >= 22 && Once("h_s11"))
		{
			Shot("surfaces_minus20_left");
			vis.SetHingeDebugAngle(0);
		}

		if (m_fTime >= 23 && Once("h_end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	// Propeller animation test
	//------------------------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	// Rearm test
	//------------------------------------------------------------------------------------------------
	protected IEntity m_Crew;
	protected IEntity m_Truck;
	protected SCR_ResourceContainer m_Supplies;

	//------------------------------------------------------------------------------------------------
	protected void StartRearm()
	{
		Possess(m_Crew);
		DumpSlots();
		GetGame().GetCallqueue().CallLater(TickRearm, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected WeaponSlotComponent GetWeaponSlot(int index)
	{
		IEntity hp = GetHardpoints();
		if (!hp)
			return null;

		array<Managed> comps = {};
		hp.FindComponents(WeaponSlotComponent, comps);
		foreach (Managed m : comps)
		{
			WeaponSlotComponent slot = WeaponSlotComponent.Cast(m);
			if (slot.GetWeaponSlotIndex() == index)
				return slot;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Ammunition in a weapon slot (rounds or loaded tubes), -1 if the slot is empty.
	protected int SlotAmmo(int index)
	{
		WeaponSlotComponent slot = GetWeaponSlot(index);
		if (!slot || !slot.GetWeaponEntity())
			return -1;

		array<BaseMuzzleComponent> muzzles = {};
		slot.GetMuzzlesList(muzzles);
		if (muzzles.IsEmpty() || !muzzles[0])
			return -1;

		// guns: rounds in the belt (the muzzle count includes the chambered round)
		BaseMagazineComponent mag = muzzles[0].GetMagazine();
		if (mag && !RocketEjectorMuzzleComponent.Cast(muzzles[0]))
			return mag.GetAmmoCount();

		return muzzles[0].GetAmmoCount();
	}

	//------------------------------------------------------------------------------------------------
	//! Empties every station as if the stores had been fired (firing on the ground would hit the aircraft).
	protected void ExpendAll()
	{
		for (int i = 0; i < 6; i++)
		{
			WeaponSlotComponent slot = GetWeaponSlot(i);
			if (!slot)
				continue;

			array<BaseMuzzleComponent> muzzles = {};
			slot.GetMuzzlesList(muzzles);
			foreach (BaseMuzzleComponent muzzle : muzzles)
			{
				RocketEjectorMuzzleComponent rockets = RocketEjectorMuzzleComponent.Cast(muzzle);
				if (rockets)
				{
					for (int b = 0, n = rockets.GetBarrelsCount(); b < n; b++)
					{
						if (!rockets.CanReloadBarrel(b))
							rockets.UnloadBarrel(b);
					}

					continue;
				}

				BaseMagazineComponent mag = muzzle.GetMagazine();
				if (mag)
					mag.SetAmmoCount(0);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CollectActions(IEntity owner, notnull array<BaseUserAction> actions)
	{
		if (!owner)
			return;

		ActionsManagerComponent am = ActionsManagerComponent.Cast(owner.FindComponent(ActionsManagerComponent));
		if (!am)
			return;

		array<BaseUserAction> list = {};
		am.GetActionsList(list);
		foreach (BaseUserAction a : list)
		{
			if (SCR_BaseUseSupportStationAction.Cast(a))
				actions.Insert(a);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Support-station actions of the given type on the hardpoint carrier and the mounted stores,
	//! optionally only those serving weapon slot slotIndex.
	protected array<BaseUserAction> StationActions(typename type, int slotIndex = -1)
	{
		array<BaseUserAction> all = {};
		CollectActions(GetHardpoints(), all);
		for (int i = 0; i < 6; i++)
		{
			WeaponSlotComponent slot = GetWeaponSlot(i);
			if (slot)
				CollectActions(slot.GetWeaponEntity(), all);
		}

		array<BaseUserAction> result = {};
		foreach (BaseUserAction a : all)
		{
			if (!a.IsInherited(type))
				continue;

			if (slotIndex >= 0 && SlotOfAction(a) != slotIndex)
				continue;

			result.Insert(a);
		}

		return result;
	}

	//------------------------------------------------------------------------------------------------
	protected int SlotOfAction(BaseUserAction a)
	{
		SCR_RefundPylonSupportStationAction refund = SCR_RefundPylonSupportStationAction.Cast(a);
		if (refund)
			return refund.GetPylonIndex();

		SCR_AttachPylonSupportStationAction attach = SCR_AttachPylonSupportStationAction.Cast(a);
		if (attach)
		{
			if (attach.GetLinkedWeaponSlot())
				return attach.GetLinkedWeaponSlot().GetWeaponSlotIndex();

			return -1;
		}

		SCR_ResupplyTurretBeltSupportStationAction belt = SCR_ResupplyTurretBeltSupportStationAction.Cast(a);
		if (belt)
		{
			for (int i = 0; i < 2; i++)
			{
				WeaponSlotComponent slot = GetWeaponSlot(i);
				array<BaseMuzzleComponent> muzzles = {};
				if (slot)
					slot.GetMuzzlesList(muzzles);

				if (!muzzles.IsEmpty() && muzzles[0] && muzzles[0].GetMagazine() == belt.GetCurrentMagazine())
					return i;
			}

			return -1;
		}

		// store-mounted actions (rocket / bomb resupply): the owner is the store in the slot
		for (int j = 0; j < 6; j++)
		{
			WeaponSlotComponent storeSlot = GetWeaponSlot(j);
			if (storeSlot && storeSlot.GetWeaponEntity() && storeSlot.GetWeaponEntity() == a.GetOwner())
				return j;
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! Performs a support-station action the way the server does when a player uses it.
	//! \return the reason it could not be performed afterwards (ESupportStationReasonInvalid), -1 if it still can
	protected int Perform(BaseUserAction a)
	{
		ScriptedUserAction sa = ScriptedUserAction.Cast(a);
		SCR_BaseUseSupportStationAction station = SCR_BaseUseSupportStationAction.Cast(a);
		if (!sa || !station)
			return -2;

		sa.PerformAction(a.GetOwner(), m_Crew);
		ESupportStationReasonInvalid reason;
		if (station.CanPerform(reason))
			return -1;

		return reason;
	}

	//------------------------------------------------------------------------------------------------
	protected string ReasonName(int reason)
	{
		if (reason == -1)
			return "ok";

		if (reason == -2)
			return "not a support-station action";

		if (reason == -3)
			return "action not found";

		return typename.EnumToString(ESupportStationReasonInvalid, reason);
	}

	//------------------------------------------------------------------------------------------------
	//! Repeats the action (as holding the action key does) until the slot is full or it stops working.
	protected void Refill(typename type, int slotIndex, int full, string what)
	{
		array<BaseUserAction> actions = StationActions(type, slotIndex);
		if (actions.IsEmpty())
		{
			Check(false, string.Format("%1: no %2 action found for slot %3", what, type.ToString(), slotIndex));
			return;
		}

		int before = SlotAmmo(slotIndex);
		float suppliesBefore = SuppliesLeft();
		int uses;
		int reason = -1;
		while (SlotAmmo(slotIndex) < full && uses < 40)
		{
			int ammo = SlotAmmo(slotIndex);
			reason = Perform(actions[0]);
			uses++;
			if (SlotAmmo(slotIndex) == ammo)
				break;
		}

		int after = SlotAmmo(slotIndex);
		Log(string.Format("%1: '%2' used %3x, ammo %4 -> %5 (state: %6), supplies %7 -> %8", what, actions[0].GetActionName(), uses, before, after, ReasonName(reason), suppliesBefore, SuppliesLeft()));
		Check(after == full, string.Format("%1 refilled to %2 (got %3)", what, full, after));
	}

	//------------------------------------------------------------------------------------------------
	protected float SuppliesLeft()
	{
		if (!m_Supplies)
			return -1;

		return m_Supplies.GetResourceValue();
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_VehicleWeaponSupportStationComponent FindStation(IEntity e)
	{
		if (!e)
			return null;

		SCR_VehicleWeaponSupportStationComponent station = SCR_VehicleWeaponSupportStationComponent.Cast(e.FindComponent(SCR_VehicleWeaponSupportStationComponent));
		if (station)
			return station;

		IEntity child = e.GetChildren();
		while (child)
		{
			station = FindStation(child);
			if (station)
				return station;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected string SlotPrefab(int index)
	{
		WeaponSlotComponent slot = GetWeaponSlot(index);
		if (!slot || !slot.GetWeaponEntity() || !slot.GetWeaponEntity().GetPrefabData())
			return "empty";

		return FilePath.StripPath(slot.GetWeaponEntity().GetPrefabData().GetPrefabName());
	}

	//------------------------------------------------------------------------------------------------
	protected void RefundOrAttach(typename type, int idx, bool expectEmpty)
	{
		bool wasEmpty = SlotPrefab(idx) == "empty";
		array<BaseUserAction> actions = StationActions(type, idx);
		float sup = SuppliesLeft();
		int reason = -3;
		string name = "none";
		if (!actions.IsEmpty())
		{
			name = actions[0].GetActionName();
			reason = Perform(actions[0]);
		}

		Log(string.Format("pylon %1 '%2': %3, slot now %4, supplies %5 -> %6", idx, name, ReasonName(reason), SlotPrefab(idx), sup, SuppliesLeft()));
		if (expectEmpty)
			Check(SlotPrefab(idx) == "empty", string.Format("pylon %1 store removed by the refund action", idx));
		else
			Check(wasEmpty && SlotPrefab(idx) != "empty", string.Format("pylon %1 store attached to the empty pylon by the attach action (%2)", idx, SlotPrefab(idx)));
	}

	//------------------------------------------------------------------------------------------------
	protected void TickRearm()
	{
		m_fTime += 0.25;
		if (!m_Plane)
		{
			Log("plane gone");
			EndTest();
			return;
		}

		if (m_fTime >= 1 && Once("expend"))
		{
			Log("loaded " + AmmoReport());
			ExpendAll();
			Log("stores expended " + AmmoReport());
			bool empty = true;
			for (int i = 0; i < 6; i++)
			{
				if (SlotAmmo(i) != 0)
					empty = false;
			}

			Check(empty, "all six stations empty before rearming");
		}

		if (m_fTime >= 2 && Once("nostation"))
		{
			// without a support station nearby the action must be refused
			array<BaseUserAction> belts = StationActions(SCR_ResupplyTurretBeltSupportStationAction, 0);
			if (belts.IsEmpty())
			{
				Check(false, "left M3P belt resupply action exists");
			}
			else
			{
				int reason = Perform(belts[0]);
				Log("belt refill without a support station: " + ReasonName(reason) + ", ammo " + SlotAmmo(0));
				Check(SlotAmmo(0) == 0, "rearming is refused without a support station");
			}
		}

		if (m_fTime >= 2.5 && Once("truck"))
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.DirectionAndUpMatrix(m_vSpawn[2], vector.Up, params.Transform);
			params.Transform[3] = m_vSpawn[3] + m_vSpawn[2] * 13 + vector.Up * 0.5;
			m_Truck = GetGame().SpawnEntityPrefab(Resource.Load(AMMO_TRUCK), GetGame().GetWorld(), params);
			Log("US ammo truck spawned " + (m_Truck != null));
		}

		if (m_fTime >= 4 && Once("park"))
		{
			// park so the station centre (rear of the cargo box) is 7.5 m ahead of the aircraft origin
			SCR_VehicleWeaponSupportStationComponent firstStation = FindStation(m_Truck);
			Check(firstStation != null, "ammo truck has a vehicle-weapon support station");
			if (!firstStation)
			{
				EndTest();
				return;
			}

			// relative to where the aircraft is now (it may have settled or rolled since it was spawned)
			Log(string.Format("aircraft moved %1 m since spawn", vector.Distance(m_Plane.GetOrigin(), m_vSpawn[3]).ToString(5, 2)));
			vector shift = m_Plane.CoordToParent(Vector(0, 0, 7.5)) - firstStation.GetPosition();
			shift[1] = 0;
			Log(string.Format("station at aircraft-local %1, range %2 - respawning the truck shifted by %3", m_Plane.CoordToLocal(firstStation.GetPosition()), firstStation.GetRange(), shift));
			EntitySpawnParams params2 = new EntitySpawnParams();
			params2.TransformMode = ETransformMode.WORLD;
			m_Truck.GetWorldTransform(params2.Transform);
			params2.Transform[3] = params2.Transform[3] + shift;
			SCR_EntityHelper.DeleteEntityAndChildren(m_Truck);
			m_Truck = GetGame().SpawnEntityPrefab(Resource.Load(AMMO_TRUCK), GetGame().GetWorld(), params2);
		}

		if (m_fTime >= 6 && Once("station"))
		{
			SCR_VehicleWeaponSupportStationComponent station = FindStation(m_Truck);
			if (!station)
			{
				Check(false, "respawned ammo truck has a vehicle-weapon support station");
				EndTest();
				return;
			}

			Log(string.Format("station at aircraft-local %1, range %2, manager %3, aircraft moved %4 m since spawn", m_Plane.CoordToLocal(station.GetPosition()), station.GetRange(), SCR_SupportStationManagerComponent.GetInstance() != null, vector.Distance(m_Plane.GetOrigin(), m_vSpawn[3]).ToString(5, 2)));
			vector mins, maxs;
			GetHardpoints().GetBounds(mins, maxs);
			Log(string.Format("hardpoint bounds %1 .. %2", mins, maxs));

			// the station's own verdict for each action (the action only reports NOT_IN_RANGE when none is valid)
			array<BaseUserAction> all = {};
			CollectActions(GetHardpoints(), all);
			for (int s = 0; s < 6; s++)
			{
				WeaponSlotComponent ws = GetWeaponSlot(s);
				if (ws)
					CollectActions(ws.GetWeaponEntity(), all);
			}

			foreach (BaseUserAction a : all)
			{
				SCR_BaseUseSupportStationAction sa = SCR_BaseUseSupportStationAction.Cast(a);
				ESupportStationReasonInvalid why;
				int cost;
				bool valid = station.IsValid(a.GetOwner(), m_Crew, sa, sa.GetWorldPositionAction(), why, cost);
				Log(string.Format("station verdict '%1' (slot %2): valid %3 reason %4 range %5 dist %6", a.GetActionName(), SlotOfAction(a), valid, typename.EnumToString(ESupportStationReasonInvalid, why), station.IsInRange(a.GetOwner(), sa.GetWorldPositionAction()), vector.Distance(station.GetPosition(), sa.GetWorldPositionAction())));
			}

			SCR_ResourceComponent res = SCR_ResourceComponent.Cast(station.GetOwner().FindComponent(SCR_ResourceComponent));
			if (res)
			{
				m_Supplies = res.GetContainer(EResourceType.SUPPLIES);
				Log("supplies enabled " + res.IsResourceTypeEnabled());
			}

			if (m_Supplies)
			{
				m_Supplies.SetResourceValue(m_Supplies.GetMaxResourceValue());
				Log(string.Format("truck supplies %1 / %2", m_Supplies.GetResourceValue(), m_Supplies.GetMaxResourceValue()));
			}
		}

		// stores can only be removed while empty (vanilla refuses with rounds still loaded), so swap the
		// empty left pod and left rack first, then reload everything; the truck has settled by then
		if (m_fTime >= 8 && Once("refund"))
		{
			Shot("rearm_setup");
			RefundOrAttach(SCR_RefundPylonSupportStationAction, 2, true);
			RefundOrAttach(SCR_RefundPylonSupportStationAction, 4, true);
		}

		if (m_fTime >= 9 && Once("attach"))
		{
			RefundOrAttach(SCR_AttachPylonSupportStationAction, 2, false);
			RefundOrAttach(SCR_AttachPylonSupportStationAction, 4, false);
		}

		// the new store's own resupply action initialises a moment after it is spawned
		if (m_fTime >= 11 && Once("rockets"))
		{
			Refill(SCR_ResupplyRocketPodSupportStationAction, 2, 7, "re-attached left M260 pod");
			Refill(SCR_ResupplyRocketPodSupportStationAction, 3, 7, "right M260 pod");
			Refill(SCR_ResupplyRocketPodSupportStationAction, 4, 1, "re-attached left Mk 82 rack");
			Refill(SCR_ResupplyRocketPodSupportStationAction, 5, 1, "right Mk 82 rack");
		}

		if (m_fTime >= 12 && Once("guns"))
		{
			Refill(SCR_ResupplyTurretBeltSupportStationAction, 0, 250, "left M3P belt");
			Refill(SCR_ResupplyTurretBeltSupportStationAction, 1, 250, "right M3P belt");
			Log("final " + AmmoReport());
		}

		if (m_fTime >= 15 && Once("drift"))
			Check(vector.Distance(m_Plane.GetOrigin(), m_vSpawn[3]) < 1, string.Format("parked aircraft stays put (moved %1 m)", vector.Distance(m_Plane.GetOrigin(), m_vSpawn[3])));

		if (m_fTime >= 15 && Once("shotend"))
			Shot("rearm_done");

		if (m_fTime >= 16 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		GetGame().GetCallqueue().Remove(TickRearm);
		GetGame().GetCallqueue().Remove(TickHinges);
		m_bHolding = false;
		Log(string.Format("TEST COMPLETE mode=%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("a29testkeep"))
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
		if (System.IsCLIParam("a29test") && !System.IsConsoleApp())
			A29_AutoTest.Start();
	}
}
