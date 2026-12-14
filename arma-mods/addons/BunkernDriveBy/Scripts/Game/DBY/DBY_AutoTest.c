//! Automated in-game test of the drive-by prototype (gated: runs only with -dbytest, never on servers).
//! Mode (none) = prototype: an M151A2 on the Arland runway, a USSR AT soldier (AK + RPG-7 + grenades) possessed in
//! the rear cargo seat, an AI rifleman in the front cargo seat. Steps: seated baseline -> rifle raise / aim right /
//! ADS / fire -> RPG raise + fire with a soldier in the backblast -> release -> get out (no stuck state) -> grenade.
//! Logs "[DBY]" lines with PASS/FAIL, ends with "TEST COMPLETE ... failures=N" and closes the game unless
//! -dbytestkeep is given. Screenshots: <profile>\profile\DBY_<n>_<tag>.bmp.
class DBY_AutoTest
{
	static const ResourceName VEHICLE = "{F649585ABB3706C4}Prefabs/Vehicles/Wheeled/M151A2/M151A2.et";
	//! roofed sedan - the user's reference vehicle from 2026-10-17 ("if it works there it works everywhere")
	static const ResourceName SEDAN = "{54C3CC22DEBD57BE}Prefabs/Vehicles/Wheeled/S105/S105_beige.et";
	static const ResourceName HELI = "{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et";
	static const ResourceName SHOOTER = "{1C78331E156A3D65}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_AT.et";
	static const ResourceName RIFLEMAN = "{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et";
	//! USSR AT soldier with the engine's "Automatic linking" on (physically rides on what he stands on) - run 9
	static const ResourceName SHOOTER_LINKING = "{3B1E6249A6BFE8E4}Prefabs/Test/DBY_TestShooter_AT.et";

	protected static ref DBY_AutoTest s_Instance;

	protected string m_sMode;
	protected IEntity m_Vehicle;
	protected IEntity m_Shooter;
	protected IEntity m_Passenger;
	protected IEntity m_Victim;
	protected IEntity m_Grenade;
	protected vector m_vGrenadeStart;
	protected CameraBase m_ScriptCam;
	protected CameraBase m_PrevCam;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected int m_iBoardTries;
	protected int m_iAmmoBefore;
	protected float m_fVictimHealth;
	protected ref array<string> m_aDone = {};
	protected ref array<vector> m_aRunwayMarks = {};

	// -dbytest=firing
	protected BaseCompartmentSlot m_ShooterSeat;
	protected vector m_vSpotLocal;			//!< firing spot (the seat's passenger point) in vehicle space
	protected vector m_vRunDir;				//!< runway heading
	protected vector m_vBeforeMove;
	protected float m_fDriveTime;
	protected float m_fMaxOffset;
	protected float m_fHpVehicle;			//!< rules test: health before a burst
	protected float m_fHpCrew;
	protected float m_fHpVictim;			//!< ordnance test
	protected float m_fHpShooter;
	protected string m_sHeldAction;
	protected IEntity m_Vehicle2;			//!< sync test: the "remote" sedan
	protected int m_iSyncSeat;
	protected bool m_bSawRagdoll;			//!< jumpoff test
	protected int m_iSyncMgr;
	protected bool m_bFly;					//!< heli test: scripted flight running
	protected float m_fFlyTime;
	protected float m_fFlyLast;
	protected float m_fFlyYaw;				//!< heading (rad) the flight steers to
	protected float m_fGroundY;				//!< terrain height under the start point
	protected vector m_vFlyVel;				//!< heli test: current commanded velocity (ramped)
	protected float m_fHeliSide = 90;		//!< heli test: aim yaw out of his door (+90 right, -90 left)
	protected float m_fLastTrackLog;
	protected bool m_bFell;
	protected bool m_bFollowCam;
	protected int m_iC2Step;
	protected IEntity m_Dummy;
	protected EntityID m_DummyId;
	protected EntityID m_PassengerId;
	protected vector m_vCarryLocal;			//!< carried shooter: position held in vehicle space
	protected float m_fCarryYaw;
	protected bool m_bCarry;
	protected int m_iCarryMode;				//!< 1 = SetWorldTransform (run 4: undone), 2 = Teleport
	protected bool m_bCarryVelocity;		//!< carry also gives the character the vehicle's point velocity
	protected bool m_bResetNoFire;			//!< after each carry step: SetWeaponNoFireTime(0)
	protected bool m_bSpotOnFloor;			//!< firing spot on the floor in front of the seat instead of on the cushion
	protected string m_sInjectAction;		//!< -dbytest=real: action pressed for a few frames (the player's real key route)
	protected int m_iInjectFrames;
	protected float m_fGroundedAt = -1;
	protected bool m_bSafetyCleared;		//!< SetSafety(false, true) done once (a second call toggles it back on)
	// -dbytest=keys: how often each action fired on a REAL key press (send_keys_on_marker.ps1)
	protected int m_iKeyToggle;
	protected int m_iKeyGroupInvite;
	protected int m_iKeyCompass;
	protected int m_iKeyBinoculars;
	protected int m_iKeySelectAction;
	protected int m_iKeyGetOut;
	protected bool m_bInjectFire;			//!< hold the player's real "CharacterFire" input
	protected bool m_bForceMove;			//!< attached: switch the fall command back to the move command
	protected int m_iForcedMoves;
	protected float m_fStraightTime = 8;
	protected float m_fSlalomTime = 6;

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("dbytest", mode);
		s_Instance = new DBY_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[DBY] scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Begin, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[DBY] t=%1 %2", m_fTime.ToString(5, 2), msg);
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
		string path = string.Format("$profile:DBY_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	protected void Begin()
	{
		BaseWorld world = GetGame().GetWorld();
		vector fwd;
		vector pos;
		vector rwStart, rwDir;
		if (FindRunway(world, rwStart, rwDir))
		{
			fwd = rwDir;
			pos = rwStart;
		}
		else
		{
			vector cam[4];
			world.GetCurrentCamera(cam);
			fwd = cam[2];
			fwd[1] = 0;
			fwd.Normalize();
			if (fwd.LengthSq() < 0.1)
				fwd = vector.Forward;
			pos = cam[3] + fwd * 40;
		}

		m_vRunDir = fwd;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, params.Transform);
		params.Transform[3] = GroundAt(pos);
		ResourceName vehicleRes = VEHICLE;
		if (m_sMode == "sedan" || m_sMode == "manualsedan" || m_sMode == "sync" || m_sMode == "rpgsedan" || m_sMode == "gren2" || m_sMode == "gren3" || m_sMode == "sedancol" || m_sMode == "sedanpose" || m_sMode == "sedanhull" || m_sMode == "sedanbox" || m_sMode == "sedanplate")
			vehicleRes = SEDAN;
		if (m_sMode == "heli" || m_sMode == "helidoor")
			vehicleRes = HELI;
		m_Vehicle = GetGame().SpawnEntityPrefab(Resource.Load(vehicleRes), world, params);
		Check(m_Vehicle != null, "vehicle spawned");
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		Log("vehicle at " + m_Vehicle.GetOrigin().ToString());
		params.Transform[3] = GroundAt(pos + params.Transform[0] * 4);
		ResourceName shooterRes = SHOOTER;
		if (m_sMode == "link" || m_sMode == "linkfire")
			shooterRes = SHOOTER_LINKING;
		m_Shooter = GetGame().SpawnEntityPrefab(Resource.Load(shooterRes), world, params);
		params.Transform[3] = GroundAt(pos + params.Transform[0] * 6);
		m_Passenger = GetGame().SpawnEntityPrefab(Resource.Load(RIFLEMAN), world, params);
		Check(m_Shooter != null && m_Passenger != null, "shooter and passenger spawned");
		GetGame().GetCallqueue().CallLater(Board, 1500);
	}

	//------------------------------------------------------------------------------------------------
	//! Shooter -> last cargo seat (rear), AI rifleman -> first cargo seat. Retries while the vehicle settles.
	protected void Board()
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		ChimeraCharacter passenger = ChimeraCharacter.Cast(m_Passenger);
		if (!mgr || !shooter || !passenger)
		{
			Check(false, "compartment manager and characters exist");
			EndTest();
			return;
		}

		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		array<BaseCompartmentSlot> cargo = {};
		foreach (int i, BaseCompartmentSlot slot : slots)
		{
			if (m_iBoardTries == 0)
				Log(string.Format("compartment %1 type %2 %3", i, typename.EnumToString(ECompartmentType, slot.GetType()), slot.Type().ToString()));
			if (slot.GetType() == ECompartmentType.CARGO)
				cargo.Insert(slot);
		}

		if (cargo.Count() < 2)
		{
			Check(false, "vehicle has 2 cargo seats");
			EndTest();
			return;
		}

		bool okShooter = shooter.IsInVehicle() || shooter.GetCompartmentAccessComponent().GetInVehicle(m_Vehicle, cargo[cargo.Count() - 1], true, -1, ECloseDoorAfterActions.INVALID, false);
		bool okPassenger = passenger.IsInVehicle() || passenger.GetCompartmentAccessComponent().GetInVehicle(m_Vehicle, cargo[0], true, -1, ECloseDoorAfterActions.INVALID, false);
		if ((!okShooter || !okPassenger) && m_iBoardTries < 10)
		{
			m_iBoardTries++;
			GetGame().GetCallqueue().CallLater(Board, 500);
			return;
		}

		Check(okShooter, "shooter boards the rear cargo seat");
		Check(okPassenger, "AI rifleman boards the front cargo seat");
		Possess(m_Shooter);
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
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
	protected SCR_CharacterControllerComponent Ctrl()
	{
		ChimeraCharacter c = ChimeraCharacter.Cast(m_Shooter);
		if (!c)
			return null;

		return SCR_CharacterControllerComponent.Cast(c.GetCharacterController());
	}

	//------------------------------------------------------------------------------------------------
	protected bool ShooterAlive()
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		return ctrl && ctrl.GetLifeState() == ECharacterLifeState.ALIVE;
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fTime += 0.25;
		if (m_sMode == "firing")
		{
			TickFiring(Ctrl());
			return;
		}

		if (m_sMode == "fire")
		{
			TickFireIsolation(Ctrl());
			return;
		}

		if (m_sMode == "linkfire")
		{
			TickLinkFire(Ctrl());
			return;
		}

		if (m_sMode == "real" || m_sMode == "sedan" || m_sMode == "sway")
		{
			TickReal(Ctrl());
			return;
		}

		if (m_sMode == "bind")
		{
			TickBind(Ctrl());
			return;
		}

		if (m_sMode == "rules")
		{
			TickRules(Ctrl());
			return;
		}

		if (m_sMode == "sync")
		{
			TickSync(Ctrl());
			return;
		}

		if (m_sMode == "heli" || m_sMode == "helidoor")
		{
			TickHeli(Ctrl());
			return;
		}

		if (m_sMode == "menu")
		{
			TickMenu();
			return;
		}

		if (m_sMode == "manual" || m_sMode == "manualsedan")
		{
			TickManual();
			return;
		}

		if (m_sMode == "walkfire")
		{
			TickWalk(Ctrl());
			return;
		}

		if (m_sMode == "jumpoff")
		{
			TickJumpOff(Ctrl());
			return;
		}

		if (m_sMode == "rpg" || m_sMode == "rpgsedan" || m_sMode == "gren2" || m_sMode == "gren3")
		{
			TickOrdnance(Ctrl());
			return;
		}

		if (m_sMode == "keys")
		{
			TickKeys(Ctrl());
			return;
		}

		if (m_sMode == "sedancol")
		{
			TickSedanCollision(Ctrl());
			return;
		}

		if (m_sMode == "sedanpose")
		{
			TickSedanPose(Ctrl());
			return;
		}

		if (m_sMode == "sedanhull")
		{
			TickSedanHull(Ctrl());
			return;
		}

		if (m_sMode == "sedanbox" || m_sMode == "sedanplate")
		{
			TickSedanBox(Ctrl());
			return;
		}

		if (m_sMode == "carry" || m_sMode == "carry2" || m_sMode == "carry3" || m_sMode == "link" || m_sMode == "link2" || m_sMode == "movefire")
		{
			TickCarry(Ctrl());
			return;
		}

		SCR_CharacterControllerComponent ctrl = Ctrl();
		if (!m_Vehicle || !ctrl)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		if (m_sMode == "equip")
		{
			TickEquip(ctrl);
			return;
		}

		// ---- seated baseline
		if (m_fTime >= 2 && Once("baseline"))
		{
			LogState("baseline");
			Shot("seated_baseline_fp");
		}

		// ---- rifle
		if (m_fTime >= 3 && Once("rifle_on"))
		{
			Check(SelectType(EWeaponType.WT_RIFLE), "rifle selected (or already current)");
			ctrl.DBY_SetActive(true);
		}

		if (m_fTime >= 5 && Once("rifle_raised"))
		{
			LogState("rifle raised, natural aim");
			Check(ctrl.IsWeaponRaised(), "rifle raised in the cargo seat");
			Shot("rifle_raised_fp");
			ctrl.DBY_SetAim(true, AimSide(90, 0));
		}

		if (m_fTime >= 6.5 && Once("rifle_aimed"))
		{
			LogState("rifle aim override 90 deg");
			Shot("rifle_aim90_fp");
			ExtCam(4, 2.5, 0.8);
		}

		if (m_fTime >= 7.25 && Once("rifle_ext"))
			Shot("rifle_aim90_ext");

		if (m_fTime >= 7.5 && Once("rifle_ads"))
		{
			RestoreCam();
			ctrl.DBY_SetADS(true);
		}

		if (m_fTime >= 9 && Once("rifle_ads_log"))
		{
			LogState("rifle ADS");
			Shot("rifle_ads_fp");
			m_iAmmoBefore = Ammo();
			MuzzleTrace("rifle");
			ctrl.DBY_SetFire(true);
		}

		if (m_fTime >= 9.75 && Once("rifle_fire_shot"))
			Shot("rifle_firing_fp");

		if (m_fTime >= 10.5 && Once("rifle_fire_off"))
			ctrl.DBY_SetFire(false);

		if (m_fTime >= 11.5 && Once("rifle_fire_log"))
		{
			int ammo = Ammo();
			Log(string.Format("rifle ammo %1 -> %2", m_iAmmoBefore, ammo));
			Check(ammo >= 0 && ammo < m_iAmmoBefore, "rifle fired from the seat (ammo used)");
			ctrl.DBY_SetADS(false);
		}

		// ---- RPG
		if (m_fTime >= 12 && Once("rpg_select"))
			Check(SelectType(EWeaponType.WT_ROCKETLAUNCHER), "launcher selected");

		if (m_fTime >= 15 && Once("rpg_check_ammo"))
		{
			LogState("RPG selected");
			if (Ammo() == 0)
			{
				Log("launcher empty - reloading");
				ctrl.ReloadWeapon();
			}
		}

		if (m_fTime >= 20 && Once("rpg_raised"))
		{
			LogState("RPG raised");
			Check(CurrentType() == EWeaponType.WT_ROCKETLAUNCHER, "RPG is the current weapon");
			Check(ctrl.IsWeaponRaised(), "RPG raised in the cargo seat");
			SpawnVictimBehindMuzzle();
			Shot("rpg_raised_fp");
			ExtCam(-4, 3, 1.2);
		}

		if (m_fTime >= 20.75 && Once("rpg_ext"))
			Shot("rpg_raised_ext");

		if (m_fTime >= 21.5 && Once("rpg_fire"))
		{
			m_iAmmoBefore = Ammo();
			m_fVictimHealth = Health(m_Victim);
			LogHealth("before RPG");
			MuzzleTrace("rpg");
			ctrl.DBY_SetFire(true);
		}

		if (m_fTime >= 21.75 && Once("rpg_fire_shot"))
			Shot("rpg_firing_ext");

		if (m_fTime >= 23 && Once("rpg_fire_off"))
		{
			ctrl.DBY_SetFire(false);
			RestoreCam();
		}

		if (m_fTime >= 25 && Once("rpg_log"))
		{
			int rockets = Ammo();
			Log(string.Format("RPG ammo %1 -> %2", m_iAmmoBefore, rockets));
			Check(m_iAmmoBefore > 0 && rockets < m_iAmmoBefore, "RPG fired from the seat");
			LogHealth("after RPG");
			Check(m_Victim && Health(m_Victim) < m_fVictimHealth, "soldier in the backblast took damage");
		}

		// ---- release + get out (no stuck state)
		if (m_fTime >= 26 && Once("release"))
		{
			ctrl.DBY_SetActive(false);
			SelectType(EWeaponType.WT_RIFLE);
		}

		if (m_fTime >= 28 && Once("released_log"))
		{
			LogState("released");
			Check(!ctrl.IsWeaponRaised(), "weapon lowered after release");
			Shot("released_fp");
		}

		if (m_fTime >= 29 && Once("getout") && ShooterAlive())
		{
			ChimeraCharacter c = ChimeraCharacter.Cast(m_Shooter);
			bool ok = c.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false);
			Log("get out requested: " + ok);
		}

		if (m_fTime >= 34 && Once("getout_log") && ShooterAlive())
		{
			ChimeraCharacter c2 = ChimeraCharacter.Cast(m_Shooter);
			Check(!c2.IsInVehicle(), "shooter got out after drive-by (not stuck)");
			float h = m_Shooter.GetOrigin()[1] - GetGame().GetWorld().GetSurfaceY(m_Shooter.GetOrigin()[0], m_Shooter.GetOrigin()[2]);
			Log(string.Format("shooter height above terrain %1, parent %2", h, m_Shooter.GetParent()));
			Check(m_Shooter.GetParent() == null, "shooter not attached to the vehicle after get out");
			// back in for the grenade
			SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
			array<BaseCompartmentSlot> slots = {};
			mgr.GetCompartments(slots);
			c2.GetCompartmentAccessComponent().GetInVehicle(m_Vehicle, slots[slots.Count() - 1], true, -1, ECloseDoorAfterActions.INVALID, false);
		}

		// ---- grenade (last: a frag landing in the car ends the test for everyone)
		if (m_fTime >= 37 && Once("grenade_on"))
		{
			ChimeraCharacter c3 = ChimeraCharacter.Cast(m_Shooter);
			Log("shooter in vehicle again: " + c3.IsInVehicle());
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 25));
			BaseWeaponComponent gren = ctrl.GetWeaponManagerComponent().GetCurrentGrenade();
			if (gren)
				Log("current grenade " + gren.GetOwner().GetPrefabData().GetPrefabName());
			else
				Log("no current grenade");
			Log("can throw: " + ctrl.GetCanThrow());
			ctrl.DBY_SetThrow(true);
		}

		if (m_fTime >= 38 && Once("grenade_hold"))
		{
			BaseWeaponComponent held = ctrl.GetWeaponManagerComponent().GetCurrentGrenade();
			if (held)
			{
				m_Grenade = held.GetOwner();
				m_vGrenadeStart = m_Grenade.GetOrigin();
			}
			LogState("grenade held");
			Shot("grenade_held_fp");
			ctrl.DBY_SetThrow(false);
		}

		if (m_fTime >= 40 && Once("grenade_log"))
		{
			if (m_Grenade)
			{
				vector local = m_Vehicle.CoordToLocal(m_Grenade.GetOrigin());
				Log(string.Format("grenade now at vehicle-local %1, moved %2 m, parent %3", local, vector.Distance(m_vGrenadeStart, m_Grenade.GetOrigin()), m_Grenade.GetParent()));
				Check(m_Grenade.GetParent() == null && vector.Distance(m_vGrenadeStart, m_Grenade.GetOrigin()) > 3, "grenade thrown from the seat");
			}
			else
			{
				Check(false, "grenade thrown from the seat (no grenade entity seen)");
			}
			ExtCam(5, 0, 2);
			Shot("grenade_ext");
		}

		if (m_fTime >= 46 && Once("end"))
		{
			LogHealth("end");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=equip: the vehicle command holsters the weapon and CharacterControllerComponent.SelectWeapon is refused
	//! in a seat (prototype run 1). Try the other equip paths one by one; fire if any of them gives a current weapon.
	protected void TickEquip(SCR_CharacterControllerComponent ctrl)
	{
		BaseWeaponManagerComponent wm = ctrl.GetWeaponManagerComponent();
		IEntity rifle = WeaponOfType(EWeaponType.WT_RIFLE);
		BaseWeaponComponent rifleWeapon;
		if (rifle)
			rifleWeapon = BaseWeaponComponent.Cast(rifle.FindComponent(BaseWeaponComponent));

		if (m_fTime >= 2 && Once("eq_a"))
		{
			LogState("equip baseline");
			Log("A: BaseWeaponManagerComponent.SelectWeapon -> " + wm.SelectWeapon(rifleWeapon));
		}

		if (m_fTime >= 3.5 && Once("eq_a_log"))
			LogState("after A");

		if (m_fTime >= 4 && Once("eq_b") && !Current())
			Log("B: TryEquipRightHandItem(weapon) -> " + ctrl.TryEquipRightHandItem(rifle, EEquipItemType.EEquipTypeWeapon, false));

		if (m_fTime >= 6 && Once("eq_b_log"))
			LogState("after B");

		if (m_fTime >= 6.5 && Once("eq_c") && !Current())
		{
			ctrl.SetDisableWeaponControls(false);
			Log("C: controls enabled, controller SelectWeapon again -> " + ctrl.SelectWeapon(rifleWeapon));
		}

		if (m_fTime >= 8 && Once("eq_c_log"))
		{
			LogState("after C");
			Check(Current() != null, "some equip path gives the seated passenger a current weapon");
			Shot("equip_fp");
			ExtCam(4, 2.5, 0.8);
		}

		if (m_fTime >= 8.75 && Once("eq_ext"))
		{
			Shot("equip_ext");
			RestoreCam();
			if (Current())
			{
				ctrl.DBY_SetActive(true);
				m_iAmmoBefore = Ammo();
				ctrl.DBY_SetFire(true);
			}
		}

		if (m_fTime >= 10 && Once("eq_fire_off"))
			ctrl.DBY_SetFire(false);

		if (m_fTime >= 11 && Once("eq_fire_log"))
		{
			LogState("after fire");
			if (Current())
				Check(Ammo() >= 0 && Ammo() < m_iAmmoBefore, "fired from the seat (ammo used)");
			Shot("equip_after_fire_fp");
		}

		if (m_fTime >= 12 && Once("eq_end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=firing: firing position OUT of the seat (runs 1-2: a seated character cannot hold a weapon).
	//! A: standing on the vehicle (physics only), B: attached to it (hierarchy child) - both while the jeep (no driver,
	//! scripted inputs) drives straight, slaloms and brakes. C1/C2: the SHS "swimming" and "stuck" states on purpose,
	//! recovery, then the normal get-in and get-out. D: what deleting the vehicle does to an attached character.
	protected void TickFiring(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl)
		{
			Check(false, "shooter still exists");
			EndTest();
			return;
		}

		if (!m_Vehicle && !m_aDone.Contains("d_delete"))
		{
			Check(false, "vehicle still exists");
			EndTest();
			return;
		}

		CompartmentAccessComponent cac = shooter.GetCompartmentAccessComponent();

		if (m_fTime >= 2 && Once("f_seats"))
			LogSeats();

		// ---- A: standing on the vehicle (physics only)
		if (m_fTime >= 3 && Once("a_out"))
			EnterFiringSpot("A");

		if (m_fTime >= 5 && Once("a_log"))
		{
			LogFiring("A standing, parked");
			Check(!shooter.IsInVehicle(), "A: out of the compartment at the firing spot");
			m_ShooterSeat.SetReserved(m_Shooter);
			Log("A seat reserved for the shooter: " + m_ShooterSeat.IsReservedBy(m_Shooter));
			Check(SelectType(EWeaponType.WT_RIFLE), "A: rifle selected at the firing spot");
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
			StartCarry();
		}

		if (m_fTime >= 7 && Once("a_fire"))
		{
			LogState("A rifle");
			MuzzleTrace("A");
			Shot("A_parked_fp");
			m_iAmmoBefore = Ammo();
			ctrl.DBY_SetFire(true);
		}

		if (m_fTime >= 7.75 && Once("a_fire_off"))
			ctrl.DBY_SetFire(false);

		if (m_fTime >= 8.5 && Once("a_drive"))
		{
			int ammoA = Ammo();
			Log(string.Format("A rifle ammo %1 -> %2", m_iAmmoBefore, ammoA));
			Check(ammoA >= 0 && ammoA < m_iAmmoBefore, "A: rifle fires at the firing spot");
			m_bFollowCam = true;
			StartDrive();
		}

		if (m_fTime >= 9 && m_fTime < 26)
			TrackFiring("A", ctrl);

		if (m_fTime >= 9.25 && Once("a_shot_parked_ext"))
			Shot("A_start_ext");

		if (m_fTime >= 15 && Once("a_shot_straight"))
			Shot("A_straight_ext");

		if (m_fTime >= 16 && Once("a_movefire"))
		{
			m_iAmmoBefore = Ammo();
			ctrl.DBY_SetFire(true);
		}

		if (m_fTime >= 16.75 && Once("a_movefire_off"))
			ctrl.DBY_SetFire(false);

		if (m_fTime >= 17.5 && Once("a_movefire_log"))
			Log(string.Format("A rifle ammo while driving %1 -> %2", m_iAmmoBefore, Ammo()));

		if (m_fTime >= 21 && Once("a_shot_slalom"))
			Shot("A_slalom_ext");

		if (m_fTime >= 26 && Once("a_end"))
		{
			LogFiring("A end");
			Log(string.Format("A RESULT standing + carried: max offset from the firing spot %1 m, fell/fell off %2", m_fMaxOffset, m_bFell));
			Check(m_fMaxOffset < 0.5 && !m_bFell, "A: carried shooter stays at his firing spot while driving");
			m_bCarry = false;
			ctrl.DBY_SetActive(false);
			BackToSeat();
		}

		// ---- B: attached to the vehicle (hierarchy child)
		if (m_fTime >= 28 && Once("b_seat_check"))
			Check(shooter.IsInVehicle(), "A: back in the seat after phase A");

		if (m_fTime >= 29 && Once("b_out"))
			EnterFiringSpot("B");

		if (m_fTime >= 30.5 && Once("b_attach"))
		{
			m_Vehicle.AddChild(m_Shooter, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			Check(m_Shooter.GetParent() == m_Vehicle, "B: shooter attached to the vehicle");
			m_ShooterSeat.SetReserved(m_Shooter);
			SelectType(EWeaponType.WT_RIFLE);
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
		}

		if (m_fTime >= 32 && Once("b_fire"))
		{
			LogFiring("B attached, parked");
			LogState("B rifle");
			Shot("B_parked_fp");
			m_iAmmoBefore = Ammo();
			ctrl.DBY_SetFire(true);
		}

		if (m_fTime >= 32.75 && Once("b_fire_off"))
			ctrl.DBY_SetFire(false);

		if (m_fTime >= 33.5 && Once("b_drive"))
		{
			int ammoB = Ammo();
			Log(string.Format("B rifle ammo %1 -> %2", m_iAmmoBefore, ammoB));
			Check(ammoB >= 0 && ammoB < m_iAmmoBefore, "B: rifle fires while attached");
			m_bFollowCam = true;
			StartDrive();
		}

		if (m_fTime >= 34 && m_fTime < 51)
			TrackFiring("B", ctrl);

		if (m_fTime >= 34.25 && Once("b_shot_start"))
			Shot("B_start_ext");

		if (m_fTime >= 40 && Once("b_shot_straight"))
			Shot("B_straight_ext");

		if (m_fTime >= 41 && Once("b_movefire"))
		{
			m_iAmmoBefore = Ammo();
			ctrl.DBY_SetFire(true);
		}

		if (m_fTime >= 41.75 && Once("b_movefire_off"))
			ctrl.DBY_SetFire(false);

		if (m_fTime >= 42.5 && Once("b_movefire_log"))
			Log(string.Format("B rifle ammo while driving %1 -> %2", m_iAmmoBefore, Ammo()));

		if (m_fTime >= 46 && Once("b_shot_slalom"))
			Shot("B_slalom_ext");

		if (m_fTime >= 51 && Once("b_end"))
		{
			LogFiring("B end");
			Log(string.Format("B RESULT attached: max offset from the firing spot %1 m, falling state seen %2", m_fMaxOffset, m_bFell));
			Check(m_fMaxOffset < 0.5, "B: attached shooter stays at his firing spot while driving");
			ctrl.DBY_SetActive(false);
			m_bFollowCam = false;
			RestoreCam();
		}

		// ---- C1: the "swimming" state (attached, not seated, unknown to drive-by), GM move, recovery
		if (m_fTime >= 52 && Once("c1_state"))
		{
			Check(DBY_Recovery.IsSwimming(shooter), "C1: attached + not seated is detected as the swimming state");
			vector tm[4];
			m_Shooter.GetWorldTransform(tm);
			m_vBeforeMove = tm[3];
			vector vmC1[4];
			m_Vehicle.GetWorldTransform(vmC1);
			tm[3] = tm[3] + vmC1[0] * 5;
			shooter.Teleport(tm);
			Log("C1 GM-style teleport 5 m to the side");
		}

		if (m_fTime >= 53 && Once("c1_gm_log"))
		{
			float fromSpot = vector.Distance(WorldPos(m_Shooter), m_Vehicle.CoordToParent(m_vSpotLocal));
			Log(string.Format("C1 after the GM-style move: %1 m from the firing spot (5 = moved, ~0 = snapped back)", fromSpot));
			LogFiring("C1 swimming");
		}

		if (m_fTime >= 53.5 && Once("c1_recover"))
		{
			m_ShooterSeat.SetReserved(null);
			Log("C1 recovery: " + DBY_Recovery.ForceToGround(shooter, m_Vehicle));
		}

		if (m_fTime >= 55.5 && Once("c1_check"))
		{
			LogFiring("C1 recovered");
			Check(!DBY_Recovery.IsSwimming(shooter) && m_Shooter.GetParent() == null, "C1: recovered - detached");
			Check(!ctrl.IsFalling() && !ctrl.IsSwimming() && HeightAboveGround(m_Shooter) < 0.3, "C1: recovered - standing on the ground");
			bool getInC1 = cac.GetInVehicle(m_Vehicle, m_ShooterSeat, false, -1, ECloseDoorAfterActions.INVALID, false);
			Log("C1 normal (animated) get-in requested: " + getInC1);
			if (!getInC1)
				Log("C1 teleport get-in requested: " + cac.GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 60 && Once("c1_in"))
		{
			Check(shooter.IsInVehicle(), "C1: gets back in after recovery");
			Log("C1 normal get-out requested: " + cac.GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 64 && Once("c1_out"))
		{
			LogFiring("C1 after get-out");
			Check(IsFree(shooter) && !ctrl.IsFalling(), "C1: normal get-out works after recovery");
		}

		// ---- C2: the "stuck" state (the seat lets go of him while he is still its occupant), recovery ladder
		if (m_fTime >= 65 && Once("c2_in"))
			Log("C2 get-in requested: " + cac.GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false));

		if (m_fTime >= 67 && Once("c2_inject"))
		{
			Check(shooter.IsInVehicle(), "C2: seated before the injection");
			EntitySlotInfo point = m_ShooterSeat.GetPassengerPointInfo();
			if (point)
			{
				Log("C2 passenger point holds the shooter: " + (point.GetAttachedEntity() == m_Shooter));
				point.DetachEntity(true);
				Log("C2 injected: passenger point DetachEntity");
			}
		}

		if (m_fTime >= 67.5 && Once("c2_state"))
		{
			LogFiring("C2 injected");
			Log(string.Format("C2 occupant is shooter %1, canGetOut %2", m_ShooterSeat.GetOccupant() == m_Shooter, cac.CanGetOutVehicle()));
		}

		// step 1 = repair the half state (re-attach to the seat's passenger point), then the normal get-out
		if (m_fTime >= 68 && Once("c2_repair"))
		{
			EntitySlotInfo repairPoint = m_ShooterSeat.GetPassengerPointInfo();
			if (repairPoint && m_ShooterSeat.GetOccupant() == m_Shooter && !m_Shooter.GetParent())
			{
				repairPoint.AttachEntity(m_Shooter);
				Log("C2 step 1a repair: re-attached to the passenger point, parent now " + m_Shooter.GetParent());
			}
		}

		if (m_fTime >= 69 && Once("c2_step1"))
		{
			LogFiring("C2 repaired");
			Log("C2 step 1b normal get-out: " + cac.GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 72 && Once("c2_step2"))
		{
			if (IsFree(shooter))
			{
				m_iC2Step = 1;
			}
			else
			{
				vector out2[4];
				m_Vehicle.GetWorldTransform(out2);
				out2[3] = DBY_Recovery.GroundSpotBeside(m_Vehicle, m_Shooter);
				Log("C2 step 2 no-door get-out: " + cac.GetOutVehicle_NoDoor(out2, false, false));
			}
		}

		if (m_fTime >= 74 && Once("c2_step3") && m_iC2Step == 0)
		{
			if (IsFree(shooter))
			{
				m_iC2Step = 2;
			}
			else
			{
				cac.KickFromVehicle(-1);
				Log("C2 step 3 KickFromVehicle");
			}
		}

		if (m_fTime >= 76 && Once("c2_step4") && m_iC2Step == 0)
		{
			if (IsFree(shooter))
			{
				m_iC2Step = 3;
			}
			else
			{
				Log("C2 step 4 ForceToGround: " + DBY_Recovery.ForceToGround(shooter, m_Vehicle));
				m_iC2Step = 4;
			}
		}

		if (m_fTime >= 78 && Once("c2_check"))
		{
			LogFiring("C2 recovered");
			Log(string.Format("C2 occupant is shooter %1, seat occupant %2", m_ShooterSeat.GetOccupant() == m_Shooter, m_ShooterSeat.GetOccupant()));
			Check(IsFree(shooter), string.Format("C2: out of the stuck state (resolved by step %1)", m_iC2Step));
			Log("C2 teleport get-in requested: " + cac.GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 80 && Once("c2_back_in"))
		{
			Check(shooter.IsInVehicle(), "C2: gets back in after recovery");
			Log("C2 normal get-out requested: " + cac.GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 84 && Once("c2_out"))
		{
			LogFiring("C2 after get-out");
			Check(IsFree(shooter) && !ctrl.IsFalling(), "C2: normal get-out works after recovery");
		}

		// ---- D: deleting a vehicle with an attached character
		if (m_fTime >= 84.5 && Once("d_spawn"))
		{
			if (!IsFree(shooter))
			{
				// run 3: deleting the vehicle while the player was still its broken occupant froze the game ~50 s
				Log("D skipped: the shooter is still registered in the seat");
				EndTest();
				return;
			}

			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			m_Vehicle.GetWorldTransform(params.Transform);
			params.Transform[3] = m_Vehicle.CoordToParent(m_vSpotLocal) + vector.Up * 0.05;
			m_Dummy = GetGame().SpawnEntityPrefab(Resource.Load(RIFLEMAN), GetGame().GetWorld(), params);
		}

		if (m_fTime >= 85.5 && Once("d_attach"))
		{
			if (m_Dummy)
			{
				m_Vehicle.AddChild(m_Dummy, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
				m_DummyId = m_Dummy.GetID();
			}
			if (m_Passenger)
				m_PassengerId = m_Passenger.GetID();
			Log("D dummy attached: " + (m_Dummy && m_Dummy.GetParent() == m_Vehicle));
		}

		if (m_fTime >= 86 && Once("d_delete"))
		{
			GetGame().GetCallqueue().Remove(Drive);
			RplComponent.DeleteRplEntity(m_Vehicle, false);
			Log("D vehicle deleted");
		}

		if (m_fTime >= 87.5 && Once("d_log"))
		{
			IEntity dummy = GetGame().GetWorld().FindEntityByID(m_DummyId);
			IEntity seated = GetGame().GetWorld().FindEntityByID(m_PassengerId);
			Log(string.Format("D after deletion: attached dummy exists %1, seated AI passenger exists %2", dummy != null, seated != null));
			if (dummy)
				Log(string.Format("D dummy parent %1 height above ground %2", dummy.GetParent(), HeightAboveGround(dummy)));
		}

		if (m_fTime >= 89 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! World position (GetOrigin of an attached entity is relative to its parent).
	protected vector WorldPos(IEntity e)
	{
		vector m[4];
		e.GetWorldTransform(m);
		return m[3];
	}

	//------------------------------------------------------------------------------------------------
	//! Moving-platform carry for a standing (not attached) shooter: every frame he is put back at his vehicle-space
	//! position and turned with the vehicle. Characters do not inherit the velocity of what they stand on (run 3).
	protected void StartCarry()
	{
		m_vCarryLocal = m_Vehicle.CoordToLocal(WorldPos(m_Shooter));
		m_fCarryYaw = m_Vehicle.GetYawPitchRoll()[0];
		m_bCarry = true;
		GetGame().GetCallqueue().Remove(Carry);
		GetGame().GetCallqueue().CallLater(Carry, 0, true);
		Log("carry started at vehicle-local " + m_vCarryLocal.ToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void Carry()
	{
		if (!m_bCarry || !m_Vehicle || !m_Shooter)
		{
			GetGame().GetCallqueue().Remove(Carry);
			return;
		}

		float yaw = m_Vehicle.GetYawPitchRoll()[0];
		vector ypr = m_Shooter.GetYawPitchRoll();
		ypr[0] = ypr[0] + (yaw - m_fCarryYaw);
		m_fCarryYaw = yaw;
		vector m[4];
		Math3D.AnglesToMatrix(ypr, m);
		m[3] = m_Vehicle.CoordToParent(m_vCarryLocal);
		ChimeraCharacter c = ChimeraCharacter.Cast(m_Shooter);
		SCR_CharacterControllerComponent cc = Ctrl();
		if (m_iCarryMode == 3)
		{
			// feed the platform movement into the controller's own simulation (no teleport)
			if (cc)
				cc.SetMovementDirWorld(m[3] - WorldPos(m_Shooter));
		}
		else if (m_iCarryMode == 4)
		{
			// teleport only when he drifted more than 15 cm
			if (c && vector.Distance(WorldPos(m_Shooter), m[3]) > 0.15)
				c.Teleport(m);
		}
		else if (m_iCarryMode == 2 && c)
		{
			c.Teleport(m);
		}
		else
		{
			m_Shooter.SetWorldTransform(m);
		}

		if (m_bResetNoFire && cc)
			cc.SetWeaponNoFireTime(0);

		if (m_bCarryVelocity && m_Shooter.GetPhysics() && m_Vehicle.GetPhysics())
			m_Shooter.GetPhysics().SetVelocity(m_Vehicle.GetPhysics().GetVelocityAt(m[3]));
	}

	//------------------------------------------------------------------------------------------------
	//! Run 5: "Disable safety" stayed on the HUD and nothing fired. Log the fire mode, SetSafety like vanilla's
	//! toggle-safety action, and if still in Safety pick the first non-safety fire mode.
	protected void EnsureSafetyOff(string tag)
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		BaseWeaponComponent w = Current();
		if (!ctrl || !w)
			return;

		string before = typename.EnumToString(EWeaponFiremodeType, w.GetCurrentFireModeType());
		if (w.GetCurrentFireModeType() != EWeaponFiremodeType.Safety)
		{
			Log(string.Format("%1 safety: mode %2, nothing to do", tag, before));	// run 8: SetSafety(false) on Auto switched it TO Safety
			return;
		}

		bool ok = ctrl.SetSafety(false, false);
		string after = typename.EnumToString(EWeaponFiremodeType, w.GetCurrentFireModeType());
		Log(string.Format("%1 safety: mode %2 -> SetSafety(false) %3 -> %4", tag, before, ok, after));
		if (w.GetCurrentFireModeType() != EWeaponFiremodeType.Safety || !w.GetCurrentMuzzle())
			return;

		array<BaseFireMode> modes = {};
		w.GetCurrentMuzzle().GetFireModesList(modes);
		foreach (int i, BaseFireMode mode : modes)
		{
			if (mode.GetFiremodeType() == EWeaponFiremodeType.Safety)
				continue;

			Log(string.Format("%1 SetFireMode(%2 %3) -> %4", tag, i, typename.EnumToString(EWeaponFiremodeType, mode.GetFiremodeType()), ctrl.SetFireMode(i)));
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! kind 6 fires through the character controller (as cinematics do), every other kind through the player's input.
	protected void StartFire(string tag, int kind)
	{
		if (kind >= 10)
		{
			// the route that fired in runs 11-12: clear the automatic safety ONCE, then the player's fire input
			if (!m_bSafetyCleared)
			{
				Log(tag + " SetSafety(false, true): " + Ctrl().SetSafety(false, true));
				m_bSafetyCleared = true;
			}
			StartInjectFire();
			return;
		}

		EnsureSafetyOff(tag);
		if (kind != 6)
		{
			StartInjectFire();
			return;
		}

		m_iAmmoBefore = Ammo();
		Ctrl().DBY_SetFire(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void StopFire(int kind)
	{
		m_bInjectFire = false;
		if (kind == 6 && Ctrl())
			Ctrl().DBY_SetFire(false);
	}

	//------------------------------------------------------------------------------------------------
	//! Every frame while m_bInjectFire: the player's own fire input (the route real players use).
	protected void InjectFire()
	{
		if (!m_bInjectFire)
		{
			GetGame().GetCallqueue().Remove(InjectFire);
			return;
		}

		GetGame().GetInputManager().SetActionValue("CharacterFire", 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Every frame while m_bFly: a scripted UH-1H flight through the physics velocity (engine off, no pilot) - lift off,
	//! accelerate to 144 km/h, a turn, slow down and land. Kept upright and on heading by angular velocity.
	protected void HeliFly()
	{
		if (!m_bFly || !m_Vehicle)
		{
			GetGame().GetCallqueue().Remove(HeliFly);
			return;
		}

		float now = GetGame().GetWorld().GetWorldTime() * 0.001;
		float dt = now - m_fFlyLast;
		m_fFlyLast = now;
		if (dt <= 0 || dt > 0.2)
			return;

		m_fFlyTime += dt;
		float t = m_fFlyTime;
		vector pos = m_Vehicle.GetOrigin();
		float height = pos[1] - m_fGroundY;
		float fwdSpeed = 0;
		float upSpeed = 0;
		float yawRate = 0;
		if (t < 4)
		{
			upSpeed = 6;			// lift off to ~24 m
			fwdSpeed = t * 2.5;
		}
		else if (t < 10)
		{
			fwdSpeed = 10 + (t - 4) * 5;	// to 40 m/s = 144 km/h
		}
		else if (t < 16)
		{
			fwdSpeed = 40;
			yawRate = 0.25;			// ~86 deg turn
		}
		else if (t < 26)
		{
			// slow down (the ramp makes it 4 m/s2, ~10 s), descend from t 20
			if (t >= 20)
				upSpeed = -Math.Min(4, height * 0.5);
		}
		else
		{
			// heli run 4: forcing the skids 0.2 m into the ground and then letting go jolted him off; run 5: a 0.5 m
			// drop did too - touch down at 0.3 m/s and let go just above ground contact (on the ground = -0.1)
			if (height < -0.03)
			{
				Physics settle = m_Vehicle.GetPhysics();
				if (settle)
				{
					settle.SetVelocity(vector.Zero);
					settle.SetAngularVelocity(vector.Zero);
				}
				m_bFly = false;
				Log(string.Format("H flight: released %1 m above the ground to settle", (height + 0.1).ToString(4, 2)));
				return;
			}
			upSpeed = -Math.Max(0.3, Math.Min(1, height));
		}

		m_fFlyYaw += yawRate * dt;
		vector fwd = Vector(Math.Sin(m_fFlyYaw), 0, Math.Cos(m_fFlyYaw));
		Physics phys = m_Vehicle.GetPhysics();
		if (!phys)
			return;

		// ramp towards the wanted velocity with real helicopter accelerations (heli run 2: an instant 0 -> 6 m/s step
		// was a ~375 m/s2 jolt that unlinked him at lift-off): horizontal 4 m/s2, vertical 3 m/s2
		vector want = fwd * fwdSpeed + vector.Up * upSpeed;
		vector diff = want - m_vFlyVel;
		vector diffH = Vector(diff[0], 0, diff[2]);
		float maxH = 4 * dt;
		if (diffH.Length() > maxH)
			diffH = diffH.Normalized() * maxH;
		float diffV = Math.Clamp(diff[1], -3 * dt, 3 * dt);
		m_vFlyVel = m_vFlyVel + diffH + vector.Up * diffV;
		phys.SetVelocity(m_vFlyVel);

		vector m[4];
		m_Vehicle.GetWorldTransform(m);
		vector u = m[1];
		vector w = vector.Up;
		vector tilt = Vector(u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]);	// u x up
		float cur = Math.Atan2(m[2][0], m[2][2]);
		float err = m_fFlyYaw - cur;
		while (err > Math.PI)
			err -= 2 * Math.PI;
		while (err < -Math.PI)
			err += 2 * Math.PI;
		phys.SetAngularVelocity(tilt * 4 + vector.Up * (yawRate + err * 2));
	}

	//------------------------------------------------------------------------------------------------
	//! Fan of traces from the player camera (his eye) in vehicle-local directions: first hit of the own vehicle per
	//! direction (collider + distance) - which ways out of the cabin are free (helidoor: open door, throw held back).
	protected void ProbeCabinDirections(string tag)
	{
		CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
		if (!cam)
			return;

		vector cm[4];
		cam.GetWorldTransform(cm);
		Log(string.Format("[%1] eye at vehicle-local %2", tag, m_Vehicle.CoordToLocal(cm[3])));
		array<IEntity> excluded = {m_Shooter};
		if (m_Grenade)
			excluded.Insert(m_Grenade);
		array<float> pitches = {-20, 0, 20};
		foreach (float pitch : pitches)
		{
			string line = "";
			for (int yaw = -180; yaw < 180; yaw += 30)
			{
				float yr = yaw * Math.DEG2RAD;
				float pr = pitch * Math.DEG2RAD;
				vector local = Vector(Math.Sin(yr) * Math.Cos(pr), Math.Sin(pr), Math.Cos(yr) * Math.Cos(pr));
				TraceParam tp = new TraceParam();
				tp.Start = cm[3];
				tp.End = cm[3] + m_Vehicle.VectorToParent(local) * 3;
				tp.Flags = TraceFlags.ENTS;
				tp.LayerMask = -1;
				tp.ExcludeArray = excluded;
				float frac = GetGame().GetWorld().TraceMove(tp, null);
				string hit = "free";
				if (tp.TraceEnt)
					hit = tp.ColliderName + "@" + (frac * 3).ToString(3, 1);
				line += string.Format(" y%1:%2", yaw, hit);
			}
			Log(string.Format("[%1] pitch %2:%3", tag, pitch, line));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=heli: drive-by in a UH-1H cargo seat (user 2026-10-17: UH-1H for tests). U -> kneel, fire parked,
	//! scripted flight (lift off, 144 km/h, turn, land) firing on the way, U back, normal get-out.
	protected void TickHeli(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl)
		{
			Check(false, "shooter exists");
			EndTest();
			return;
		}

		if (m_fTime >= 1 && Once("h_seat"))
		{
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();
			m_fGroundY = GetGame().GetWorld().GetSurfaceY(m_Vehicle.GetOrigin()[0], m_Vehicle.GetOrigin()[2]);
			// helicopters are off by default (user 2026-10-17: vanilla helicopter collision does not match the model) -
			// the run deletes the test profile's settings file first, so this is the shipped default; then on for the test
			DBY_Settings settings = DBY_Settings.Get();
			Check(!settings.AllowHelicopters, "helicopters are off by default in the server settings");
			string why;
			Check(!settings.VehicleAllowed(m_Vehicle, why), "UH-1H refused with the default settings (" + why + ")");
			settings.AllowHelicopters = true;
			// helidoor: he opens his own door(s) from inside, the vanilla way (user 2026-10-17: players open the doors)
			if (m_sMode == "helidoor")
			{
				array<int> doors = {};
				m_ShooterSeat.GetAvailableDoorIndices(doors);
				// helidoor run 1: FROM_INSIDE was refused (0) - try the other vanilla modes in turn
				CompartmentAccessComponent dac = shooter.GetCompartmentAccessComponent();
				foreach (int d : doors)
				{
					bool opened = dac.OpenDoor(m_Vehicle, ECharacterDoorAnimType.FROM_INSIDE, d);
					if (!opened)
						opened = dac.OpenDoor(m_Vehicle, ECharacterDoorAnimType.NO_CHARACTER_ANIM, d);
					if (!opened)
						opened = dac.OpenDoor(m_Vehicle, ECharacterDoorAnimType.FROM_OUTSIDE, d);
					Log(string.Format("helidoor: open door %1 -> %2", d, opened));
				}

				// helidoor run 2: OpenDoor refused in every mode - use the vehicle's own door actions (what players use)
				ActionsManagerComponent am = ActionsManagerComponent.Cast(m_Vehicle.FindComponent(ActionsManagerComponent));
				if (am)
				{
					array<BaseUserAction> acts = {};
					am.GetActionsList(acts);
					foreach (BaseUserAction act : acts)
					{
						SCR_OpenVehicleDoorUserAction od = SCR_OpenVehicleDoorUserAction.Cast(act);
						if (!od)
							continue;

						bool can = od.CanBePerformedScript(shooter);
						Log(string.Format("helidoor: action '%1' door %2 can %3", od.GetActionName(), od.GetDoorIndex(), can));
						if (can)
							od.PerformAction(m_Vehicle, shooter);	// all doors: which one is "his" is not clear (seat lists door 1)
					}
				}
			}
		}

		if (m_sMode == "helidoor" && m_fTime >= 4 && Once("h_door_check"))
		{
			BaseCompartmentManagerComponent hm = BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(BaseCompartmentManagerComponent));
			bool open = false;
			for (int d2 = 0; d2 < 4; d2++)
			{
				Log(string.Format("helidoor: door %1 open %2", d2, hm.IsDoorOpen(d2)));
				if (hm.IsDoorOpen(d2))
					open = true;
			}
			Check(open, "doors open");
		}

		if (m_fTime >= 2 && Once("h_u"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 4.5 && Once("h_firing"))
		{
			LogFiring("H after U");
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "U in the UH-1H cargo seat -> FIRING (now " + StateName(ctrl) + ")");
			Check(!shooter.IsInVehicle(), "out of the seat, at the firing spot");
			Check(SelectType(EWeaponType.WT_RIFLE), "rifle in hands");
			vector local = m_Vehicle.CoordToLocal(WorldPos(m_Shooter));
			m_vSpotLocal = local;
			float side = 90;
			if (local[0] < 0)
				side = -90;
			m_fHeliSide = side;
			Log(string.Format("H kneeling at vehicle-local %1 -> aiming %2 deg out of his door", local, side));
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(side, -10));
		}

		if (m_fTime >= 5.25 && Once("h_shot1"))
		{
			ExtCam(-6, 0, 1.5);
			Shot("H_pose_left_ext");
		}

		if (m_fTime >= 5.5 && Once("h_shot2"))
		{
			ExtCam(6, 0, 1.5);
			Shot("H_pose_right_ext");
		}

		if (m_fTime >= 5.75 && Once("h_cam"))
			RestoreCam();

		if (m_fTime >= 6 && Once("h_fp"))
			Shot("H_pose_fp");

		FireBurst("H parked", 6.5);

		// helidoor: no flight (helidoor run 5: after the turn his body/aim no longer matched the helicopter) - the
		// grenade phase runs on the ground, 31 s earlier
		float tOff = 0;
		if (m_sMode == "helidoor")
			tOff = -31;

		if (m_sMode != "helidoor" && m_fTime >= 9 && Once("h_fly"))
		{
			Check(Ammo() < m_iAmmoBefore, "fires from the UH-1H parked");
			vector hm[4];
			m_Vehicle.GetWorldTransform(hm);
			m_fFlyYaw = Math.Atan2(hm[2][0], hm[2][2]);
			m_fFlyLast = GetGame().GetWorld().GetWorldTime() * 0.001;
			m_fFlyTime = 0;
			m_vFlyVel = vector.Zero;
			m_fMaxOffset = 0;
			m_bFell = false;
			m_vSpotLocal = m_Vehicle.CoordToLocal(WorldPos(m_Shooter));
			m_bFly = true;
			GetGame().GetCallqueue().CallLater(HeliFly, 0, true);
			Log("H flight started: lift off, 144 km/h, turn, slow down, land (ramped: 4 m/s2 horizontal, 3 m/s2 vertical)");
		}

		if (m_fTime >= 9 && m_fTime < 40)
		{
			TrackFiring("H", ctrl);
			if (Once("h_fl_" + Math.Floor(m_fTime).ToString()))
			{
				Physics hp = m_Vehicle.GetPhysics();
				if (hp)
					Log(string.Format("H flight t=%1 speed %2 km/h height %3 m", m_fFlyTime.ToString(4, 1),
						(hp.GetVelocity().Length() * 3.6).ToString(5, 1), (m_Vehicle.GetOrigin()[1] - m_fGroundY).ToString(5, 1)));
			}
		}

		if (m_sMode != "helidoor")
			FireBurst("H flying", 19);

		if (m_sMode != "helidoor" && m_fTime >= 21 && Once("h_fly_fire_check"))
		{
			Log(string.Format("H fire while flying: ammo %1 -> %2", m_iAmmoBefore, Ammo()));
			Check(Ammo() >= 0 && Ammo() < m_iAmmoBefore, "fires while flying (~130 km/h, turning)");
		}

		if (m_sMode != "helidoor" && m_fTime >= 21.25 && Once("h_fly_shot"))
		{
			ExtCam(8, -4, 2);
			Shot("H_flying_ext");
		}

		if (m_sMode != "helidoor" && m_fTime >= 21.75 && Once("h_fly_cam"))
			RestoreCam();

		if (m_fTime >= 40 + tOff && Once("h_landed"))
		{
			m_bFly = false;
			Log(string.Format("H RESULT: max offset %1 m, fell/unlinked %2, state %3", m_fMaxOffset, m_bFell, StateName(ctrl)));
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING && !m_bFell && m_fMaxOffset < 0.6, "rode the whole flight at his spot (FIRING, linked)");
			m_fHpShooter = TotalHealth(m_Shooter);
			m_fHpCrew = TotalHealth(m_Passenger);
			SelectType(EWeaponType.WT_FRAGGRENADE);
		}

		// grenade out of his door: closed (heli) -> the throw is held back; open (helidoor) -> it flies out
		if (m_fTime >= 42.5 + tOff && Once("h_gren_throw"))
		{
			LogState("H grenade in hand");
			BaseWeaponComponent g = Current();
			if (g && g.GetWeaponType() == EWeaponType.WT_FRAGGRENADE)
			{
				m_Grenade = g.GetOwner();
				m_vGrenadeStart = WorldPos(m_Grenade);
			}
			Check(m_Grenade != null, "frag grenade in hand inside the UH-1H");
			ctrl.DBY_SetAim(true, AimSide(m_fHeliSide, 0));	// helidoor run 4: 15 deg up hits the doorway top (roof ~1 m above the eye)
			// REAL left mouse button (tools/send_keys_on_marker.ps1): an injected action bypasses the input contexts
			// that swallow a blocked throw (heli run 6: a cancelled throw left the pin pulled)
			Print("[DBY] DBY_SENDKEY mousedown");
		}

		if (m_fTime >= 43.25 + tOff && Once("h_gren_shot"))
		{
			Shot("H_grenade_" + m_sMode + "_fp");
			ProbeCabinDirections("H " + m_sMode);
		}

		// grenade path after the release (helidoor run 6: stopped at the doorway edge at floor height)
		if (m_Grenade && m_fTime >= 43.75 + tOff && m_fTime <= 45.5 + tOff)
			Log(string.Format("H grenade path: vehicle-local %1 parent %2", m_Vehicle.CoordToLocal(WorldPos(m_Grenade)), m_Grenade.GetParent()));

		if (m_fTime >= 43.75 + tOff && Once("h_gren_release"))
			Print("[DBY] DBY_SENDKEY mouseup");

		if (m_fTime >= 46 + tOff && Once("h_gren_check"))
		{
			float moved = -1;
			vector gl;
			if (m_Grenade)
			{
				moved = vector.Distance(m_vGrenadeStart, WorldPos(m_Grenade));
				gl = m_Vehicle.CoordToLocal(WorldPos(m_Grenade));
			}
			Log(string.Format("H grenade: moved %1 m, vehicle-local %2, parent %3", moved, gl, m_Grenade && m_Grenade.GetParent()));
			// user 2026-10-17: throws out of an open door are allowed; hitting the door-gun mount bars is a "stupid prize"
			// - the promise is only that the throw is released (not held back)
			if (m_sMode == "helidoor")
				Check(m_Grenade && m_Grenade.GetParent() != m_Shooter, "door open: throw released (left his hand)");
			else
				Check(moved >= 0 && moved < 1, "doors closed: throw held back, grenade still in his hand");
		}

		if (m_fTime >= 51 + tOff && Once("h_gren_after"))
		{
			Log(string.Format("H after the grenade: shooter %1 -> %2, front passenger %3 -> %4", m_fHpShooter, TotalHealth(m_Shooter), m_fHpCrew, TotalHealth(m_Passenger)));
			if (m_sMode != "helidoor")
				Check(ShooterAlive() && TotalHealth(m_Shooter) >= m_fHpShooter - 0.01, "nobody in the helicopter hurt by the grenade");
			ctrl.DBY_SetActive(false);
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 54 + tOff && Once("h_back"))
		{
			// helidoor: a grenade blast at the door may already have thrown him out of drive-by (fail-safe) - info only
			if (m_sMode != "helidoor")
				Check(ctrl.DBY_GetState() == DBY_EState.NONE && shooter.IsInVehicle(), "U -> back in his seat (now " + StateName(ctrl) + ")");
			else
				Log(string.Format("helidoor after the blast: state %1, in vehicle %2, alive %3", StateName(ctrl), shooter.IsInVehicle(), ShooterAlive()));
			Log("final normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 60 + tOff && Once("end"))
		{
			LogFiring("H final");
			Check(IsFree(shooter), "final: normal get-out works");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=walkfire (M151): user 2026-10-18 "moving/walking while being in drive by mode causes issues" - in the
	//! firing position he holds forward, strafes, jumps and presses stand/prone: he must stay kneeling at his spot.
	protected void TickWalk(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (m_fTime >= 2 && Once("w_u"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 4.5 && Once("w_spot"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "U -> FIRING (now " + StateName(ctrl) + ")");
			m_vSpotLocal = m_Vehicle.CoordToLocal(WorldPos(m_Shooter));
			m_fMaxOffset = 0;
			HoldAction("CharacterForward");
		}

		if (m_fTime >= 4.5 && m_fTime < 11)
		{
			float off = vector.Distance(m_Vehicle.CoordToLocal(WorldPos(m_Shooter)), m_vSpotLocal);
			if (off > m_fMaxOffset)
				m_fMaxOffset = off;
		}

		if (m_fTime >= 6.5 && Once("w_right"))
			HoldAction("CharacterRight");
		if (m_fTime >= 8 && Once("w_stop"))
			HoldAction("");
		if (m_fTime >= 8.25 && Once("w_jump"))
			PressAction("CharacterJump");
		if (m_fTime >= 9 && Once("w_stand"))
			PressAction("CharacterStand");
		if (m_fTime >= 9.75 && Once("w_prone"))
			PressAction("CharacterProne");

		if (m_fTime >= 11.5 && Once("w_check"))
		{
			LogFiring("W after walking");
			Log(string.Format("W: max offset from his spot while walking/jumping %1 m", m_fMaxOffset));
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "still FIRING after walk/jump/stance keys (now " + StateName(ctrl) + ")");
			Check(m_fMaxOffset < 0.3, "stayed at his spot (max " + m_fMaxOffset + " m)");
			Check(ctrl.GetStance() == ECharacterStance.CROUCH, "still kneeling (stance " + typename.EnumToString(ECharacterStance, ctrl.GetStance()) + ")");
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 14.5 && Once("w_back"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.NONE && shooter.IsInVehicle(), "U -> back in his seat");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=jumpoff (M151): user 2026-10-18 "jumping off a vehicle now makes you trip and fall over" - a soldier
	//! standing on the jeep (vanilla linking, NOT drive-by) jumps off sideways, parked and at speed: no ragdoll.
	protected void JumpOffPhase(string tag, float t0, SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (m_fTime >= t0 && Once(tag + "_stand"))
		{
			if (!shooter.IsInVehicle())
				shooter.GetCompartmentAccessComponent().GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false);
		}

		if (m_fTime >= t0 + 1.5 && Once(tag + "_out"))
		{
			vector pm[4];
			m_ShooterSeat.GetPassengerPointInfo().GetWorldTransform(pm);
			vector spot[4];
			m_Vehicle.GetWorldTransform(spot);
			spot[3] = pm[3] + vector.Up * 0.05;
			Log(tag + " standing up on the jeep (vanilla get-out to the seat spot): " + shooter.GetCompartmentAccessComponent().GetOutVehicle_NoDoor(spot, false, false));
		}

		if (m_fTime >= t0 + 3.5 && Once(tag + "_jump"))
		{
			LogFiring(tag + " before the jump");
			m_bSawRagdoll = false;
			HoldAction("CharacterRight");
			PressAction("CharacterJump");
		}

		if (m_fTime >= t0 + 3.5 && m_fTime < t0 + 7)
		{
			if (ctrl.GetAnimationComponent() && ctrl.GetAnimationComponent().IsRagdollActive())
				m_bSawRagdoll = true;
		}

		if (m_fTime >= t0 + 4.5 && Once(tag + "_jump_stop"))
			HoldAction("");

		if (m_fTime >= t0 + 7 && Once(tag + "_check"))
		{
			LogFiring(tag + " after the jump");
			Log(string.Format("%1: ragdoll seen %2, alive %3", tag, m_bSawRagdoll, ShooterAlive()));
		}
	}

	protected void TickJumpOff(SCR_CharacterControllerComponent ctrl)
	{
		if (m_fTime >= 0.5 && Once("j_seat"))
			m_ShooterSeat = ChimeraCharacter.Cast(m_Shooter).GetCompartmentAccessComponent().GetCompartment();

		JumpOffPhase("J parked", 1, ctrl);
		if (m_fTime >= 8.5 && Once("j_parked_check"))
			Check(!m_bSawRagdoll && ShooterAlive(), "jumping off the parked jeep: no trip/ragdoll");

		JumpOffPhase("J moving", 10, ctrl);
		if (m_fTime >= 12.5 && Once("j_drive"))
			StartDrive();
		if (m_fTime >= 17.5 && Once("j_moving_check"))
			Log("J moving (info - landing at speed may still stumble in vanilla): ragdoll seen " + m_bSawRagdoll);

		if (m_fTime >= 19 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=manual (M151) / manualsedan (S105): the user plays - U, aim and shoot himself (user 2026-10-17: "let me
	//! aim and shoot manually"). Nothing is injected; every damage event (with instigator) and every health change of
	//! the front passenger and the vehicle is logged. Runs until the game is closed.
	protected void TickManual()
	{
		if (m_fTime >= 1 && Once("man_start"))
		{
			DBY_DamageRules.s_bLogDamage = true;
			m_fHpCrew = TotalHealth(m_Passenger);
			m_fHpVehicle = TotalHealth(m_Vehicle);
			Log(string.Format("MANUAL: you are the rear passenger; U = drive-by; aim and shoot yourself. Front passenger %1, vehicle %2. Close the game when done.", m_fHpCrew, m_fHpVehicle));
		}

		if (m_fTime >= 1.5 && Once("man_" + Math.Floor(m_fTime * 2).ToString()))
		{
			float hc = TotalHealth(m_Passenger);
			float hv = TotalHealth(m_Vehicle);
			if (hc != m_fHpCrew || hv != m_fHpVehicle)
			{
				Log(string.Format("MANUAL health: front passenger %1 -> %2, vehicle %3 -> %4", m_fHpCrew, hc, m_fHpVehicle, hv));
				m_fHpCrew = hc;
				m_fHpVehicle = hv;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=menu: Settings > Controls entry (keyBindingMenu.conf override) - load the menu config the way the game's
	//! keybinding settings do and check our category plus the vanilla ones.
	protected void TickMenu()
	{
		if (m_fTime >= 1 && Once("m_conf"))
		{
			SCR_KeyBindingMenuConfig conf = SCR_KeyBindingMenuConfig.Cast(SCR_BaseContainerTools.CreateInstanceFromPrefab("{4EE7794C9A3F11EF}Configs/System/keyBindingMenu.conf", true));
			Check(conf != null, "keybinding menu config loads");
			if (conf)
			{
				bool found = false;
				foreach (SCR_KeyBindingCategory cat : conf.m_KeyBindingCategories)
				{
					Log(string.Format("menu category '%1' (%2 entries)", cat.m_sName, cat.m_KeyBindingEntries.Count()));
					if (cat.m_sName != "BunkernDriveBy")
						continue;

					found = true;
					foreach (SCR_KeyBindingEntry e : cat.m_KeyBindingEntries)
						Log(string.Format("  entry '%1' (gamepad '%2') shown as '%3'", e.m_sActionName, e.m_sActionNameGamepadOptional, e.m_sDisplayName));
				}

				Check(found, "Drive-By category in Settings > Controls");
				Check(conf.m_KeyBindingCategories.Count() > 5, "vanilla categories still there (" + conf.m_KeyBindingCategories.Count() + ")");
			}
		}

		if (m_fTime >= 3 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Layer of the first vehicle collider whose name contains `part` (-1 = none).
	protected int PartLayer(IEntity vehicle, string part)
	{
		Physics phys = vehicle.GetPhysics();
		if (!phys)
			return -1;

		for (int i = 0; i < phys.GetNumGeoms(); i++)
		{
			if (phys.GetGeomName(i).Contains(part))
				return phys.GetGeomInteractionLayer(i);
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=sync (S105): late-joiner path. The server records the cabin seat on the passenger
	//! (DBY_CabinStateComponent); a client that receives him later runs DBY_CabinSync - simulated here on a second sedan:
	//! the wish is applied within a tick, and removed (hull restored) when the passenger disappears.
	protected void TickSync(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl)
		{
			Check(false, "shooter exists");
			EndTest();
			return;
		}

		if (m_fTime >= 1 && Once("s_seat"))
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();

		if (m_fTime >= 2 && Once("s_u"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 4.5 && Once("s_recorded"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "U -> FIRING (now " + StateName(ctrl) + ")");
			DBY_CabinStateComponent state = DBY_CabinStateComponent.Cast(m_Shooter.FindComponent(DBY_CabinStateComponent));
			Check(state != null, "DBY_CabinStateComponent on the character (Character_Base override)");
			RplComponent rpl = RplComponent.Cast(m_Vehicle.FindComponent(RplComponent));
			Check(state && rpl && state.DBY_GetVehicleId() == rpl.Id(), "server recorded the cabin vehicle on the passenger");

			// a second sedan 8 m to the side and a stand-in passenger for the "late client"
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			m_Vehicle.GetWorldTransform(params.Transform);
			params.Transform[3] = GroundAt(params.Transform[3] + params.Transform[0] * 8);
			m_Vehicle2 = GetGame().SpawnEntityPrefab(Resource.Load(SEDAN), GetGame().GetWorld(), params);
			params.Transform[3] = GroundAt(params.Transform[3] + params.Transform[0] * 4);
			m_Dummy = GetGame().SpawnEntityPrefab(Resource.Load(RIFLEMAN), GetGame().GetWorld(), params);
			Check(m_Vehicle2 && m_Dummy, "second sedan and stand-in passenger spawned");
			Log("second sedan hull layer before: " + PartLayer(m_Vehicle2, "VC_Hull1"));
		}

		if (m_fTime >= 6 && Once("s_wish"))
		{
			// seat ids are per vehicle instance (sync run 1: the first sedan's ids found no seat in the second) - use the
			// second sedan's own last cargo seat, as a real client would for the same car
			RplComponent rpl2 = RplComponent.Cast(m_Vehicle2.FindComponent(RplComponent));
			BaseCompartmentManagerComponent mgr2 = BaseCompartmentManagerComponent.Cast(m_Vehicle2.FindComponent(BaseCompartmentManagerComponent));
			array<BaseCompartmentSlot> seats2 = {};
			mgr2.GetCompartments(seats2);
			m_iSyncSeat = seats2[seats2.Count() - 1].GetCompartmentSlotID();
			m_iSyncMgr = seats2[seats2.Count() - 1].GetCompartmentMgrID();
			Physics p2 = m_Vehicle2.GetPhysics();
			int geoms2 = -1;
			if (p2)
				geoms2 = p2.GetNumGeoms();
			Log(string.Format("second sedan: physics %1, %2 colliders, seat %3/%4", p2 != null, geoms2, m_iSyncSeat, m_iSyncMgr));
			DBY_CabinSync.Set(m_Dummy, rpl2.Id(), m_iSyncSeat, m_iSyncMgr, true);
			Log("late-client wish set, wishes " + DBY_CabinSync.Count());
		}

		if (m_fTime >= 7.5 && Once("s_applied"))
		{
			bool on = DBY_Cabin.HasSeat(m_Vehicle2, m_iSyncSeat, m_iSyncMgr);
			Log("second sedan hull layer with the wish: " + PartLayer(m_Vehicle2, "VC_Hull1"));
			Check(on, "late client: cabin mode applied to the second sedan");
			Check(DBY_Cabin.HasSeat(m_Vehicle, m_ShooterSeat.GetCompartmentSlotID(), m_ShooterSeat.GetCompartmentMgrID()), "the real cabin still on (server)");
			SCR_EntityHelper.DeleteEntityAndChildren(m_Dummy);
		}

		if (m_fTime >= 9.5 && Once("s_removed"))
		{
			Check(!DBY_Cabin.IsActive(m_Vehicle2), "passenger gone on that client -> cabin removed from the second sedan");
			Check(PartLayer(m_Vehicle2, "VC_Hull1") > 0, "second sedan hull restored (layer " + PartLayer(m_Vehicle2, "VC_Hull1") + ")");
			Check(DBY_CabinSync.Count() == 0, "no wishes left");
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 12.5 && Once("s_off"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.NONE && shooter.IsInVehicle(), "U -> back in his seat (now " + StateName(ctrl) + ")");
			DBY_CabinStateComponent state2 = DBY_CabinStateComponent.Cast(m_Shooter.FindComponent(DBY_CabinStateComponent));
			Check(state2 && !state2.DBY_GetVehicleId().IsValid(), "server cleared the recorded cabin");
			Check(!DBY_Cabin.IsActive(m_Vehicle), "real sedan restored");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! gren2 experiment: switch the FireGeometry bit of the vehicle colliders whose name contains `part` off (window
	//! "open") or back on. Returns how many colliders changed.
	protected int SetPartFireGeo(string part, bool on)
	{
		return SetPartLayerBit(part, EPhysicsLayerDefs.FireGeometry, on);
	}

	//------------------------------------------------------------------------------------------------
	//! Switch one layer bit on the vehicle colliders whose name contains `part`. Returns how many changed.
	protected int SetPartLayerBit(string part, int bit, bool on)
	{
		Physics phys = m_Vehicle.GetPhysics();
		if (!phys)
			return 0;

		int changed = 0;
		for (int i = 0; i < phys.GetNumGeoms(); i++)
		{
			if (!phys.GetGeomName(i).Contains(part))
				continue;

			int layer = phys.GetGeomInteractionLayer(i);
			if (on)
				phys.SetGeomInteractionLayer(i, layer | bit);
			else
				phys.SetGeomInteractionLayer(i, layer & ~bit);
			changed++;
		}

		return changed;
	}

	//------------------------------------------------------------------------------------------------
	//! Every collider of the test vehicle: index, name, interaction layer, vehicle-local bounds.
	protected void LogVehicleGeoms(string tag)
	{
		Physics phys = m_Vehicle.GetPhysics();
		if (!phys)
			return;

		for (int i = 0; i < phys.GetNumGeoms(); i++)
		{
			vector mins, maxs;
			phys.GetGeomWorldBounds(i, mins, maxs);
			Log(string.Format("[%1] geom %2 '%3' layer %4 local bounds %5 .. %6", tag, i, phys.GetGeomName(i), phys.GetGeomInteractionLayer(i),
				m_Vehicle.CoordToLocal(mins), m_Vehicle.CoordToLocal(maxs)));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! What stops a grenade thrown out of the window: its own layer, and a trace with that layer from where it left the
	//! hand along the throw direction (hit entity + collider name).
	protected void ProbeGrenade(string tag, vector dir)
	{
		if (!m_Grenade)
			return;

		int layer = -1;
		Physics gp = m_Grenade.GetPhysics();
		if (gp)
		{
			layer = gp.GetInteractionLayer();
			Log(string.Format("[%1] grenade layer %2 velocity %3 at vehicle-local %4", tag, layer, gp.GetVelocity(), m_Vehicle.CoordToLocal(WorldPos(m_Grenade))));
		}

		array<int> masks = {layer, -1};
		array<IEntity> excluded = {m_Shooter, m_Grenade};	// ExcludeArray is a weak ref - keep the array alive here
		foreach (int mask : masks)
		{
			TraceParam tp = new TraceParam();
			tp.Start = m_vGrenadeStart;
			tp.End = m_vGrenadeStart + dir * 3;
			tp.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
			tp.LayerMask = mask;
			tp.ExcludeArray = excluded;
			float frac = GetGame().GetWorld().TraceMove(tp, null);
			Log(string.Format("[%1] trace mask %2 from the hand: %3 m, hit %4 collider '%5' (#%6)", tag, mask, frac * 3, tp.TraceEnt, tp.ColliderName, tp.ColliderIndex));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Hold any input action every frame while m_sHeldAction is set (grenade throw = hold CharacterThrowGrenade, release).
	protected void InjectHeld()
	{
		if (m_sHeldAction.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(InjectHeld);
			return;
		}

		GetGame().GetInputManager().SetActionValue(m_sHeldAction, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void HoldAction(string action)
	{
		m_sHeldAction = action;
		GetGame().GetCallqueue().Remove(InjectHeld);
		if (!action.IsEmpty())
			GetGame().GetCallqueue().CallLater(InjectHeld, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=rpg (M151) / rpgsedan (S105): the real flow with ordnance (requirements 7 + 8). U -> kneel, RPG out of
	//! the right window with a soldier standing in the backblast, then a frag grenade thrown out of the window the vanilla
	//! way (grenade in hand, hold the throw input, release). Health of the backblast soldier, the shooter, the front
	//! passenger and the car before/after ("win stupid prizes" = information, only the backblast soldier is a check).
	protected void TickOrdnance(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl)
		{
			Check(false, "shooter exists");
			EndTest();
			return;
		}

		if (m_fTime >= 1 && Once("o_seat"))
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();

		if (m_fTime >= 2 && Once("o_u"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 4.5 && Once("o_rpg"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "U -> FIRING (now " + StateName(ctrl) + ")");
			Check(SelectType(EWeaponType.WT_ROCKETLAUNCHER), "RPG selected at the firing spot");
		}

		if (m_fTime >= 7 && Once("o_rpg_ammo"))
		{
			LogState("RPG selected");
			if (Ammo() == 0)
			{
				Log("launcher empty - reloading");
				ctrl.ReloadWeapon();
			}
		}

		if (m_fTime >= 10 && Once("o_rpg_aim"))
		{
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 3));
		}

		if (m_fTime >= 12 && Once("o_rpg_ready"))
		{
			LogState("RPG aimed");
			LogVehicleGeoms("cabin");
			MuzzleTrace("RPG");
			SpawnVictimBehindMuzzle();
			m_fHpVictim = TotalHealth(m_Victim);
			m_fHpShooter = TotalHealth(m_Shooter);
			m_fHpCrew = TotalHealth(m_Passenger);
			m_fHpVehicle = TotalHealth(m_Vehicle);
			Shot("rpg_aimed_fp");
		}

		FireBurst("RPG", 13);

		if (m_fTime >= 16 && Once("o_rpg_check"))
		{
			Log(string.Format("RPG: rockets %1 -> %2", m_iAmmoBefore, Ammo()));
			Check(m_iAmmoBefore > 0 && Ammo() < m_iAmmoBefore, "RPG fired from the firing spot");
			float hv = TotalHealth(m_Victim);
			Log(string.Format("RPG health: backblast soldier %1 -> %2, shooter %3 -> %4, front passenger %5 -> %6, car %7 -> %8",
				m_fHpVictim, hv, m_fHpShooter, TotalHealth(m_Shooter), m_fHpCrew, TotalHealth(m_Passenger), m_fHpVehicle, TotalHealth(m_Vehicle)));
			if (m_sMode == "rpg")
				Check(m_Victim && hv < m_fHpVictim, "the soldier in the backblast took damage (vanilla backblast)");
			else	// closed car: the body behind him takes the backblast (rpgsedan run 1: car 6580 -> 6480)
				Check(hv < m_fHpVictim || TotalHealth(m_Vehicle) < m_fHpVehicle, "the backblast hit the car behind him or the soldier");
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "still FIRING after the RPG shot (now " + StateName(ctrl) + ")");
			ExtCam(-5, -1, 2);
		}

		if (m_fTime >= 16.5 && Once("o_rpg_ext"))
			Shot("rpg_after_ext");

		if (m_fTime >= 17 && Once("o_gren_select"))
		{
			RestoreCam();
			bool ok = SelectType(EWeaponType.WT_FRAGGRENADE);
			if (m_sMode != "rpgsedan")
				Check(ok, "frag grenade in hand at the firing spot");
		}

		// roofed car: grenades are blocked (user 2026-10-17) - the grenade must be put away, nothing thrown
		if (m_sMode == "rpgsedan")
		{
			// he tries to throw anyway with the REAL left mouse button once the grenade is fully drawn (1.3 s after the
			// select) - must not pull the pin (heli run 6) or throw
			if (m_fTime >= 19.5 && Once("o_gren_try"))
				Print("[DBY] DBY_SENDKEY mousedown");
			if (m_fTime >= 20.75 && Once("o_gren_try_release"))
				Print("[DBY] DBY_SENDKEY mouseup");

			if (m_fTime >= 21.5 && Once("o_gren_blocked"))
			{
				// rule since 2026-10-17 pm: the grenade may stay in his hand, only the throw is held back (closed car)
				LogState("grenade blocked?");
				Check(CurrentType() == EWeaponType.WT_FRAGGRENADE, "throw held back in the closed car - grenade still in his hand");
			}

			if (m_fTime >= 26 && Once("o_gren_blocked_after"))	// past a pulled pin's fuse (~4 s)
				Check(ShooterAlive() && TotalHealth(m_Shooter) >= m_fHpShooter - 0.01, "nobody hurt - no grenade thrown inside the car");

			if (m_fTime >= 27 && Once("o_back_sedan"))
			{
				ctrl.DBY_SetActive(false);
				PressAction("DBY_Toggle");
			}

			if (m_fTime >= 30 && Once("o_back_sedan_check"))
			{
				Check(ctrl.DBY_GetState() == DBY_EState.NONE && shooter.IsInVehicle(), "U -> back in his seat (now " + StateName(ctrl) + ")");
				Log("final normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
			}

			if (m_fTime >= 37 && Once("end"))
			{
				Check(IsFree(shooter), "final: normal get-out works");
				EndTest();
			}
			return;
		}

		// gren2 run 1: door fire geometry off alone did not help - the release point (x 0.30) is inside UCX_VS_Hull
		if ((m_sMode == "gren2" || m_sMode == "gren3") && m_fTime >= 18.5 && Once("o_gren2_window"))
		{
			if (m_sMode == "gren2")
				Log("gren2: right rear door fire geometry off (window open): " + SetPartFireGeo("Door_Back_Right", false) + " colliders");
			Log(m_sMode + ": upper simple hull off: " + SetPartLayerBit("UCX_VS_Hull", EPhysicsLayerDefs.VehicleSimple, false) + " colliders");
		}

		// grenade path every 0.25 s from the throw (sedan: it ended on the cabin floor)
		if (m_Grenade && m_fTime >= 19.25 && m_fTime <= 22)
		{
			Physics gpath = m_Grenade.GetPhysics();
			vector gvel;
			if (gpath)
				gvel = gpath.GetVelocity();
			Log(string.Format("grenade path: vehicle-local %1 velocity %2 parent %3", m_Vehicle.CoordToLocal(WorldPos(m_Grenade)), gvel, m_Grenade.GetParent()));
		}

		if (m_fTime >= 19 && Once("o_gren_throw"))
		{
			LogState("grenade in hand");
			BaseWeaponComponent g = Current();
			if (g && g.GetWeaponType() == EWeaponType.WT_FRAGGRENADE)
			{
				m_Grenade = g.GetOwner();
				m_vGrenadeStart = WorldPos(m_Grenade);
			}
			ctrl.DBY_SetAim(true, AimSide(90, 20));
			HoldAction("CharacterThrowGrenade");
		}

		if (m_fTime >= 20.25 && Once("o_gren_release"))
			HoldAction("");

		// sedan run 1: the grenade fell back into the car (parent CAR) - what stopped it?
		if (m_fTime >= 20.5 && Once("o_gren_probe"))
		{
			vector aimDir = m_Vehicle.VectorToParent(Vector(Math.Cos(20 * Math.DEG2RAD), Math.Sin(20 * Math.DEG2RAD), 0));
			ProbeGrenade("grenade", aimDir);
		}

		if (m_fTime >= 22 && Once("o_gren_check"))
		{
			if (m_Grenade)
			{
				vector local = m_Vehicle.CoordToLocal(WorldPos(m_Grenade));
				float moved = vector.Distance(m_vGrenadeStart, WorldPos(m_Grenade));
				Log(string.Format("grenade at vehicle-local %1, moved %2 m, parent %3", local, moved, m_Grenade.GetParent()));
				Check(moved > 3 && Math.AbsFloat(local[0]) > 1.5, "grenade thrown out of the vehicle");
			}
			else
			{
				Check(false, "grenade thrown out of the vehicle (no grenade seen in hand)");
			}
			ExtCam(6, 2, 3);
		}

		if (m_fTime >= 22.5 && Once("o_gren_ext"))
			Shot("grenade_thrown_ext");

		if (m_fTime >= 27 && Once("o_after"))
		{
			RestoreCam();
			Log(string.Format("after the grenade: shooter %1, front passenger %2, car %3, alive %4",
				TotalHealth(m_Shooter), TotalHealth(m_Passenger), TotalHealth(m_Vehicle), ShooterAlive()));
			Check(ShooterAlive(), "shooter survived his own grenade thrown out of the window");
			ctrl.DBY_SetActive(false);
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 30 && Once("o_back"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.NONE && shooter.IsInVehicle(), "U -> back in his seat (now " + StateName(ctrl) + ")");
			Log("final normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 36 && Once("end"))
		{
			Check(IsFree(shooter), "final: normal get-out works");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void StartInjectFire()
	{
		// no SetSafety here: called on a weapon already on Auto it switched it to Safety (runs 8-9); see EnsureSafetyOff
		m_iAmmoBefore = Ammo();
		m_bInjectFire = true;
		GetGame().GetCallqueue().Remove(InjectFire);
		GetGame().GetCallqueue().CallLater(InjectFire, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Every frame while m_bForceMove: an attached character whose controller fell into the fall command is put
	//! back into the normal move command.
	protected void ForceMove()
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		if (!m_bForceMove || !ctrl)
		{
			GetGame().GetCallqueue().Remove(ForceMove);
			return;
		}

		CharacterCommandHandlerComponent handler = ctrl.GetAnimationComponent().GetCommandHandler();
		if (handler && handler.GetCommandFall())
		{
			handler.StartCommand_Move();
			m_iForcedMoves++;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Vanilla no-door get-out to the seat's passenger point (standing on the seat), facing forward.
	protected void EnterFiringSpot(string tag)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();
		if (!m_ShooterSeat || !m_ShooterSeat.GetPassengerPointInfo())
		{
			Check(false, tag + ": shooter seated with a passenger point");
			return;
		}

		vector pm[4];
		m_ShooterSeat.GetPassengerPointInfo().GetWorldTransform(pm);
		vector spot[4];
		m_Vehicle.GetWorldTransform(spot);
		if (m_bSpotOnFloor)
		{
			// the vehicle floor 0.35 m in front of the seat point (trace down onto the vehicle)
			TraceParam tp = new TraceParam();
			tp.Start = pm[3] + spot[2] * 0.35 + vector.Up * 0.1;
			tp.End = tp.Start - vector.Up * 1.2;
			tp.Flags = TraceFlags.ENTS;
			tp.Exclude = m_Shooter;
			float frac = GetGame().GetWorld().TraceMove(tp, null);
			bool onVehicle = tp.TraceEnt && (tp.TraceEnt == m_Vehicle || tp.TraceEnt.GetRootParent() == m_Vehicle);
			Log(string.Format("%1 floor trace: %2 m down, on the vehicle %3", tag, frac * 1.2 - 0.1, onVehicle));
			if (onVehicle)
				pm[3] = tp.Start + (tp.End - tp.Start) * frac;
			else
				pm[3] = pm[3] + spot[2] * 0.35;
		}

		m_vSpotLocal = m_Vehicle.CoordToLocal(pm[3]);
		spot[3] = pm[3] + vector.Up * 0.05;
		bool ok = shooter.GetCompartmentAccessComponent().GetOutVehicle_NoDoor(spot, false, false);
		Log(string.Format("%1 no-door get-out to the firing spot %2 (vehicle-local) requested: %3", tag, m_vSpotLocal, ok));
	}

	//------------------------------------------------------------------------------------------------
	protected void BackToSeat()
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (m_Shooter.GetParent())
			m_Shooter.GetParent().RemoveChild(m_Shooter, true);
		bool ok = shooter.GetCompartmentAccessComponent().GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false);
		Log("back to the seat requested: " + ok);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsFree(ChimeraCharacter c)
	{
		return !c.IsInVehicle() && c.GetParent() == null && (!m_ShooterSeat || m_ShooterSeat.GetOccupant() != c);
	}

	//------------------------------------------------------------------------------------------------
	protected float HeightAboveGround(IEntity e)
	{
		vector p = e.GetOrigin();
		TraceParam tp = new TraceParam();
		tp.Start = p + vector.Up * 0.5;
		tp.End = p - vector.Up * 5;
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		tp.Exclude = e;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		return frac * 5.5 - 0.5;
	}

	//------------------------------------------------------------------------------------------------
	protected void LogSeats()
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		foreach (int i, BaseCompartmentSlot slot : slots)
		{
			string pos = "no point";
			EntitySlotInfo point = slot.GetPassengerPointInfo();
			if (point)
			{
				vector pm[4];
				point.GetWorldTransform(pm);
				pos = m_Vehicle.CoordToLocal(pm[3]).ToString();
			}
			Log(string.Format("seat %1 %2 occupant %3 passenger point (vehicle-local) %4", i, typename.EnumToString(ECompartmentType, slot.GetType()), slot.GetOccupant(), pos));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void LogFiring(string tag)
	{
		ChimeraCharacter c = ChimeraCharacter.Cast(m_Shooter);
		SCR_CharacterControllerComponent ctrl = Ctrl();
		string local = "-";
		float kmh;
		if (m_Vehicle)
		{
			local = (m_Vehicle.CoordToLocal(WorldPos(m_Shooter)) - m_vSpotLocal).ToString();
			if (m_Vehicle.GetPhysics())
				kmh = m_Vehicle.GetPhysics().GetVelocity().Length() * 3.6;
		}
		string line = string.Format("[%1] inVehicle %2 parent %3 offset from spot %4 falling %5 swimming %6 stance %7 alive %8 speed %9 km/h",
			tag, c.IsInVehicle(), m_Shooter.GetParent(), local, ctrl.IsFalling(), ctrl.IsSwimming(),
			typename.EnumToString(ECharacterStance, ctrl.GetStance()), ShooterAlive(), kmh.ToString(5, 1));
		CharacterAnimationComponent anim = ctrl.GetAnimationComponent();
		if (anim)
			line += string.Format(" linked %1 to %2 canFireWeapon %3 obstructed %4 instability %5", anim.PhysicsIsLinked(), anim.GetLinkedEntity(), ctrl.GetCanFireWeapon(), typename.EnumToString(EWeaponObstructedState, ctrl.GetWeaponObstructedState()), ctrl.DBY_GetInstability());
		Log(line);
	}

	//------------------------------------------------------------------------------------------------
	//! Every tick while driving: distance from the firing spot, falling, camera follows; a log line every second.
	protected void TrackFiring(string tag, SCR_CharacterControllerComponent ctrl)
	{
		if (!m_Vehicle)
			return;

		float offset = vector.Distance(m_Vehicle.CoordToLocal(WorldPos(m_Shooter)), m_vSpotLocal);
		if (offset > m_fMaxOffset)
			m_fMaxOffset = offset;
		if ((ctrl.IsFalling() || offset > 1.5) && !m_bFell)
		{
			m_bFell = true;
			LogFiring(tag + " FIRST FALL/OFF");
		}

		if (m_bFollowCam)
			ExtCam(5, 1, 1.2);

		if (m_fTime - m_fLastTrackLog >= 1)
		{
			m_fLastTrackLog = m_fTime;
			vector vm[4];
			m_Vehicle.GetWorldTransform(vm);
			float headingErr = vm[2][2] * m_vRunDir[0] - vm[2][0] * m_vRunDir[2];
			LogFiring(string.Format("%1 drive t=%2 headingErr %3", tag, m_fDriveTime.ToString(4, 1), headingErr.ToString(5, 2)));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void StartDrive()
	{
		CarControllerComponent cc = CarControllerComponent.Cast(m_Vehicle.FindComponent(CarControllerComponent));
		if (cc)
		{
			cc.ForceStartEngine();
			cc.SetPersistentHandBrake(false);
		}
		m_fDriveTime = 0;
		m_fMaxOffset = 0;
		m_bFell = false;
		GetGame().GetCallqueue().Remove(Drive);
		GetGame().GetCallqueue().CallLater(Drive, 50, true);
		Log("drive started (no driver, scripted inputs): 8 s straight to 40 km/h, 6 s slalom at 30 km/h, brake");
	}

	//------------------------------------------------------------------------------------------------
	//! Empty-driver-seat driving (a seated driver brakes against scripted throttle): runway heading hold, slalom, brake.
	protected void Drive()
	{
		if (!m_Vehicle || !m_Vehicle.GetPhysics())
		{
			GetGame().GetCallqueue().Remove(Drive);
			return;
		}

		m_fDriveTime += 0.05;
		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(m_Vehicle.FindComponent(VehicleWheeledSimulation));
		CarControllerComponent cc = CarControllerComponent.Cast(m_Vehicle.FindComponent(CarControllerComponent));
		if (!sim)
			return;

		float kmh = m_Vehicle.GetPhysics().GetVelocity().Length() * 3.6;
		if (m_fDriveTime > m_fStraightTime + m_fSlalomTime)
		{
			sim.SetThrottle(0);
			sim.SetSteering(0);
			sim.SetBreak(1, false);
			if (m_fDriveTime > m_fStraightTime + m_fSlalomTime + 3.5)
				GetGame().GetCallqueue().Remove(Drive);
			return;
		}

		if (cc)
			cc.SetPersistentHandBrake(false);

		bool slalom = m_fDriveTime > m_fStraightTime;
		float target = 40;
		if (slalom)
			target = 30;

		int gear = 2;
		if (kmh > 15)
			gear = 3;
		if (kmh > 28)
			gear = 4;
		gear = Math.Min(gear, 1 + sim.GearboxForwardGearsCount());
		sim.SetBreak(0, false);
		sim.SetGear(gear);
		sim.SetClutch(1);
		if (kmh < target)
			sim.SetThrottle(1);
		else
			sim.SetThrottle(0.15);

		vector vm[4];
		m_Vehicle.GetWorldTransform(vm);
		float cy = vm[2][2] * m_vRunDir[0] - vm[2][0] * m_vRunDir[2];		// (forward x runway).y > 0: runway is to the right
		float steer = Math.Clamp(cy * 3, -0.5, 0.5);
		if (slalom)
			steer = 0.6 * Math.Sin((m_fDriveTime - m_fStraightTime) * Math.PI2 / 3.0);
		sim.SetSteering(steer);
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=carry: three ways to keep an on-foot shooter at his firing spot on a moving vehicle (run 4: plain
	//! standing is left behind, SetWorldTransform carry is undone, plain attach = FALLING, no fire).
	//! V1 standing + per-frame Teleport carry, V2 attached + gravity off, V3 attached + fall command switched back to
	//! the move command every frame. Each: parked shot, drive (5 s straight to 40 km/h, 4 s slalom, brake) with a shot
	//! while moving, fired with the player's real fire input; then back to the seat. Finally the normal get-out.
	protected void TickCarry(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		m_fStraightTime = 5;
		m_fSlalomTime = 4;
		if (m_fTime >= 2 && Once("k_seats"))
			LogSeats();

		if (m_sMode == "movefire")
		{
			// run 16: run 12's P2 sequence, safety cleared once -> parked AND moving burst
			TickVariant("M1", 3, 11, ctrl);
		}
		else if (m_sMode == "link2")
		{
			// run 12: VANILLA soldier + our Character_Base riding limits (truck-bed values); stand vs crouched poses
			TickVariant("P1", 3, 10, ctrl);		// standing on the seat cushion
			TickVariant("P2", 23, 11, ctrl);	// crouched on the seat cushion
			TickVariant("P3", 43, 12, ctrl);	// crouched on the floor in front of the seat
		}
		else if (m_sMode == "link")
		{
			// run 9: no script carry at all - test shooter prefab with "Automatic linking" (3 repeats)
			TickVariant("L1", 3, 10, ctrl);
			TickVariant("L2", 23, 10, ctrl);
			TickVariant("L3", 43, 10, ctrl);
		}
		else if (m_sMode == "carry3")
		{
			// run 8: carry methods that might keep firing possible (run 7: per-frame Teleport -> canFireWeapon 0)
			TickVariant("X1", 3, 7, ctrl);		// Teleport + SetWeaponNoFireTime(0)
			TickVariant("X2", 23, 8, ctrl);		// SetMovementDirWorld(correction), no teleport
			TickVariant("X3", 43, 9, ctrl);		// Teleport only beyond 15 cm drift
		}
		else if (m_sMode == "carry2")
		{
			// run 6: Teleport carry only (W1 player fire input, W2 + vehicle point velocity, W3 controller fire)
			TickVariant("W1", 3, 4, ctrl);
			TickVariant("W2", 23, 5, ctrl);
			TickVariant("W3", 43, 6, ctrl);
		}
		else
		{
			TickVariant("V1", 3, 1, ctrl);
			TickVariant("V2", 23, 2, ctrl);
			TickVariant("V3", 43, 3, ctrl);
		}

		if (m_fTime >= 62 && Once("k_final"))
		{
			Check(shooter.IsInVehicle(), "final: back in the seat after all variants");
			Log("final normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 66 && Once("k_final_check"))
		{
			LogFiring("final");
			Check(IsFree(shooter) && !ctrl.IsFalling(), "final: normal get-out works after all variants");
		}

		if (m_fTime >= 67 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=fire: why does nothing fire? (runs 5-6: weapon goes back to Safety, canFireWeapon 0 even parked)
	//! Same rifle, five situations, each with a status line and a 1 s burst:
	//! F1 on the runway, player fire input   F2 on the runway, controller fire   F3 on the runway, input, DBY hook off
	//! F4 standing on the parked jeep (no carry), input   F5 on the parked jeep with the per-frame Teleport carry, input
	protected void TickFireIsolation(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		CompartmentAccessComponent cac = shooter.GetCompartmentAccessComponent();
		if (m_fTime >= 2 && Once("i_out"))
		{
			m_ShooterSeat = cac.GetCompartment();
			Log("normal get-out to the runway: " + cac.GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 6 && Once("i_rifle"))
		{
			Check(SelectType(EWeaponType.WT_RIFLE), "rifle selected on foot");
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
		}

		FireTrial("F1", 8, 4, ctrl);
		FireTrial("F2", 12, 6, ctrl);
		if (m_fTime >= 15.5 && Once("i_hook_off"))
			ctrl.DBY_SetActive(false);
		FireTrial("F3", 16, 4, ctrl);

		if (m_fTime >= 19.5 && Once("i_seat"))
			Log("F4 get-in for the jeep spot: " + cac.GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false));
		if (m_fTime >= 21.5 && Once("i_spot"))
			EnterFiringSpot("F4");
		if (m_fTime >= 23 && Once("i_rifle2"))
		{
			SelectType(EWeaponType.WT_RIFLE);
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
		}
		FireTrial("F4", 25, 4, ctrl);

		if (m_fTime >= 28.5 && Once("i_carry"))
		{
			m_iCarryMode = 2;
			StartCarry();
		}
		FireTrial("F5", 30, 4, ctrl);

		if (m_fTime >= 33.5 && Once("i_end"))
		{
			m_bCarry = false;
			ctrl.DBY_SetActive(false);
			BackToSeat();
		}

		if (m_fTime >= 36 && Once("i_final"))
		{
			Check(shooter.IsInVehicle(), "back in the seat");
			Log("final normal get-out requested: " + cac.GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 40 && Once("end"))
		{
			Check(IsFree(shooter), "final: normal get-out works");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Press an input action for 3 frames, like a key tap (DCL-120 lesson: test the player's real route).
	protected void PressAction(string action)
	{
		m_sInjectAction = action;
		m_iInjectFrames = 3;
		GetGame().GetCallqueue().Remove(PressStep);
		GetGame().GetCallqueue().CallLater(PressStep, 0, true);
		Log("key press: " + action);
	}

	//------------------------------------------------------------------------------------------------
	protected void PressStep()
	{
		if (m_iInjectFrames <= 0)
		{
			GetGame().GetCallqueue().Remove(PressStep);
			return;
		}

		m_iInjectFrames--;
		GetGame().GetInputManager().SetActionValue(m_sInjectAction, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected string StateName(SCR_CharacterControllerComponent ctrl)
	{
		return typename.EnumToString(DBY_EState, ctrl.DBY_GetState());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnKeyToggle(float value, EActionTrigger reason) { m_iKeyToggle++; Log("action fired: DBY_Toggle"); }
	protected void OnKeyGroupInvite(float value, EActionTrigger reason) { m_iKeyGroupInvite++; Log("action fired: GroupAcceptInvite (vanilla)"); }
	protected void OnKeyCompass(float value, EActionTrigger reason) { m_iKeyCompass++; Log("action fired: GadgetCompass (vanilla)"); }
	protected void OnKeyBinoculars(float value, EActionTrigger reason) { m_iKeyBinoculars++; Log("action fired: GadgetBinoculars (vanilla)"); }
	protected void OnKeySelectAction(float value, EActionTrigger reason) { m_iKeySelectAction++; Log("action fired: SelectAction (vanilla)"); }
	protected void OnKeyGetOut(float value, EActionTrigger reason) { m_iKeyGetOut++; Log("action fired: GetOut (vanilla, ours in the firing context)"); }

	//------------------------------------------------------------------------------------------------
	protected void KeyListeners(bool add)
	{
		InputManager input = GetGame().GetInputManager();
		if (add)
		{
			input.AddActionListener("DBY_Toggle", EActionTrigger.DOWN, OnKeyToggle);
			input.AddActionListener("GroupAcceptInvite", EActionTrigger.DOWN, OnKeyGroupInvite);
			input.AddActionListener("GadgetCompass", EActionTrigger.DOWN, OnKeyCompass);
			input.AddActionListener("GadgetBinoculars", EActionTrigger.DOWN, OnKeyBinoculars);
			input.AddActionListener("SelectAction", EActionTrigger.DOWN, OnKeySelectAction);
			input.AddActionListener("GetOut", EActionTrigger.DOWN, OnKeyGetOut);
			return;
		}

		input.RemoveActionListener("DBY_Toggle", EActionTrigger.DOWN, OnKeyToggle);
		input.RemoveActionListener("GroupAcceptInvite", EActionTrigger.DOWN, OnKeyGroupInvite);
		input.RemoveActionListener("GadgetCompass", EActionTrigger.DOWN, OnKeyCompass);
		input.RemoveActionListener("GadgetBinoculars", EActionTrigger.DOWN, OnKeyBinoculars);
		input.RemoveActionListener("SelectAction", EActionTrigger.DOWN, OnKeySelectAction);
		input.RemoveActionListener("GetOut", EActionTrigger.DOWN, OnKeyGetOut);
	}

	//------------------------------------------------------------------------------------------------
	protected void LogKeyCounts(string tag)
	{
		Log(string.Format("%1 action counts: DBY_Toggle %2, GroupAcceptInvite %3, GadgetCompass %4, GadgetBinoculars %5, SelectAction %6, GetOut %7",
			tag, m_iKeyToggle, m_iKeyGroupInvite, m_iKeyCompass, m_iKeyBinoculars, m_iKeySelectAction, m_iKeyGetOut));
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=keys: REAL keyboard presses from outside the game (DevTools/tools/send_keys_on_marker.ps1 sends a key
	//! for every "DBY_SENDKEY <key>" log line). U in the seat -> FIRING, U -> seat, U -> FIRING, X -> back + get-out;
	//! the vanilla actions on the same keys must not fire (our contexts: priority 70, flags 0xa).
	protected void TickKeys(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl)
		{
			Check(false, "shooter exists");
			EndTest();
			return;
		}

		if (m_fTime >= 1 && Once("k_listen"))
		{
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();
			KeyListeners(true);
		}

		if (m_fTime >= 2 && Once("k_u1"))
			Print("[DBY] DBY_SENDKEY u");

		if (m_fTime >= 5 && Once("k_u1_check"))
		{
			LogKeyCounts("after U #1");
			Check(m_iKeyToggle == 1, "real U key -> DBY_Toggle fired once");
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "real U key in the seat -> FIRING (now " + StateName(ctrl) + ")");
			Check(m_iKeyGroupInvite == 0, "real U key did not fire the vanilla Group Accept Invite");
			Print("[DBY] DBY_SENDKEY u");
		}

		if (m_fTime >= 8 && Once("k_u2_check"))
		{
			LogKeyCounts("after U #2");
			Check(m_iKeyToggle == 2 && shooter.IsInVehicle(), "real U key in the firing position -> back in the seat");
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "state NONE (now " + StateName(ctrl) + ")");
			Print("[DBY] DBY_SENDKEY u");
		}

		if (m_fTime >= 11 && Once("k_x"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "real U key -> FIRING again (now " + StateName(ctrl) + ")");
			Print("[DBY] DBY_SENDKEY x");
		}

		if (m_fTime >= 16 && Once("k_x_check"))
		{
			LogKeyCounts("after X");
			Check(m_iKeyGetOut >= 1, "real X key in the firing position -> GetOut fired");
			Check(IsFree(shooter) && ctrl.DBY_GetState() == DBY_EState.NONE, "X -> back to the seat + normal get-out, state NONE");
		}

		if (m_fTime >= 17 && Once("end"))
		{
			Check(m_iKeyGroupInvite == 0 && m_iKeyCompass == 0 && m_iKeyBinoculars == 0 && m_iKeySelectAction == 0,
				"no vanilla action on U / X fired during the whole test");
			KeyListeners(false);
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected ref array<int> m_aHullIdx = {};
	protected ref array<int> m_aHullLayer = {};
	protected int m_iFloorGeom = -1;

	//------------------------------------------------------------------------------------------------
	protected void LogHull(string tag)
	{
		Physics vp = m_Vehicle.GetPhysics();
		if (!vp)
			return;

		Log(string.Format("%1 vehicle response index %2, %3 geoms", tag, vp.GetResponseIndex(), vp.GetNumGeoms()));
		for (int i = 0; i < vp.GetNumGeoms(); i++)
		{
			vector mins, maxs;
			vp.GetGeomWorldBounds(i, mins, maxs);
			vector lmin = m_Vehicle.CoordToLocal(mins);
			vector lmax = m_Vehicle.CoordToLocal(maxs);
			Log(string.Format("%1 geom %2 layer %3 local pos %4 bounds %5 .. %6", tag, i, vp.GetGeomInteractionLayer(i), vp.GetGeomPosition(i), lmin, lmax));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Remove the given layer bits from every hull geom that has them (remembering the original layers).
	protected void HullRemoveBits(int bits, string tag)
	{
		Physics vp = m_Vehicle.GetPhysics();
		if (!vp)
			return;

		string changed = "";
		for (int i = 0; i < vp.GetNumGeoms(); i++)
		{
			int layer = vp.GetGeomInteractionLayer(i);
			if (!(layer & bits) || i == m_iFloorGeom)
				continue;

			if (!m_aHullIdx.Contains(i))
			{
				m_aHullIdx.Insert(i);
				m_aHullLayer.Insert(layer);
			}
			vp.SetGeomInteractionLayer(i, layer & ~bits);
			changed += i.ToString() + " ";
		}
		Log(string.Format("%1 removed bits %2 from geoms %3", tag, bits, changed));
	}

	//------------------------------------------------------------------------------------------------
	protected void HullRestore()
	{
		Physics vp = m_Vehicle.GetPhysics();
		if (!vp)
			return;

		foreach (int k, int idx : m_aHullIdx)
			vp.SetGeomInteractionLayer(idx, m_aHullLayer[k]);
		if (m_iFloorGeom >= 0)
			vp.SetGeomInteractionLayer(m_iFloorGeom, 0);
		Log("hull restored, drive-by floor disabled");
	}

	//------------------------------------------------------------------------------------------------
	//! An invisible box in the vehicle's own physics, its top at the seat point (characters stand on it).
	protected void AddSeatFloor()
	{
		Physics vp = m_Vehicle.GetPhysics();
		if (!vp)
			return;

		vector frame[4];
		Math3D.MatrixIdentity4(frame);
		frame[3] = m_vSpotLocal - vector.Up * 0.05;
		m_iFloorGeom = vp.AddGeom("dby_floor", PhysicsGeom.CreateBox(Vector(0.6, 0.1, 0.6)), frame,
			"{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat", EPhysicsLayerDefs.VehicleComplex);
		Log(string.Format("seat floor geom %1 at vehicle-local %2", m_iFloorGeom, frame[3]));
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=sedanhull: run 22 showed the S105 hull is solid (cabin not hollow) -> he is pushed onto the roof.
	//! T1: switch off the VehicleComplex hull pieces for characters, put him back on the cushion. T2: also VehicleSimple +
	//! an invisible floor box at the seat. Shots, a parked burst, a drive, restore.
	protected void TickSedanHull(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		m_fStraightTime = 5;
		m_fSlalomTime = 4;
		if (m_fTime >= 2 && Once("h_u"))
		{
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();
			SetSpotFromSeat();
			LogHull("seated");
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 4.5 && Once("h_rifle"))
		{
			LogFiring("H after U");
			SelectType(EWeaponType.WT_RIFLE);
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
		}

		// ---- T1: VehicleComplex pieces off for characters
		if (m_fTime >= 6 && Once("h_t1"))
		{
			HullRemoveBits(EPhysicsLayerDefs.VehicleComplex, "T1");
			TeleportToSeatPoint(0.05);
		}

		if (m_fTime >= 6.5 && m_fTime < 8.5 && Math.AbsFloat(m_fTime * 2 - Math.Round(m_fTime * 2)) < 0.01)
			LogFiring("T1");

		// ---- T2: VehicleSimple pieces off too + invisible floor at the seat
		if (m_fTime >= 8.5 && Once("h_t2"))
		{
			HullRemoveBits(EPhysicsLayerDefs.VehicleSimple, "T2");
			AddSeatFloor();
			TeleportToSeatPoint(0.05);
		}

		if (m_fTime >= 9 && m_fTime < 11 && Math.AbsFloat(m_fTime * 2 - Math.Round(m_fTime * 2)) < 0.01)
			LogFiring("T2");

		if (m_fTime >= 11 && Once("h_cam"))
			ExtCam(3, 0.3, 0.3);

		if (m_fTime >= 11.75 && Once("h_shot"))
		{
			Shot("H_T2_side_ext");
			RestoreCam();
		}

		if (m_fTime >= 12.25 && Once("h_fp"))
			Shot("H_T2_fp");

		FireBurst("H parked", 13);

		if (m_fTime >= 15 && Once("h_fire_log"))
		{
			int ammo = Ammo();
			Log(string.Format("H parked fire: ammo %1 -> %2", m_iAmmoBefore, ammo));
			Check(ammo >= 0 && ammo < m_iAmmoBefore, "fires from inside the sedan (parked)");
			LogFiring("H before drive");
			m_bFollowCam = true;
			StartDrive();
		}

		if (m_fTime >= 15.5 && m_fTime < 28)
			TrackFiring("H drive", ctrl);

		if (m_fTime >= 18 && Once("h_drive_shot"))
			Shot("H_driving_ext");

		if (m_fTime >= 23 && Once("h_slalom_shot"))
			Shot("H_slalom_ext");

		if (m_fTime >= 28 && Once("h_restore"))
		{
			Log(string.Format("H RESULT: max offset %1 m, fell/unlinked %2, state %3", m_fMaxOffset, m_bFell, StateName(ctrl)));
			m_bFollowCam = false;
			RestoreCam();
			ctrl.DBY_SetActive(false);
			if (ctrl.DBY_GetState() == DBY_EState.FIRING)
				PressAction("DBY_Toggle");
		}

		if (m_fTime >= 30 && Once("h_hull_back"))
		{
			HullRestore();
			LogHull("restored");
		}

		if (m_fTime >= 31 && Once("h_seat"))
		{
			Check(shooter.IsInVehicle(), "back in the seat");
			Log("normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 37 && Once("end"))
		{
			LogFiring("H final");
			Check(IsFree(shooter), "normal get-out works");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	// -dbytest=sedanbox: rough replacement collision (hollow cabin) while the car's own character hulls are off
	protected ref array<int> m_aAddedGeoms = {};
	protected IEntity m_BoxHelper;
	protected int m_iGeomsBefore;
	protected string m_sBoxMethod = "none";

	//------------------------------------------------------------------------------------------------
	//! Box centres + sizes in vehicle space for the S105 (from run 23's hull bounds): cabin floor (top 0.30), side walls
	//! up to the window line, engine-bay block, boot block. No roof slab (a kneeling soldier is taller than the cabin).
	protected void RoughBoxes(out array<vector> centres, out array<vector> sizes)
	{
		centres = {Vector(0, 0.27, -0.3), Vector(-0.75, 0.62, -0.3), Vector(0.75, 0.62, -0.3), Vector(0, 0.64, 1.9), Vector(0, 0.64, -2.2)};
		sizes = {Vector(1.5, 0.06, 3.2), Vector(0.06, 0.64, 3.2), Vector(0.06, 0.64, 3.2), Vector(1.5, 0.7, 1.2), Vector(1.5, 0.7, 0.6)};
	}

	//------------------------------------------------------------------------------------------------
	protected int AddBox(Physics body, string name, vector centre, vector size)
	{
		vector frame[4];
		Math3D.MatrixIdentity4(frame);
		frame[3] = centre;
		return body.AddGeom(name, PhysicsGeom.CreateBox(size), frame, "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat", EPhysicsLayerDefs.VehicleComplex);
	}

	//------------------------------------------------------------------------------------------------
	//! Method 1: AddGeom on the car's own physics (count must grow). Method 2: a helper entity with a static body holding
	//! the boxes, attached to the car with MERGE_PHYSICS.
	protected void AddRoughCollision()
	{
		Physics vp = m_Vehicle.GetPhysics();
		array<vector> centres;
		array<vector> sizes;
		RoughBoxes(centres, sizes);
		m_iGeomsBefore = vp.GetNumGeoms();
		int first = AddBox(vp, "dby_box0", centres[0], sizes[0]);
		int after = vp.GetNumGeoms();
		Log(string.Format("method 1: AddGeom returned %1, geoms %2 -> %3, GetGeom(dby_box0) %4", first, m_iGeomsBefore, after, vp.GetGeom("dby_box0")));
		if (after > m_iGeomsBefore)
		{
			m_sBoxMethod = "AddGeom on the car";
			m_aAddedGeoms.Insert(vp.GetGeom("dby_box0"));
			for (int i = 1; i < centres.Count(); i++)
			{
				string name = "dby_box" + i.ToString();
				AddBox(vp, name, centres[i], sizes[i]);
				m_aAddedGeoms.Insert(vp.GetGeom(name));
			}
			Log(string.Format("method 1 OK: geoms now %1, added %2", vp.GetNumGeoms(), m_aAddedGeoms.Count()));
			return;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		m_Vehicle.GetWorldTransform(params.Transform);
		m_BoxHelper = GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
		Physics hp = Physics.CreateStatic(m_BoxHelper, EPhysicsLayerDefs.VehicleComplex);
		if (!hp)
		{
			Log("method 2: CreateStatic failed");
			return;
		}

		for (int j = 0; j < centres.Count(); j++)
			AddBox(hp, "dby_box" + j.ToString(), centres[j], sizes[j]);
		Log(string.Format("method 2: helper body geoms %1", hp.GetNumGeoms()));
		m_Vehicle.AddChild(m_BoxHelper, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.MERGE_PHYSICS);
		m_sBoxMethod = "helper entity merged";
		Log(string.Format("method 2: car geoms %1 -> %2 after the merge", m_iGeomsBefore, vp.GetNumGeoms()));
	}

	//------------------------------------------------------------------------------------------------
	//! Concept test (run 25): a real collider instead of AddGeom (run 24: added geoms do not collide) - a vanilla flat prop
	//! merged into the car's physics as a child, its top at cabin-floor height under the shooter's seat.
	protected void AddPlateFloor()
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		m_Vehicle.GetWorldTransform(params.Transform);
		m_BoxHelper = GetGame().SpawnEntityPrefab(Resource.Load("{FF0C83DC021733AB}Prefabs/Props/Agriculture/StablePlate_01.et"), GetGame().GetWorld(), params);
		if (!m_BoxHelper)
		{
			Log("plate spawn failed");
			return;
		}

		vector mins, maxs;
		m_BoxHelper.GetBounds(mins, maxs);
		Log(string.Format("plate local bounds %1 .. %2", mins, maxs));
		// top of the plate at vehicle-local y 0.30, centred under the seat point
		vector local = Vector(m_vSpotLocal[0] - (mins[0] + maxs[0]) * 0.5, 0.30 - maxs[1], m_vSpotLocal[2] - (mins[2] + maxs[2]) * 0.5);
		params.Transform[3] = m_Vehicle.CoordToParent(local);
		m_BoxHelper.SetWorldTransform(params.Transform);
		Physics vp = m_Vehicle.GetPhysics();
		int before = vp.GetNumGeoms();
		m_Vehicle.AddChild(m_BoxHelper, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM | EAddChildFlags.MERGE_PHYSICS);
		m_sBoxMethod = "vanilla plate merged";
		Physics pp = m_BoxHelper.GetPhysics();
		int plateLayer = -1;
		if (pp && pp.GetNumGeoms() > 0)
			plateLayer = pp.GetGeomInteractionLayer(0);
		Log(string.Format("plate merged: car geoms %1 -> %2, plate physics %3 layer %4, plate origin vehicle-local %5", before, vp.GetNumGeoms(), pp != null, plateLayer, m_Vehicle.CoordToLocal(WorldPos(m_BoxHelper))));
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveRoughCollision()
	{
		Physics vp = m_Vehicle.GetPhysics();
		foreach (int idx : m_aAddedGeoms)
		{
			if (vp && idx >= 0)
				vp.SetGeomInteractionLayer(idx, 0);
		}

		if (m_BoxHelper)
		{
			m_Vehicle.RemoveChild(m_BoxHelper, false);
			delete m_BoxHelper;
		}
		Log("rough collision removed (" + m_sBoxMethod + ")");
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=sedanbox: hollow-cabin rough collision + the car's character hulls off -> kneel on the cabin floor
	//! (legs into the seat, head in the cabin, rifle at window height); fire parked + moving; back; restore.
	protected void TickSedanBox(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		m_fStraightTime = 5;
		m_fSlalomTime = 4;
		if (m_fTime >= 1.5 && Once("b_add"))
		{
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();
			SetSpotFromSeat();
			m_iGeomsBefore = m_Vehicle.GetPhysics().GetNumGeoms();
			if (m_sMode == "sedanplate")
				AddPlateFloor();
			else
				AddRoughCollision();
		}

		if (m_fTime >= 3 && Once("b_hull_off"))
		{
			// only the car's original pieces: indices below the count before our boxes
			Physics vp = m_Vehicle.GetPhysics();
			string changed = "";
			for (int i = 0; i < m_iGeomsBefore; i++)
			{
				int layer = vp.GetGeomInteractionLayer(i);
				if (!(layer & EPhysicsLayerDefs.VehicleComplex))
					continue;
				m_aHullIdx.Insert(i);
				m_aHullLayer.Insert(layer);
				vp.SetGeomInteractionLayer(i, layer & ~EPhysicsLayerDefs.VehicleComplex);
				changed += i.ToString() + " ";
			}
			Log("car character hulls off: geoms " + changed);
		}

		if (m_fTime >= 3.5 && Once("b_u"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 4 && m_fTime < 6 && Math.AbsFloat(m_fTime * 2 - Math.Round(m_fTime * 2)) < 0.01)
			LogFiring("B settling");

		if (m_fTime >= 6 && Once("b_check"))
		{
			LogFiring("B kneeling?");
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "FIRING (now " + StateName(ctrl) + ")");
			vector local = m_Vehicle.CoordToLocal(WorldPos(m_Shooter));
			Log(string.Format("B feet at vehicle-local height %1 (cabin floor top 0.30, seat point %2, roof ~1.5)", local[1], m_vSpotLocal[1]));
			Check(local[1] < 0.6, "inside the cabin, not on the roof");
			SelectType(EWeaponType.WT_RIFLE);
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
		}

		if (m_fTime >= 7 && Once("b_cam"))
			ExtCam(3, 0.3, 0.3);

		if (m_fTime >= 7.75 && Once("b_shot"))
		{
			Shot("B_side_ext");
			ExtCam(-3, 0.3, 0.3);
		}

		if (m_fTime >= 8.5 && Once("b_shot2"))
		{
			Shot("B_other_side_ext");
			RestoreCam();
		}

		if (m_fTime >= 9 && Once("b_fp"))
			Shot("B_fp");

		FireBurst("B parked", 9.5);

		if (m_fTime >= 11.5 && Once("b_parked_log"))
		{
			int ammoParked = Ammo();
			Log(string.Format("B parked fire: ammo %1 -> %2", m_iAmmoBefore, ammoParked));
			Check(ammoParked >= 0 && ammoParked < m_iAmmoBefore, "fires from inside the sedan (parked)");
			m_bFollowCam = true;
			StartDrive();
		}

		if (m_fTime >= 12 && m_fTime < 25)
			TrackFiring("B drive", ctrl);

		if (m_fTime >= 14.5 && Once("b_drive_shot"))
			Shot("B_driving_ext");

		if (m_fTime >= 15 && Once("b_cam_off"))
		{
			m_bFollowCam = false;	// injected inputs need the player camera (runs 13-17)
			RestoreCam();
		}

		FireBurst("B moving", 15.5);

		if (m_fTime >= 17.5 && Once("b_moving_log"))
		{
			int ammoMoving = Ammo();
			Log(string.Format("B moving fire: ammo %1 -> %2", m_iAmmoBefore, ammoMoving));
			Check(ammoMoving >= 0 && ammoMoving < m_iAmmoBefore, "fires from inside the sedan while driving");
			m_bFollowCam = true;
		}

		if (m_fTime >= 20 && Once("b_slalom_shot"))
			Shot("B_slalom_ext");

		if (m_fTime >= 25 && Once("b_back"))
		{
			Log(string.Format("B RESULT: max offset %1 m, fell/unlinked %2, state %3, boxes: %4", m_fMaxOffset, m_bFell, StateName(ctrl), m_sBoxMethod));
			Check(!m_bFell, "stayed linked inside the cabin while driving");
			m_bFollowCam = false;
			RestoreCam();
			ctrl.DBY_SetActive(false);
			if (ctrl.DBY_GetState() == DBY_EState.FIRING)
				PressAction("DBY_Toggle");
		}

		if (m_fTime >= 27.5 && Once("b_restore"))
		{
			Check(shooter.IsInVehicle(), "back in the seat");
			RemoveRoughCollision();
			HullRestore();
			Log("normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 33 && Once("end"))
		{
			LogFiring("B final");
			Check(IsFree(shooter), "normal get-out works");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int m_iPhysStance = -1;		//!< forced every frame while >= 0 (collider index on the anim component)

	//------------------------------------------------------------------------------------------------
	protected void ForcePhysStance()
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		if (m_iPhysStance < 0 || !ctrl)
		{
			GetGame().GetCallqueue().Remove(ForcePhysStance);
			return;
		}

		ctrl.GetAnimationComponent().PhysicsSetStance(m_iPhysStance);
	}

	//------------------------------------------------------------------------------------------------
	protected void TeleportToSeatPoint(float up)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		vector pm[4];
		m_ShooterSeat.GetPassengerPointInfo().GetWorldTransform(pm);
		vector tm[4];
		m_Vehicle.GetWorldTransform(tm);
		tm[3] = pm[3] + vector.Up * up;
		shooter.Teleport(tm);
		Log(string.Format("teleported to the seat point %1 m", up));
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=sedanpose: run 21 - the crouch capsule (1.4 m) does not fit under the sedan roof (pushed onto the roof),
	//! and the interaction mask is not the collision filter. Try the small "vehicle" collider (0.4 x 0.85 x 0.4, collider
	//! index 6 in Character_Base's list?) forced every frame + the lowest dynamic crouch, back on the cushion; then the
	//! same with the collider shifted up 0.25 m (body sinks into the seat). Shots + drive.
	protected void TickSedanPose(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		m_fStraightTime = 5;
		m_fSlalomTime = 4;
		CharacterAnimationComponent anim = ctrl.GetAnimationComponent();
		if (m_fTime >= 2 && Once("p_u"))
		{
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();
			SetSpotFromSeat();
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 4.5 && Once("p_rifle"))
		{
			LogFiring("P after U (roof?)");
			SelectType(EWeaponType.WT_RIFLE);
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
		}

		// ---- 1: vehicle collider + lowest crouch, on the cushion
		if (m_fTime >= 6 && Once("p_small"))
		{
			m_iPhysStance = 6;
			GetGame().GetCallqueue().Remove(ForcePhysStance);
			GetGame().GetCallqueue().CallLater(ForcePhysStance, 0, true);
			Log(string.Format("P1 CanSetDynamicStance(0) %1", ctrl.CanSetDynamicStance(0)));
			ctrl.SetDynamicStance(0);
			TeleportToSeatPoint(0.05);
		}

		if (m_fTime >= 6.5 && m_fTime < 8 && Math.AbsFloat(m_fTime * 2 - Math.Round(m_fTime * 2)) < 0.01)
			LogFiring("P1 small collider");

		if (m_fTime >= 8 && Once("p_small_cam"))
		{
			Log(string.Format("P1 dynamic stance %1 stance %2", ctrl.GetDynamicStance(), typename.EnumToString(ECharacterStance, ctrl.GetStance())));
			ExtCam(3, 0.3, 0.3);
		}

		if (m_fTime >= 8.75 && Once("p_small_shot"))
		{
			Shot("P1_small_collider_ext");
			RestoreCam();
		}

		if (m_fTime >= 9.25 && Once("p_small_fp"))
			Shot("P1_small_collider_fp");

		// ---- 2: same, collider shifted up 0.25 m and the character 0.2 m lower (legs into the cushion)
		if (m_fTime >= 10 && Once("p_offset"))
		{
			anim.PhysicsSetCollisionOffset(Vector(0, 0.25, 0));
			TeleportToSeatPoint(-0.2);
		}

		if (m_fTime >= 10.5 && m_fTime < 12 && Math.AbsFloat(m_fTime * 2 - Math.Round(m_fTime * 2)) < 0.01)
			LogFiring("P2 offset collider");

		if (m_fTime >= 12 && Once("p_offset_cam"))
			ExtCam(3, 0.3, 0.3);

		if (m_fTime >= 12.75 && Once("p_offset_shot"))
		{
			Shot("P2_offset_ext");
			RestoreCam();
		}

		if (m_fTime >= 13.25 && Once("p_offset_fp"))
			Shot("P2_offset_fp");

		if (m_fTime >= 14 && Once("p_drive"))
		{
			LogFiring("P before drive");
			m_bFollowCam = true;
			StartDrive();
		}

		if (m_fTime >= 14.5 && m_fTime < 27)
			TrackFiring("P drive", ctrl);

		if (m_fTime >= 17 && Once("p_drive_shot"))
			Shot("P3_driving_ext");

		if (m_fTime >= 22 && Once("p_slalom_shot"))
			Shot("P4_slalom_ext");

		if (m_fTime >= 27 && Once("p_restore"))
		{
			Log(string.Format("P RESULT: max offset %1 m, fell/unlinked %2, state %3", m_fMaxOffset, m_bFell, StateName(ctrl)));
			m_bFollowCam = false;
			RestoreCam();
			ctrl.DBY_SetActive(false);
			m_iPhysStance = -1;
			anim.PhysicsSetCollisionOffset(vector.Zero);
			if (ctrl.DBY_GetState() == DBY_EState.FIRING)
				PressAction("DBY_Toggle");
		}

		if (m_fTime >= 30 && Once("p_seat"))
		{
			Check(shooter.IsInVehicle(), "back in the seat");
			Log("normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 36 && Once("end"))
		{
			LogFiring("P final");
			Check(IsFree(shooter), "normal get-out works");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int m_iCharLayerOrig = -1;

	//------------------------------------------------------------------------------------------------
	protected void LogLayers(string tag)
	{
		Physics cp = m_Shooter.GetPhysics();
		Physics vp = m_Vehicle.GetPhysics();
		if (cp)
			Log(string.Format("%1 character layer mask %2 (vehicle bits on: %3)", tag, cp.GetInteractionLayer(),
				cp.HasInteractionEnabled(EPhysicsLayerDefs.Vehicle | EPhysicsLayerDefs.VehicleSimple | EPhysicsLayerDefs.VehicleComplex)));
		else
			Log(tag + " character has no Physics");

		if (!vp)
			return;

		string geoms = "";
		int n = Math.Min(vp.GetNumGeoms(), 24);
		for (int i = 0; i < n; i++)
			geoms += string.Format("%1:%2 ", i, vp.GetGeomInteractionLayer(i));
		Log(string.Format("%1 vehicle body mask %2, %3 geoms: %4", tag, vp.GetInteractionLayer(), vp.GetNumGeoms(), geoms));
		Log(string.Format("%1 layer bits: Vehicle %2 VehicleSimple %3 VehicleComplex %4 Character %5 CharNoCollide %6 CharCollide %7",
			tag, EPhysicsLayerDefs.Vehicle, EPhysicsLayerDefs.VehicleSimple, EPhysicsLayerDefs.VehicleComplex,
			EPhysicsLayerDefs.Character, EPhysicsLayerDefs.CharNoCollide, EPhysicsLayerDefs.CharCollide));
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=sedancol: run 20 put the sedan shooter ON the roof (his body overlapped it). Does removing the vehicle
	//! bits from his physics interaction mask let him sit lower (legs in the seat, head + rifle at window height) and
	//! still ride? U -> roof; layers logged; mask change; settle; teleport lower; drive; restore; U back; get-out.
	protected void TickSedanCollision(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		m_fStraightTime = 5;
		m_fSlalomTime = 4;
		if (m_fTime >= 2 && Once("c_u"))
		{
			m_ShooterSeat = shooter.GetCompartmentAccessComponent().GetCompartment();
			SetSpotFromSeat();
			LogLayers("seated");
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 4.5 && Once("c_roof"))
		{
			LogFiring("C after U");
			LogLayers("firing");
			SelectType(EWeaponType.WT_RIFLE);
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
			ExtCam(3, 0.3, 0.3);
		}

		if (m_fTime >= 5.25 && Once("c_roof_shot"))
		{
			Shot("C1_after_U_ext");
			RestoreCam();
		}

		if (m_fTime >= 6 && Once("c_mask"))
		{
			Physics cp = m_Shooter.GetPhysics();
			if (cp)
			{
				m_iCharLayerOrig = cp.GetInteractionLayer();
				int veh = EPhysicsLayerDefs.Vehicle | EPhysicsLayerDefs.VehicleSimple | EPhysicsLayerDefs.VehicleComplex;
				cp.SetInteractionLayer(m_iCharLayerOrig & ~veh);
				LogLayers("vehicle bits removed");
			}
		}

		if (m_fTime >= 6.5 && m_fTime < 9.5 && Math.AbsFloat(m_fTime * 2 - Math.Round(m_fTime * 2)) < 0.01)
			LogFiring("C settle");

		if (m_fTime >= 9.5 && Once("c_lower"))
		{
			ExtCam(3, 0.3, 0.3);
			vector pm[4];
			m_ShooterSeat.GetPassengerPointInfo().GetWorldTransform(pm);
			vector tm[4];
			m_Vehicle.GetWorldTransform(tm);
			tm[3] = pm[3] - vector.Up * 0.25;
			shooter.Teleport(tm);
			Log("C teleported 0.25 m below the seat point (legs into the cushion)");
		}

		if (m_fTime >= 10 && m_fTime < 13 && Math.AbsFloat(m_fTime * 2 - Math.Round(m_fTime * 2)) < 0.01)
			LogFiring("C lowered");

		if (m_fTime >= 10.25 && Once("c_lower_shot"))
			Shot("C2_lowered_ext");

		if (m_fTime >= 11 && Once("c_lower_shot2"))
		{
			RestoreCam();
			Shot("C3_lowered_fp");
		}

		if (m_fTime >= 13 && Once("c_drive"))
		{
			LogFiring("C before drive");
			m_bFollowCam = true;
			StartDrive();
		}

		if (m_fTime >= 13.5 && m_fTime < 26)
			TrackFiring("C drive", ctrl);

		if (m_fTime >= 16 && Once("c_drive_shot"))
			Shot("C4_driving_ext");

		if (m_fTime >= 21 && Once("c_slalom_shot"))
			Shot("C5_slalom_ext");

		if (m_fTime >= 26 && Once("c_restore"))
		{
			Log(string.Format("C RESULT: max offset %1 m, fell/unlinked %2, state %3", m_fMaxOffset, m_bFell, StateName(ctrl)));
			m_bFollowCam = false;
			RestoreCam();
			ctrl.DBY_SetActive(false);
			Physics cp2 = m_Shooter.GetPhysics();
			if (cp2 && m_iCharLayerOrig >= 0)
				cp2.SetInteractionLayer(m_iCharLayerOrig);
			LogLayers("restored");
			if (ctrl.DBY_GetState() == DBY_EState.FIRING)
				PressAction("DBY_Toggle");
		}

		if (m_fTime >= 29 && Once("c_seat"))
		{
			Check(shooter.IsInVehicle(), "back in the seat after the sedan run");
			Log("normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 35 && Once("end"))
		{
			LogFiring("C final");
			Check(IsFree(shooter), "normal get-out works after the sedan run");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Sum of all hit zone health of an entity and its parts (-1 = no damage manager).
	protected float TotalHealth(IEntity e)
	{
		if (!e)
			return -1;

		SCR_DamageManagerComponent dm = SCR_DamageManagerComponent.GetDamageManager(e);
		if (!dm)
			return -1;

		array<HitZone> zones = {};
		dm.GetAllHitZonesInHierarchy(zones);
		float sum = 0;
		foreach (HitZone hz : zones)
			sum += hz.GetHealth();
		return sum;
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=rules: server settings (requirement 21) on the M151 - settings file written with defaults, refusal
	//! without an allowed weapon and in a disabled vehicle type, then a burst forward (through the front passenger and
	//! the car) with own-vehicle damage + friendly fire OFF (nothing may lose health) and ON (vanilla: damage).
	protected void TickRules(SCR_CharacterControllerComponent ctrl)
	{
		DBY_Settings s = DBY_Settings.Get();
		if (m_fTime >= 1 && Once("ru_file"))
		{
			DBY_DamageRules.s_bLogDamage = true;	// run 44: no health lost even with the rules ON - do hits arrive?
			Check(FileIO.FileExists(DBY_Settings.FILE), "settings file " + DBY_Settings.FILE + " written");
			s.AllowPistols = false;
			s.AllowRiflesAndEquivalent = false;
			s.AllowLaunchers = false;
			s.AllowThrowables = false;
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 3.5 && Once("ru_noweapon"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "refused without an allowed weapon (now " + StateName(ctrl) + ")");
			s.AllowPistols = true;
			s.AllowRiflesAndEquivalent = true;
			s.AllowLaunchers = true;
			s.AllowThrowables = true;
			s.AllowLandVehicles = false;
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 6 && Once("ru_noland"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "refused in a land vehicle with land vehicles off (now " + StateName(ctrl) + ")");
			s.AllowLandVehicles = true;
			s.AllowOwnVehicleDamage = false;
			s.AllowFriendlyFireInVehicle = false;
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 8.5 && Once("ru_firing"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "allowed again -> FIRING (now " + StateName(ctrl) + ")");
			SelectType(EWeaponType.WT_RIFLE);
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimAt(ChimeraCharacter.Cast(m_Passenger).EyePosition() - vector.Up * 0.08));	// his head (rules run 2: the chest is behind the M151 seat back, which stops the bullets)
			m_fHpVehicle = TotalHealth(m_Vehicle);
			m_fHpCrew = TotalHealth(m_Passenger);
		}

		// re-aim at his chest with the rifle raised (the muzzle position is known now)
		if ((m_fTime >= 9.25 && Once("ru_aim1")) || (m_fTime >= 11.75 && Once("ru_aim2")))
		{
			vector chest = ChimeraCharacter.Cast(m_Passenger).EyePosition() - vector.Up * 0.08;
			ctrl.DBY_SetAim(true, AimAt(chest));
			Log(string.Format("RU aim at the front passenger's head (vehicle-local %1)", m_Vehicle.CoordToLocal(chest)));
		}

		FireBurst("RU blocked", 9.5);

		// user 2026-10-17: "you aimed for the ground on both sides" - log where the weapon really points during each burst
		if ((m_fTime >= 10.75 && Once("ru_state1")) || (m_fTime >= 13 && Once("ru_state2")))
		{
			LogState("RU during burst");
			Log(string.Format("RU shooter at vehicle-local %1, passenger eye at %2", m_Vehicle.CoordToLocal(ChimeraCharacter.Cast(m_Shooter).EyePosition()),
				m_Vehicle.CoordToLocal(ChimeraCharacter.Cast(m_Passenger).EyePosition())));
		}
		if (m_fTime >= 11.5 && Once("ru_blocked_check"))
		{
			MuzzleTrace("RU blocked");
			float hv = TotalHealth(m_Vehicle);
			float hc = TotalHealth(m_Passenger);
			Log(string.Format("RU blocked: ammo %1 -> %2, vehicle health %3 -> %4, front passenger %5 -> %6", m_iAmmoBefore, Ammo(), m_fHpVehicle, hv, m_fHpCrew, hc));
			Check(Ammo() < m_iAmmoBefore, "RU blocked: the burst was fired");
			// run 45: the bullets arrive as KINETIC events on the car (~7-10 each, under its damage threshold - no
			// health lost even in vanilla), so the proof is the filter's own count
			Log(string.Format("RU blocked: %1 damage events discarded by the rules", DBY_DamageRules.s_iBlocked));
			Check(DBY_DamageRules.s_iBlocked > 0, "rules OFF: the hits on the own vehicle/crew were discarded");
			Check(hv >= m_fHpVehicle - 0.01, "own-vehicle damage OFF: the car lost no health");
			Check(hc >= m_fHpCrew - 0.01, "friendly fire in vehicle OFF: the front passenger lost no health");
			s.AllowOwnVehicleDamage = true;
			s.AllowFriendlyFireInVehicle = true;
			DBY_DamageRules.s_iBlocked = 0;
			m_fHpVehicle = hv;
			m_fHpCrew = hc;
		}

		FireBurst("RU allowed", 12);
		if (m_fTime >= 14 && Once("ru_allowed_check"))
		{
			float hv2 = TotalHealth(m_Vehicle);
			float hc2 = TotalHealth(m_Passenger);
			Log(string.Format("RU allowed: ammo %1 -> %2, vehicle health %3 -> %4, front passenger %5 -> %6", m_iAmmoBefore, Ammo(), m_fHpVehicle, hv2, m_fHpCrew, hc2));
			Log(string.Format("RU allowed: %1 damage events discarded by the rules", DBY_DamageRules.s_iBlocked));
			Check(Ammo() < m_iAmmoBefore && DBY_DamageRules.s_iBlocked == 0, "rules ON (vanilla): the same burst passes unfiltered");
			Check(hc2 < m_fHpCrew, "rules ON: the burst hits the front passenger (friendly fire)");
			ctrl.DBY_SetActive(false);
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 17 && Once("end"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "back in the seat (now " + StateName(ctrl) + ")");
			DBY_Settings.Reset();
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=bind: what the running game has bound to DBY_Toggle (keyboard + gamepad), the conflicts, the contexts;
	//! then a D-pad-routed press: DBY_Toggle injected while seated must start drive-by (listener + context path).
	protected void TickBind(SCR_CharacterControllerComponent ctrl)
	{
		if (m_fTime >= 1 && Once("b_bindings"))
		{
			InputBinding binding = GetGame().GetInputManager().CreateUserBinding();
			if (!binding)
			{
				Check(false, "InputBinding available");
				EndTest();
				return;
			}

			// req 17a split (2026-10-17): U = DBY_Toggle (keyboard), D-pad down single tap = DBY_TogglePad (gamepad);
			// the vanilla D-pad down actions (compass double tap, binoculars hold) must still be bound
			array<string> actions = {"DBY_Toggle", "DBY_TogglePad", "GadgetCompass", "GadgetBinoculars"};
			array<EInputDeviceType> devices = {EInputDeviceType.KEYBOARD, EInputDeviceType.GAMEPAD};
			foreach (string action : actions)
			{
				bool keyU = false;
				bool padDown = false;
				foreach (EInputDeviceType device : devices)
				{
					// InputBinding.GetPresets crashed the game (access violation, runs 42 + 43, also for DBY_TogglePad) -
					// use the preset names from the configs instead
					array<string> presets = {"click", "gamepad:click", "select", "gamepad:select", ""};
					foreach (string preset : presets)
					{
						array<string> found = {};
						binding.GetBindings(action, found, device, preset, false);
						if (found.IsEmpty())
							continue;

						string list = "";
						foreach (string b : found)
							list += b + " ";
						Log(string.Format("%1 %2 preset '%3': %4", action, typename.EnumToString(EInputDeviceType, device), preset, list));
						if (device == EInputDeviceType.GAMEPAD && list.Contains("pad_down"))
							padDown = true;
						if (device == EInputDeviceType.KEYBOARD && list.Contains("KC_U"))
							keyU = true;

						array<int> indices = {};
						array<string> conflicts = {};
						array<string> conflictPresets = {};
						binding.GetConflicts(action, indices, conflicts, conflictPresets, device, preset);
						string conflictList = "";
						foreach (string cf : conflicts)
							conflictList += cf + " ";
						Log(string.Format("%1 %2 conflicts: %3", action, typename.EnumToString(EInputDeviceType, device), conflictList));
					}
				}

				if (action == "DBY_Toggle")
				{
					Check(keyU, "U is bound to DBY_Toggle");
					Check(!padDown, "DBY_Toggle no longer uses D-pad down");
				}
				else
				{
					Check(padDown, "D-pad down is bound to " + action);
				}
			}

			array<string> contexts = {"DBY_SeatContext", "DBY_FiringContext", "DBY_PadContext"};
			foreach (string ctxName : contexts)
				Check(binding.FindContext(ctxName) != null, "input context " + ctxName + " exists");
		}

		if (m_fTime >= 2 && Once("b_press"))
		{
			ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
			Check(shooter && shooter.IsInVehicle(), "seated before the press");
			PressAction("DBY_TogglePad");
		}

		if (m_fTime >= 4.5 && Once("b_state"))
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "the D-pad toggle starts drive-by (now " + StateName(ctrl) + ")");

		if (m_fTime >= 5 && Once("b_back"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 8 && Once("end"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "second press returns to the seat (now " + StateName(ctrl) + ")");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Adaptive 2 s burst with the player's fire input, starting at t0: if no round has left after 0.4 s, clear the
	//! automatic safety; after 0.8 s, leave a Safety fire mode. Logs every step (runs 7-13: the weapon's safety state
	//! after selection is not predictable from script). Returns nothing - check Ammo() against m_iAmmoBefore after t0+2.
	protected void FireBurst(string tag, float t0)
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		if (!ctrl)
			return;

		if (m_fTime >= t0 && Once(tag + "_fb_start"))
		{
			Log(string.Format("%1 burst: mode %2 canFireWeapon %3", tag, FireModeName(), ctrl.GetCanFireWeapon()));
			StartInjectFire();
		}

		// a trigger already held when the safety comes off does not fire (run 14) - release, then press again
		if (m_fTime >= t0 + 0.5 && Once(tag + "_fb_auto") && Ammo() == m_iAmmoBefore)
		{
			Log(string.Format("%1 no shot yet (mode %2) -> SetSafety(false, true) %3, trigger released", tag, FireModeName(), ctrl.SetSafety(false, true)));
			m_bInjectFire = false;
		}

		if (m_fTime >= t0 + 0.75 && Once(tag + "_fb_repress") && !m_bInjectFire)
			RepressFire();

		if (m_fTime >= t0 + 1 && Once(tag + "_fb_mode") && Ammo() == m_iAmmoBefore)
		{
			Log(tag + " still no shot, mode " + FireModeName());
			EnsureSafetyOff(tag);
			m_bInjectFire = false;
		}

		if (m_fTime >= t0 + 1.25 && Once(tag + "_fb_repress2") && !m_bInjectFire)
			RepressFire();

		if (m_fTime >= t0 + 1.75 && Once(tag + "_fb_stop"))
			m_bInjectFire = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Press the fire input again without resetting m_iAmmoBefore (the burst's start count).
	protected void RepressFire()
	{
		m_bInjectFire = true;
		GetGame().GetCallqueue().Remove(InjectFire);
		GetGame().GetCallqueue().CallLater(InjectFire, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	protected string FireModeName()
	{
		BaseWeaponComponent w = Current();
		if (!w)
			return "no weapon";

		return typename.EnumToString(EWeaponFiremodeType, w.GetCurrentFireModeType());
	}

	//------------------------------------------------------------------------------------------------
	//! Firing spot reference for TrackFiring: the shooter's own seat point.
	protected void SetSpotFromSeat()
	{
		if (!m_ShooterSeat || !m_ShooterSeat.GetPassengerPointInfo())
			return;

		vector pm[4];
		m_ShooterSeat.GetPassengerPointInfo().GetWorldTransform(pm);
		m_vSpotLocal = m_Vehicle.CoordToLocal(pm[3]);
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=real: the mod's own flow (DBY_DriveBy.c), driven by the player's keys:
	//! U -> crouched firing spot, fire parked + while driving; U -> back in the seat; U again, then the vanilla
	//! get-out key -> back to the seat + normal get-out; get in, U, GM-style move 6 m away -> the watchdog ends drive-by
	//! cleanly (reservation released) and he can get in again.
	protected void TickReal(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		CompartmentAccessComponent cac = shooter.GetCompartmentAccessComponent();
		m_fStraightTime = 5;
		m_fSlalomTime = 4;

		// ---- 1: U in the seat -> crouched firing spot
		if (m_fTime >= 2 && Once("r_seat"))
		{
			m_ShooterSeat = cac.GetCompartment();
			SetSpotFromSeat();
			SelectType(EWeaponType.WT_RIFLE);
			PressAction("DBY_Toggle");
		}

		if (m_fTime >= 4.5 && Once("r_firing"))
		{
			LogFiring("R1 after U");
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "U in the seat -> state FIRING (now " + StateName(ctrl) + ")");
			Check(!shooter.IsInVehicle(), "out of the seat");
			Check(ctrl.GetStance() == ECharacterStance.CROUCH, "crouched at the firing spot");
			Check(m_ShooterSeat.IsReservedBy(m_Shooter), "his seat is reserved for him");
			Check(SelectType(EWeaponType.WT_RIFLE), "rifle in hands at the firing spot");
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
			ExtCam(2.5, 0.3, 0.2);
		}

		if (m_fTime >= 5.25 && Once("r_pose"))
		{
			Shot("R1_pose_ext");
			ExtCam(-2.5, 0.3, 0.2);
		}

		if (m_fTime >= 5.5 && Once("r_pose2"))
		{
			Shot("R1_pose_other_side_ext");
			ExtCam(2, -2.5, 0.6);
		}

		if (m_fTime >= 5.75 && Once("r_pose3"))
		{
			Shot("R1_pose_rear_ext");
			RestoreCam();
		}

		if (m_fTime >= 5.9 && Once("r_pose_fp"))
			Shot("R1_pose_fp");

		FireBurst("R1 parked", 6);

		// run 28: the FP shots showed the dashboard and muzzle smoke ahead of the car - where does he look and shoot?
		if (m_fTime >= 7.25 && Once("r_aimlog"))
		{
			LogState("R1 parked aim");
			MuzzleTrace("R1 parked aim");
			CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
			if (cam)
			{
				vector cm[4];
				cam.GetWorldTransform(cm);
				Log(string.Format("[R1 parked aim] camera %1 pos (vehicle-local) %2 dir %3", cam, m_Vehicle.CoordToLocal(cm[3]), m_Vehicle.VectorToLocal(cm[2])));
			}
			Log(string.Format("[R1 parked aim] shooter pos (vehicle-local) %1", m_Vehicle.CoordToLocal(WorldPos(m_Shooter))));
		}

		if (m_fTime >= 8 && Once("r_drive"))
		{
			int ammoParked = Ammo();
			Log(string.Format("R1 parked fire: ammo %1 -> %2", m_iAmmoBefore, ammoParked));
			Check(ammoParked >= 0 && ammoParked < m_iAmmoBefore, "fires at the firing spot (parked)");
			// drift is measured from where he kneels now (in a roofed car that is the cabin floor, not seat + 0.05)
			m_vSpotLocal = m_Vehicle.CoordToLocal(WorldPos(m_Shooter));
			m_bFollowCam = m_sMode != "sway";
			StartDrive();
		}

		if (m_fTime >= 8 && m_fTime < 20)
			TrackFiring("R1", ctrl);

		// -dbytest=sway: player camera all the time (a script camera pauses the character's input processing, so the
		// instability froze in runs 46-47) - instability, speed and vehicle rotation every 0.25 s
		if (m_sMode == "sway" && m_fTime >= 8 && m_fTime < 20)
		{
			Physics vp = m_Vehicle.GetPhysics();
			if (vp)
				Log(string.Format("SWAY speed %1 km/h yawrate %2 instability %3", (vp.GetVelocity().Length() * 3.6).ToString(5, 1),
					m_Vehicle.VectorToLocal(vp.GetAngularVelocity())[1].ToString(5, 2), ctrl.DBY_GetInstability().ToString(5, 3)));
		}

		if (m_fTime >= 8.25 && Once("r_shot_drive"))
			Shot("R1_driving_ext");

		if (m_fTime >= 10.5 && Once("r_cam_off"))
		{
			m_bFollowCam = false;	// injected inputs need the player camera (runs 13-17)
			RestoreCam();
		}

		FireBurst("R1 moving", 11);

		if (m_fTime >= 13.25 && Once("r_cam_on"))
			m_bFollowCam = m_sMode != "sway";

		if (m_fTime >= 13 && Once("r_move_fire_log"))
		{
			int ammoMoving = Ammo();
			Log(string.Format("R1 fire while driving: ammo %1 -> %2", m_iAmmoBefore, ammoMoving));
			Check(ammoMoving >= 0 && ammoMoving < m_iAmmoBefore, "fires while driving");
			Shot("R1_slalom_ext");
		}

		if (m_fTime >= 20 && Once("r_drive_end"))
		{
			Log(string.Format("R1 RESULT: max offset %1 m, fell/unlinked %2, state %3", m_fMaxOffset, m_bFell, StateName(ctrl)));
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING && m_fMaxOffset < 0.5, "still FIRING at his spot after the drive");
			m_bFollowCam = false;
			RestoreCam();
			ctrl.DBY_SetActive(false);
		}

		// ---- 2: U in the firing position -> back in the seat
		if (m_fTime >= 21 && Once("r_back"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 24 && Once("r_back_check"))
		{
			Check(shooter.IsInVehicle() && cac.GetCompartment() == m_ShooterSeat, "U again -> back in HIS seat");
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "state NONE after returning (now " + StateName(ctrl) + ")");
			Check(!m_ShooterSeat.IsReserved() || m_ShooterSeat.GetOccupant() == m_Shooter, "reservation released / seat his");
		}

		// ---- 3: U, then the vanilla get-out key -> back to the seat + normal get-out
		if (m_fTime >= 25 && Once("r_out2"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 28 && Once("r_getout"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "FIRING again (now " + StateName(ctrl) + ")");
			PressAction("GetOut");
		}

		if (m_fTime >= 33.5 && Once("r_getout_check"))
		{
			LogFiring("R3 after get-out key");
			Check(IsFree(shooter) && !ctrl.IsFalling(), "get-out key in the firing position -> out of the vehicle the normal way");
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "state NONE after get-out (now " + StateName(ctrl) + ")");
			Check(!m_ShooterSeat.IsReserved(), "seat not reserved any more");
			Log("R4 get-in (teleport) requested: " + cac.GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false));
		}

		// run 33: the sedan's animated get-out (door) can still be running at t=33 and the get-in is refused - retry
		if (m_fTime >= 34 && Once("r_getin_retry") && !shooter.IsInVehicle())
			Log("R4 get-in (teleport) retry: " + cac.GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false));

		// ---- 4: GM-style move while FIRING -> watchdog ends drive-by, he can get in again
		if (m_fTime >= 35 && Once("r_out3"))
			PressAction("DBY_Toggle");

		if (m_fTime >= 37.5 && Once("r_gm_move"))
		{
			Check(ctrl.DBY_GetState() == DBY_EState.FIRING, "FIRING before the GM move (now " + StateName(ctrl) + ")");
			vector tm[4];
			m_Shooter.GetWorldTransform(tm);
			vector vm[4];
			m_Vehicle.GetWorldTransform(vm);
			tm[3] = GroundAt(tm[3] + vm[0] * 6);
			shooter.Teleport(tm);
			Log("R4 GM-style move 6 m to the side");
		}

		if (m_fTime >= 40 && Once("r_gm_check"))
		{
			LogFiring("R4 after GM move");
			Check(ctrl.DBY_GetState() == DBY_EState.NONE, "watchdog ended drive-by after the GM move (now " + StateName(ctrl) + ")");
			Check(!m_ShooterSeat.IsReserved(), "seat released after the GM move");
		}

		// run 13: still "falling" 2.5 s after the move and the get-in was refused - how long does it last?
		if (m_fTime >= 38 && m_fTime < 50 && m_fGroundedAt < 0)
		{
			if (!ctrl.IsFalling() && IsFree(shooter))
			{
				m_fGroundedAt = m_fTime;
				LogFiring("R4 grounded");
				Log(string.Format("R4 standing on the ground %1 s after the GM move", m_fTime - 37.5));
				Log("R4 normal get-in requested: " + cac.GetInVehicle(m_Vehicle, m_ShooterSeat, true, -1, ECloseDoorAfterActions.INVALID, false));
			}
			else if (Math.AbsFloat(m_fTime - Math.Round(m_fTime)) < 0.01)
			{
				LogFiring("R4 waiting");
			}
		}

		if (m_fTime >= 50 && Once("r_ground_check"))
			Check(m_fGroundedAt > 0, "standing on the ground within 12 s of the GM move");

		if (m_fGroundedAt > 0 && m_fTime >= m_fGroundedAt + 3 && Once("r_final"))
		{
			Check(shooter.IsInVehicle(), "gets back in after the GM move");
			Log("final normal get-out requested: " + cac.GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if ((m_fGroundedAt > 0 && m_fTime >= m_fGroundedAt + 10) || m_fTime >= 60)
		{
			if (Once("end"))
			{
				LogFiring("R5 final");
				Check(IsFree(shooter), "final: normal get-out works");
				EndTest();
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! -dbytest=linkfire: linked on the parked jeep (test prefab), four fire routes in a row (run 10: linked, Auto,
	//! canFireWeapon 1, still no shot; run 7 F4 fired with SetSafety(false,false) right before the input).
	//! G1 input only, G2 SetSafety(false,false) + input, G3 SetSafety(false,true) + input, G4 controller fire.
	protected void TickLinkFire(SCR_CharacterControllerComponent ctrl)
	{
		ChimeraCharacter shooter = ChimeraCharacter.Cast(m_Shooter);
		if (!shooter || !ctrl || !m_Vehicle)
		{
			Check(false, "vehicle and shooter still exist");
			EndTest();
			return;
		}

		if (m_fTime >= 2 && Once("g_out"))
			EnterFiringSpot("G");

		if (m_fTime >= 3.5 && Once("g_rifle"))
		{
			Check(SelectType(EWeaponType.WT_RIFLE), "G: rifle selected");
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
			EnsureSafetyOff("G early");
		}

		LinkFireTrial("G1", 6, 0, ctrl);
		LinkFireTrial("G2", 9, 1, ctrl);
		LinkFireTrial("G3", 12, 2, ctrl);
		LinkFireTrial("G4", 15, 3, ctrl);

		if (m_fTime >= 18 && Once("g_back"))
		{
			ctrl.DBY_SetActive(false);
			BackToSeat();
		}

		if (m_fTime >= 20 && Once("g_getout"))
			Log("final normal get-out requested: " + shooter.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));

		if (m_fTime >= 24 && Once("end"))
		{
			Check(IsFree(shooter), "final: normal get-out works");
			EndTest();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! route 0 input, 1 SetSafety(false,false) + input, 2 SetSafety(false,true) + input, 3 controller SetFireWeaponWanted
	protected void LinkFireTrial(string tag, float t0, int route, SCR_CharacterControllerComponent ctrl)
	{
		if (m_fTime >= t0 && Once(tag + "_go"))
		{
			BaseWeaponComponent w = Current();
			string modeBefore = "-";
			if (w)
				modeBefore = typename.EnumToString(EWeaponFiremodeType, w.GetCurrentFireModeType());
			bool safetyResult;
			if (route == 1)
				safetyResult = ctrl.SetSafety(false, false);
			if (route == 2)
				safetyResult = ctrl.SetSafety(false, true);
			string modeAfter = "-";
			if (w)
				modeAfter = typename.EnumToString(EWeaponFiremodeType, w.GetCurrentFireModeType());
			CharacterAnimationComponent anim = ctrl.GetAnimationComponent();
			bool linked;
			if (anim)
				linked = anim.PhysicsIsLinked();
			Log(string.Format("%1 route %2: linked %3 canFireWeapon %4 mode %5 -> SetSafety %6 -> %7", tag, route,
				linked, ctrl.GetCanFireWeapon(), modeBefore, safetyResult, modeAfter));
			m_iAmmoBefore = Ammo();
			if (route == 3)
			{
				ctrl.DBY_SetFire(true);
			}
			else
			{
				m_bInjectFire = true;
				GetGame().GetCallqueue().Remove(InjectFire);
				GetGame().GetCallqueue().CallLater(InjectFire, 0, true);
			}
		}

		if (m_fTime >= t0 + 1 && Once(tag + "_stop"))
		{
			m_bInjectFire = false;
			if (route == 3)
				ctrl.DBY_SetFire(false);
		}

		if (m_fTime >= t0 + 2 && Once(tag + "_log"))
		{
			int after = Ammo();
			BaseWeaponComponent w2 = Current();
			string modeEnd = "-";
			if (w2)
				modeEnd = typename.EnumToString(EWeaponFiremodeType, w2.GetCurrentFireModeType());
			Log(string.Format("%1 ammo %2 -> %3, mode now %4", tag, m_iAmmoBefore, after, modeEnd));
			Check(after >= 0 && after < m_iAmmoBefore, tag + ": fired while linked");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Status line, safety off, 1 s burst (kind 6 = controller fire, else player input), ammo check.
	protected void FireTrial(string tag, float t0, int kind, SCR_CharacterControllerComponent ctrl)
	{
		if (m_fTime >= t0 && Once(tag + "_start"))
		{
			BaseWeaponComponent w = Current();
			string mode = "-";
			if (w)
				mode = typename.EnumToString(EWeaponFiremodeType, w.GetCurrentFireModeType());
			LogFiring(tag);
			Log(string.Format("%1 before: weapon %2 raised %3 canFire %4 canFireWeapon %5 mode %6 floor %7", tag, w != null,
				ctrl.IsWeaponRaised(), ctrl.CanFire(), ctrl.GetCanFireWeapon(), mode, HeightAboveGround(m_Shooter)));
			StartFire(tag, kind);
		}

		if (m_fTime >= t0 + 0.5 && Once(tag + "_mid"))
		{
			BaseWeaponComponent w2 = Current();
			string mode2 = "-";
			if (w2)
				mode2 = typename.EnumToString(EWeaponFiremodeType, w2.GetCurrentFireModeType());
			CharacterInputContext ictx = ctrl.GetInputContext();
			bool pulling;
			if (ictx)
				pulling = ictx.WeaponIsPullingTrigger();
			Log(string.Format("%1 during: canFireWeapon %2 mode %3 pullTrigger %4 fireAction %5", tag, ctrl.GetCanFireWeapon(), mode2,
				pulling, GetGame().GetInputManager().GetActionValue("CharacterFire")));
		}

		if (m_fTime >= t0 + 1 && Once(tag + "_stop"))
			StopFire(kind);

		if (m_fTime >= t0 + 1.75 && Once(tag + "_log"))
		{
			int after = Ammo();
			Log(string.Format("%1 ammo %2 -> %3", tag, m_iAmmoBefore, after));
			Check(after >= 0 && after < m_iAmmoBefore, tag + ": rifle fired");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! One carry variant starting at t0 (kind 1 = Teleport carry, 2 = attach + gravity off, 3 = attach + force move).
	protected void TickVariant(string tag, float t0, int kind, SCR_CharacterControllerComponent ctrl)
	{
		if (m_fTime < t0)
			return;

		m_bSpotOnFloor = (kind == 12);
		if (Once(tag + "_out"))
			EnterFiringSpot(tag);

		if (kind >= 10 && m_fTime >= t0 + 2.5 && Once(tag + "_pose_cam"))
			ExtCam(2.5, 0.3, 0.2);

		if (kind >= 10 && m_fTime >= t0 + 2.75 && Once(tag + "_pose_shot"))
		{
			Shot(tag + "_pose_ext");
			RestoreCam();
		}

		if (m_fTime >= t0 + 1.5 && Once(tag + "_apply"))
		{
			if (kind >= 10)
			{
				Log(tag + ": no carry - the engine's own character linking only");
				if (kind >= 11)
				{
					ctrl.SetStanceChange(ECharacterStanceChange.STANCECHANGE_TOCROUCH);
					Log(tag + ": crouch requested");
				}
			}
			else if (kind == 1 || kind >= 4)
			{
				m_iCarryMode = 2;
				if (kind == 8)
					m_iCarryMode = 3;
				if (kind == 9)
					m_iCarryMode = 4;
				m_bCarryVelocity = (kind == 5);
				m_bResetNoFire = (kind == 7);
				StartCarry();
			}
			else
			{
				m_Vehicle.AddChild(m_Shooter, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
				Log(tag + " attached: " + (m_Shooter.GetParent() == m_Vehicle));
				if (kind == 2)
				{
					Physics phys = m_Shooter.GetPhysics();
					if (phys)
						Log(tag + " gravity off: " + phys.EnableGravity(false));
					else
						Log(tag + " character has no Physics");
				}
				else
				{
					m_iForcedMoves = 0;
					m_bForceMove = true;
					GetGame().GetCallqueue().Remove(ForceMove);
					GetGame().GetCallqueue().CallLater(ForceMove, 0, true);
				}
			}

			Check(SelectType(EWeaponType.WT_RIFLE), tag + ": rifle selected");
			ctrl.DBY_SetActive(true);
			ctrl.DBY_SetAim(true, AimSide(90, 0));
			EnsureSafetyOff(tag + " early");		// the switch takes a moment (run 7)
		}

		if (m_fTime >= t0 + 3 && Once(tag + "_parked"))
		{
			LogFiring(tag + " parked");
			LogState(tag);
			Shot(tag + "_parked_fp");
			StartFire(tag, kind);
		}

		if (m_fTime >= t0 + 3.75 && Once(tag + "_parked_stop"))
			StopFire(kind);

		if (m_fTime >= t0 + 4.5 && Once(tag + "_drive"))
		{
			int ammoParked = Ammo();
			Log(string.Format("%1 parked fire (player input): ammo %2 -> %3", tag, m_iAmmoBefore, ammoParked));
			Check(ammoParked >= 0 && ammoParked < m_iAmmoBefore, tag + ": fires parked with the player's fire input");
			m_bFollowCam = true;
			StartDrive();
		}

		if (m_fTime >= t0 + 5 && m_fTime < t0 + 17)
			TrackFiring(tag, ctrl);

		if (m_fTime >= t0 + 5.25 && Once(tag + "_shot_start"))
			Shot(tag + "_start_ext");

		// run 16: the moving burst never fired while the follow camera (script camera) was active -> player camera
		if (m_fTime >= t0 + 7.5 && Once(tag + "_move_cam_off"))
		{
			m_bFollowCam = false;
			RestoreCam();
		}

		if (m_fTime >= t0 + 8 && Once(tag + "_move_fire"))
		{
			LogFiring(tag + " moving burst");
			StartFire(tag, kind);
		}

		if (m_fTime >= t0 + 8.75 && Once(tag + "_move_fire_stop"))
			StopFire(kind);

		if (m_fTime >= t0 + 9.25 && Once(tag + "_move_cam_on"))
			m_bFollowCam = true;

		if (m_fTime >= t0 + 9.5 && Once(tag + "_move_fire_log"))
		{
			int ammoMoving = Ammo();
			Log(string.Format("%1 fire while driving: ammo %2 -> %3", tag, m_iAmmoBefore, ammoMoving));
			Check(ammoMoving >= 0 && ammoMoving < m_iAmmoBefore, tag + ": fires while driving");
			Shot(tag + "_straight_ext");
		}

		if (m_fTime >= t0 + 12 && Once(tag + "_shot_slalom"))
			Shot(tag + "_slalom_ext");

		if (m_fTime >= t0 + 17 && Once(tag + "_end"))
		{
			LogFiring(tag + " end");
			Log(string.Format("%1 RESULT: max offset from the firing spot %2 m, falling/fell off seen %3, forced moves %4", tag, m_fMaxOffset, m_bFell, m_iForcedMoves));
			Check(m_fMaxOffset < 0.5, tag + ": stays at the firing spot while driving");
			Check(!m_bFell, tag + ": never falling while driving");
			m_bCarry = false;
			m_bCarryVelocity = false;
			m_bForceMove = false;
			StopFire(kind);
			if (kind == 2 && m_Shooter.GetPhysics())
				m_Shooter.GetPhysics().EnableGravity(true);
			ctrl.DBY_SetActive(false);
			m_bFollowCam = false;
			RestoreCam();
			BackToSeat();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity WeaponOfType(EWeaponType wanted)
	{
		array<WeaponSlotComponent> slots = {};
		Ctrl().GetWeaponManagerComponent().GetWeaponsSlots(slots);
		foreach (WeaponSlotComponent slot : slots)
		{
			IEntity e = slot.GetWeaponEntity();
			if (!e)
				continue;

			BaseWeaponComponent w = BaseWeaponComponent.Cast(e.FindComponent(BaseWeaponComponent));
			if (w && w.GetWeaponType() == wanted)
				return e;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Aiming angles (radians) pointing `yawDeg` to the vehicle's right of its heading and `pitchDeg` up.
	//! Aim angles from the shooter's muzzle (else his eye) at a world point (rules test: the front passenger's chest -
	//! the fixed "forward, 25 deg down" aim missed him by ~1 cm, user 2026-10-17).
	protected vector AimAt(vector target)
	{
		ChimeraCharacter c = ChimeraCharacter.Cast(m_Shooter);
		vector from = c.EyePosition();
		vector muzzle[4];
		if (Ctrl() && Ctrl().GetWeaponManagerComponent() && Ctrl().GetWeaponManagerComponent().GetCurrentMuzzleTransform(muzzle))
			from = muzzle[3];
		vector d = (target - from).Normalized();
		return Vector(Math.Atan2(d[0], d[2]), Math.Asin(Math.Clamp(d[1], -1, 1)), 0);
	}

	//------------------------------------------------------------------------------------------------
	protected vector AimSide(float yawDeg, float pitchDeg)
	{
		// built from the vehicle's own axes (helidoor run 5: GetYawPitchRoll after the flight's turn gave an aim ~108 deg
		// off, into the cabin); aim yaw = atan2(x, z) of the world direction (sedan/M151 logs: local right = yaw -0.26 rad)
		float yr = yawDeg * Math.DEG2RAD;
		float pr = pitchDeg * Math.DEG2RAD;
		vector d = m_Vehicle.VectorToParent(Vector(Math.Sin(yr) * Math.Cos(pr), Math.Sin(pr), Math.Cos(yr) * Math.Cos(pr)));
		return Vector(Math.Atan2(d[0], d[2]), Math.Asin(Math.Clamp(d[1], -1, 1)), 0);
	}

	//------------------------------------------------------------------------------------------------
	protected BaseWeaponComponent Current()
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		if (!ctrl || !ctrl.GetWeaponManagerComponent())
			return null;

		return ctrl.GetWeaponManagerComponent().GetCurrentWeapon();
	}

	//------------------------------------------------------------------------------------------------
	protected EWeaponType CurrentType()
	{
		BaseWeaponComponent w = Current();
		if (!w)
			return EWeaponType.WT_NONE;

		return w.GetWeaponType();
	}

	//------------------------------------------------------------------------------------------------
	protected int Ammo()
	{
		BaseWeaponComponent w = Current();
		if (!w || !w.GetCurrentMuzzle())
			return -1;

		return w.GetCurrentMuzzle().GetAmmoCount();
	}

	//------------------------------------------------------------------------------------------------
	protected bool SelectType(EWeaponType wanted)
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		if (CurrentType() == wanted)
			return true;

		array<WeaponSlotComponent> slots = {};
		ctrl.GetWeaponManagerComponent().GetWeaponsSlots(slots);
		foreach (WeaponSlotComponent slot : slots)
		{
			IEntity e = slot.GetWeaponEntity();
			if (!e)
				continue;

			BaseWeaponComponent w = BaseWeaponComponent.Cast(e.FindComponent(BaseWeaponComponent));
			if (!w || w.GetWeaponType() != wanted)
				continue;

			bool ok = ctrl.SelectWeapon(w);
			Log(string.Format("SelectWeapon %1 -> %2", e.GetPrefabData().GetPrefabName(), ok));
			return ok;
		}

		Log("no weapon of type " + typename.EnumToString(EWeaponType, wanted));
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void LogState(string tag)
	{
		SCR_CharacterControllerComponent ctrl = Ctrl();
		ChimeraCharacter c = ChimeraCharacter.Cast(m_Shooter);
		BaseWeaponComponent w = Current();
		string weaponName = "none";
		bool visible;
		if (w)
		{
			weaponName = w.GetOwner().GetPrefabData().GetPrefabName();
			visible = (w.GetOwner().GetFlags() & EntityFlags.VISIBLE) != 0;
		}

		Log(string.Format("[%1] inVehicle %2 cmdVehicle %3 weapon %4 type %5 visible %6", tag, c.IsInVehicle(),
			ctrl.GetAnimationComponent().GetCommandHandler().GetCommandVehicle() != null, weaponName,
			typename.EnumToString(EWeaponType, CurrentType()), visible));
		Log(string.Format("[%1] raised %2 ADS %3 canFire %4 canFireWeapon %5 disableWeaponControls %6 obstructed %7 ammo %8",
			tag, ctrl.IsWeaponRaised(), ctrl.IsWeaponADS(), ctrl.CanFire(), ctrl.GetCanFireWeapon(),
			ctrl.GetDisableWeaponControls(), typename.EnumToString(EWeaponObstructedState, ctrl.GetWeaponObstructedState()), Ammo()));

		CharacterInputContext ctx = ctrl.GetInputContext();
		if (ctx)
			Log(string.Format("[%1] ctx raised %2 pullTrigger %3 aimAngles(rad) %4", tag, ctx.WeaponIsRaised(), ctx.WeaponIsPullingTrigger(), ctx.GetAimingAngles()));

		CharacterAimingComponent aim = ctrl.GetAimingComponent();
		if (aim)
			Log(string.Format("[%1] aim dir (vehicle-local) %2", tag, m_Vehicle.VectorToLocal(aim.GetAimingDirectionWorld())));

		vector muzzle[4];
		if (ctrl.GetWeaponManagerComponent().GetCurrentMuzzleTransform(muzzle))
			Log(string.Format("[%1] muzzle pos (vehicle-local) %2 axes x %3 y %4 z %5", tag, m_Vehicle.CoordToLocal(muzzle[3]),
				m_Vehicle.VectorToLocal(muzzle[0]), m_Vehicle.VectorToLocal(muzzle[1]), m_Vehicle.VectorToLocal(muzzle[2])));
		else
			Log(string.Format("[%1] no muzzle transform", tag));
	}

	//------------------------------------------------------------------------------------------------
	//! What the first 100 m along the muzzle hit (own vehicle = we would shoot our own car).
	protected void MuzzleTrace(string tag)
	{
		vector muzzle[4];
		if (!Ctrl().GetWeaponManagerComponent().GetCurrentMuzzleTransform(muzzle))
			return;

		TraceParam tp = new TraceParam();
		tp.Start = muzzle[3];
		tp.End = muzzle[3] + muzzle[2] * 100;
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		tp.Exclude = m_Shooter;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		string hit = "nothing";
		if (tp.TraceEnt)
		{
			hit = tp.TraceEnt.ToString();
			if (tp.TraceEnt.GetPrefabData())
				hit = tp.TraceEnt.GetPrefabData().GetPrefabName();
			if (tp.TraceEnt == m_Vehicle || tp.TraceEnt.GetRootParent() == m_Vehicle)
				hit = "OWN VEHICLE " + hit;
		}

		Log(string.Format("[%1] muzzle trace: %2 m, hit %3", tag, frac * 100, hit));
	}

	//------------------------------------------------------------------------------------------------
	//! A USSR rifleman 4 m behind the launcher (opposite the muzzle direction), on the ground.
	protected void SpawnVictimBehindMuzzle()
	{
		vector muzzle[4];
		if (!Ctrl().GetWeaponManagerComponent().GetCurrentMuzzleTransform(muzzle))
		{
			Log("no muzzle - no backblast victim");
			return;
		}

		vector back = -muzzle[2];
		back[1] = 0;
		back.Normalize();
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(-back, vector.Up, params.Transform);
		params.Transform[3] = GroundAt(muzzle[3] + back * 4);
		m_Victim = GetGame().SpawnEntityPrefab(Resource.Load(RIFLEMAN), GetGame().GetWorld(), params);
		Log(string.Format("backblast victim at vehicle-local %1", m_Vehicle.CoordToLocal(params.Transform[3])));
	}

	//------------------------------------------------------------------------------------------------
	protected float Health(IEntity e)
	{
		if (!e)
			return -1;

		SCR_DamageManagerComponent dm = SCR_DamageManagerComponent.Cast(e.FindComponent(SCR_DamageManagerComponent));
		if (!dm)
			return -1;

		return dm.GetHealthScaled();
	}

	//------------------------------------------------------------------------------------------------
	protected void LogHealth(string tag)
	{
		Log(string.Format("health %1: shooter %2 passenger %3 victim %4 vehicle %5", tag, Health(m_Shooter), Health(m_Passenger), Health(m_Victim), Health(m_Vehicle)));
	}

	//------------------------------------------------------------------------------------------------
	//! Script camera beside the shooter: `side` m to the vehicle's right, `fwd` m ahead, `up` m above his seat.
	protected void ExtCam(float side, float fwd, float up)
	{
		vector vm[4];
		m_Vehicle.GetWorldTransform(vm);
		vector target = WorldPos(m_Shooter) + vector.Up * 0.6;
		vector eye = target + vm[0] * side + vm[2] * fwd + vector.Up * up;
		vector dir = target - eye;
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

		CameraBase current = GetGame().GetCameraManager().CurrentCamera();
		if (current != m_ScriptCam)
			m_PrevCam = current;
		m_ScriptCam.SetWorldTransform(m);
		GetGame().GetCameraManager().SetCamera(m_ScriptCam);
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreCam()
	{
		if (m_PrevCam)
			GetGame().GetCameraManager().SetCamera(m_PrevCam);
		Log("camera restored: " + (GetGame().GetCameraManager().CurrentCamera() == m_PrevCam));
	}

	//------------------------------------------------------------------------------------------------
	protected vector GroundAt(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 2, pos[2]);
		tp.End = Vector(pos[0], ground - 5, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		pos[1] = tp.Start[1] - frac * 7 + 0.3;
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
	//! Longest pair of runway marking decals: start 60 m in, heading along the runway.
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
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		Log(string.Format("TEST COMPLETE mode=%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("dbytestkeep"))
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
		if (System.IsCLIParam("dbytest") && !System.IsConsoleApp())
			DBY_AutoTest.Start();
	}
}
