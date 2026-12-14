//! Automated in-game test of the Rally Rebels and the Coyota fix (development aid). Stays in published builds (user
//! rule): it only starts with the -bvmtest command-line flag and never on dedicated servers (IsConsoleApp gate).
//! Runs only when the game is started with -bvmtest[=mode]. Modes:
//!   spawn   (default) Rebel with a full FIA crew: windshield gone, seats, trunk contents, catalog/GM checks,
//!           ambient blocker check, exterior Game Master camera shots, M249 fires, first-person gunner view
//!   probe   spawn the WCS S105 rally car and log its bones, compartment positions and slot children
//!   spawn1203  the same for the S1203 Rally Rebel (8 seats, wing on the roof)
//!   notail  S1203 Rally Rebel No-Tail: 3 seats, rear gunner gets in by animation, liftgate hidden, cargo floor and
//!           rear-opening traces, rear M249 fires at a car 15 m behind (hits it, not the own van), first-person and
//!           ADS views of the rear gunner, then a 25 s race: No-Tail vs tuned S1203 Rebel vs vanilla S1203 van
//!   yaw     gun swing check: for the S105 and the S1203 Rebel, gunner aims down the sights at a series of yaw
//!           angles (logs the real yaw of the mount bone), screenshots BVM_<n>_yaw_<car>_<deg>.bmp
//!   sight   free-standing test copies of the gun mount with different aim-camera heights: ADS screenshot of each
//!   mk19    S1203 Rally Rebel No-Tail Mk19: seats, trunk (15 M249 + 25 Mk19 boxes), Mk19 on the dash fires and hits
//!           a car 32 m ahead, ADS view, swing sweep past both limits (ADS + outside shots at the pillars), rear M249 fires
//!   mk19place  test vans with the Mk19 pushed back on the cradle by 0 / 0.12 / 0.24 / 0.36 m, a seated gunner in each:
//!           dash/hood profile at the gun line (vanilla S1203), gun bounds per van, side + close-up screenshots
//!   mk19shots  the real No-Tail Mk19 with a seated gunner, GM interface hidden: side, 45 deg front-right, front close,
//!           and from inside onto the gunner and his hands; logs the Mk19 + magazine box bounds and the hands
//!   rearshots  No-Tail rear rework + bench + compass (user 2026-10-13): crate gaps to the rear panel, front wall and dash
//!           traces, full crew (driver, both gunners, 2 on the rear bench) with hip/feet heights, rear / sliding door /
//!           side / inside shots, rear gunner first-person + ADS, driver first-person + compass close-up, compass headings
//!   compass  S1203 Rebel dash compass angle candidates (face-up tilt / yaw towards the driver), each from the driver's
//!           eye, the right side and above (judge flush fit on the panel); GM interface hidden
//!   roofshots  roof seat (No-Tail Mk19, or -bvmroofcar=rebel for the S1203 Rebel): roof profile, full crew, roof passenger
//!           hips/feet, front/side/45 shots, front gun swung to both limits, driver and roof passenger first person
//!   coyota  Integrity - Coyota Offroad (dependency, 1.8 tyre shim): old tyre config resolves, 6 base + 14 DShK/SPG-9
//!           trucks spawn on the runway (editable, wheels on the ground, tyre values), GM list has DShK/SPG-9,
//!           two trucks drive; overview screenshot
//!   photo   (-bvmonly=notail: the two No-Tail vans, =mk19: the two Mk19 vans, =notails: all four) GM icon candidates (run on GM_Eden): finds an asphalt road in a village (house clusters + RoadEntity
//!           traces), then each Rebel alone there, GM interface hidden, 45 deg front-left at eye height (1.7 m) from
//!           several distances (+ vanilla 'yellow' S105/S1203 for paint comparison, + preview of runner-up spots)
//! Logs "[BVM]" lines with PASS/FAIL verdicts, ends with "TEST COMPLETE ... failures=N" and closes the
//! game unless -bvmtestkeep is given. Screenshots go to <profile>\profile\BVM_<n>_<tag>.bmp.
class BVM_AutoTest
{
	static const ResourceName REBEL = "{EABAC4E1DD3D6929}Prefabs/Vehicles/Wheeled/S105/BVM_S105_rally_Rebel.et";
	static const ResourceName REBEL_ORANGE = "{B303960B1C507A02}Prefabs/Vehicles/Wheeled/S105/BVM_S105_rally_Rebel_Orange.et";
	static const ResourceName S1203_REBEL = "{959CBCC4BC699DD7}Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel.et";
	static const ResourceName S1203_REBEL_BLACK = "{1DFADC0EC60CA8C5}Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_Black.et";
	static const ResourceName NOTAIL = "{40A155935AAAACD9}Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail.et";
	static const ResourceName NOTAIL_BLACK = "{6FA005CEA822F3DC}Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail_Black.et";
	static const ResourceName NOTAIL_MK19 = "{6E7023475C87B0A3}Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail_Mk19.et";
	static const ResourceName NOTAIL_MK19_BLACK = "{1BF45690A1FD19B7}Prefabs/Vehicles/Wheeled/S1203/BVM_S1203_rally_Rebel_NoTail_Mk19_Black.et";
	static const ResourceName S105_YELLOW = "{A6B0D2923262E755}Prefabs/Vehicles/Wheeled/S105/S105_yellow.et";
	static const ResourceName S1203_YELLOW = "{4C79EB5FADB89B7A}Prefabs/Vehicles/Wheeled/S1203/S1203_transport_yellow.et";
	static const ResourceName RALLY = "{59769013F69B1DE9}Prefabs/Vehicles/Wheeled/S105/S105_rally_WCS.et";
	static const ResourceName RALLY_M134 = "{110949361EF8B7C5}Prefabs/Vehicles/Wheeled/S105/S105_rally_WCS_M134.et";
	static const ResourceName RALLY_M261 = "{CC22252205B0DEEE}Prefabs/Vehicles/Wheeled/S105/S105_rally_WCS_M134_M261.et";
	static const ResourceName S1203_TRANSPORT = "{D7663936ABF75FB0}Prefabs/Vehicles/Wheeled/S1203/S1203_transport_base.et";
	static const ResourceName CREW = "{84B40583F4D1B7A3}Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_Rifleman.et";

	protected static ref BVM_AutoTest s_Instance;

	protected string m_sMode;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};

	protected IEntity m_Vehicle;
	protected IEntity m_Probe;
	protected ref array<IEntity> m_aSightTurrets = {};
	protected ref array<ResourceName> m_aSightTests = {  };
	protected ref array<float> m_aSightYs = {  };
	protected ref array<IEntity> m_aCrew = {};
	protected ref array<BaseCompartmentSlot> m_aSeats = {};
	protected ref array<string> m_aSeatNames = {};
	protected int m_iBoardTries;
	protected int m_iAmmo;

	// vehicle under test (spawn / spawn1203)
	protected ResourceName m_sVehRes;
	protected int m_iExpectSeats;
	protected string m_sWinFront;
	protected string m_sWinBack;
	protected bool m_bSpoiler;
	protected vector m_vFocus;	// gunner area for close-ups, vehicle space
	protected bool m_bRearOpen;	// No-Tail: rear window (liftgate glass) removed
	protected int m_iExpectBoxes = 15;
	protected int m_iExpectMk19;
	// Mk19 front gun sweep: asked angle -> (beyond the limits on purpose: must clamp at -32 / +80)
	protected ref array<float> m_aMk19Yaw = {0, -60, -32, 40, 80, 89};

	// Mk19 placement
	protected ref array<ResourceName> m_aPlaceVans = {  };
	protected ref array<float> m_aPlaceDz = {  };
	protected ref array<IEntity> m_aPlaceEnts = {};
	protected CameraBase m_ScriptCam;
	protected vector m_vDriverEye;
	protected BaseCompartmentSlot m_RoofSeat;
	protected IEntity m_RoofCrew;
	protected vector m_vCompassPanel = "-0.327 1.065 1.70";

	// Coyota
	protected ref array<ResourceName> m_aCoyota = { "{6FA9BE7526C8EC3F}Prefabs/Vehicles/Wheeled/SR5/Civ/SR5_Red.et", "{9CD543776A016BF0}Prefabs/Vehicles/Wheeled/SR5/Civ/SR5_Randomized.et", "{A1815393E106DDE4}Prefabs/Vehicles/Wheeled/SR5/Armed/PKM/SR5_Armed_PKM_Red.et", "{AC4C7B662ED0A7E3}Prefabs/Vehicles/Wheeled/SR5/Armed/PKM/SR5_Armed_PKM_Randomized.et", "{4F89304A498E3376}Prefabs/Vehicles/Wheeled/SR5/Armed/M2HB/SR5_Armed_M2HB_Red.et", "{91080DC5BDDE8D18}Prefabs/Vehicles/Wheeled/SR5/Armed/M2HB/SR5_Armed_M2HB_Randomized.et", "{0DFF3CCFEB1257BA}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_Randomized.et", "{A06ECE752C790CFC}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_Red.et", "{F20416A25B1F8E53}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_Beige.et", "{3E261B61E07D737D}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_Blue.et", "{0ADE0C946B16F098}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_Brown.et", "{DDC435D2609ABE97}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_White.et", "{9738E3BA91DCF4BF}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_Yellow.et", "{5DEE8EB6A3BEB636}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_Randomized.et", "{281F014140158A41}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_Red.et", "{CCE7CFFE5D46A2F0}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_Beige.et", "{2B750647ED4C630E}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_Blue.et", "{C79DE7A137B7D610}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_Brown.et", "{0473A361F81C8D49}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_White.et", "{80125FA438C181C9}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_Yellow.et" };
	protected ref array<IEntity> m_aCoyotaEnts = {};
	protected ref array<float> m_aCoyotaY = {};
	static const ResourceName OLD_S1203_TYRE = "{3ADBD25950B59FE8}Prefabs/Vehicles/Wheeled/S1203/VehicleSimulationTire_S1203.conf";

	// No-Tail
	protected BaseCompartmentSlot m_RearSeat;
	protected IEntity m_RearCrew;
	protected IEntity m_Target;
	protected IEntity m_RefS1203;
	protected IEntity m_RefVanilla;
	protected float m_fTopVanilla;
	protected float m_fT80Vanilla = -1;
	protected float m_fTargetHealth;
	protected float m_fOwnHealth;
	protected ref map<IEntity, int> m_mGear = new map<IEntity, int>();
	protected float m_fTopNoTail;
	protected float m_fTopS1203;
	protected float m_fTopRally;
	protected float m_fT80NoTail = -1;
	protected float m_fT80S1203 = -1;
	protected float m_fT80Rally = -1;

	// photo mode
	protected ref array<ResourceName> m_aPhotoCars = {};
	protected ref array<string> m_aPhotoNames = {};
	protected ref array<float> m_aPhotoDist = {4};	// user 2026-10-12: 4 m is the distance
	static const float PHOTO_YAW_FRAC = 0.125;	// user framing: red line at 700 of 1600 px to the centre
	protected ref array<int> m_aPhotoSpot = {};
	protected ref array<vector> m_aVillas = {};
	protected ref array<float> m_aPhotoTargetY = {};
	protected int m_iPhotoCar = -1;
	protected float m_fPhotoT0;
	protected ref array<vector> m_aHouses = {};
	protected ref array<vector> m_aSpotPos = {};
	protected ref array<vector> m_aSpotDir = {};
	protected ref array<int> m_aSpotScore = {};
	protected int m_iPreview = -1;
	protected ref array<float> m_aYawTest = {};
	// beyond the limits on purpose: the mount must stop at S105 -45/+80 and S1203 -32/+80
	protected ref array<float> m_aYawS105 = {-60, 89};
	protected ref array<float> m_aYawS1203 = {-60, 89};
	protected int m_iYawCar = -1;
	protected float m_fYawT0;
	protected IEntity m_YawGunner;

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("bvmtest", mode);
		s_Instance = new BVM_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[BVM] scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Begin, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[BVM] t=%1 %2", m_fTime.ToString(5, 1), msg);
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
	//! GM view: the pointer starts in the window centre and hovering a vehicle opens its info card over the
	//! subject. Park it in the bottom-left corner before each shot (user rule 2026-10-12;
	//! the hover traces the world under GM toolbars too; corner verified by the DEV orchestrator).
	//! Only right before shots / camera moves (a repeating park loop is suspected of freezing "run now" launches, see
	//! CLAUDE.md); -noparkcursor turns it off.
	protected void ParkCursor()
	{
		if (System.IsCLIParam("noparkcursor"))
			return;

		MouseDeviceHandler mouse = GetGame().GetInputManager().GetMouseDeviceHandler();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!mouse || !workspace)
			return;

		float w, h;
		workspace.GetScreenSize(w, h);	// pixels, like vanilla SCR_MapCursorModule
		// corners (2 px in), bottom-left first; take the first whose view ray shows only terrain or sky
		array<float> xs = {2, 2, w - 2, w - 2};
		array<float> ys = {h - 2, 2, h - 2, 2};
		BaseWorld world = GetGame().GetWorld();
		foreach (int i, float x : xs)
		{
			vector dir;
			vector origin = workspace.ProjScreenToWorldNative(x, ys[i], dir, world);
			TraceParam tp = new TraceParam();
			tp.Start = origin;
			tp.End = origin + dir * 120;
			tp.Flags = TraceFlags.ENTS;	// entities only: a ray that hits none ends on terrain or sky
			world.TraceMove(tp, null);
			if (!tp.TraceEnt)
			{
				mouse.SetCursorPosition(x, ys[i]);
				return;
			}
		}

		mouse.SetCursorPosition(2, h - 2);
		Log("ParkCursor: every corner shows an entity - check this shot for the GM info card");
	}


	//------------------------------------------------------------------------------------------------
	protected void Shot(string tag)
	{
		ParkCursor();
		m_iShot++;
		string path = string.Format("$profile:BVM_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	protected ref array<vector> m_aRunwayMarks = {};
	protected bool m_bHaveBase;
	protected vector m_vBasePos;
	protected vector m_vBaseFwd;

	//------------------------------------------------------------------------------------------------
	protected bool CollectRunwayMark(IEntity e)
	{
		VObject obj = e.GetVObject();
		if (obj && obj.GetResourceName().Contains("Markings/Runway/Runway_Line"))
			m_aRunwayMarks.Insert(e.GetOrigin());

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Test area: on the runway (flat, no trees) if the world has one, else in front of the start camera.
	protected void FindBase()
	{
		m_bHaveBase = true;
		BaseWorld world = GetGame().GetWorld();
		vector mins, maxs;
		world.GetBoundBox(mins, maxs);
		world.QueryEntitiesByAABB(mins, maxs, CollectRunwayMark);
		if (m_aRunwayMarks.Count() >= 2)
		{
			m_vBaseFwd = m_aRunwayMarks[1] - m_aRunwayMarks[0];
			m_vBaseFwd[1] = 0;
			m_vBaseFwd.Normalize();
			// "dist 20" lands on the first runway mark
			m_vBasePos = m_aRunwayMarks[0] - m_vBaseFwd * 20;
			Log("test area: runway at " + m_aRunwayMarks[0].ToString());
			return;
		}

		vector cam[4];
		world.GetCurrentCamera(cam);
		m_vBaseFwd = cam[2];
		m_vBaseFwd[1] = 0;
		m_vBaseFwd.Normalize();
		if (m_vBaseFwd.LengthSq() < 0.1)
			m_vBaseFwd = vector.Forward;

		m_vBasePos = cam[3];
		Log("test area: no runway, in front of the start camera");
	}

	//------------------------------------------------------------------------------------------------
	//! Ground position `dist` metres ahead in the test area, `side` metres to its right.
	protected void GroundFrame(float dist, float side, out vector mat[4])
	{
		if (!m_bHaveBase)
			FindBase();

		BaseWorld world = GetGame().GetWorld();
		vector fwd = m_vBaseFwd;
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, mat);
		vector pos = m_vBasePos + fwd * dist + mat[0] * side;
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
		if (m_sMode == "probe")
		{
			// reference cars to measure: WCS S105 rally (wing) and the vanilla S1203 passenger van
			m_Vehicle = SpawnAt(RALLY, 20, 0);
			m_Probe = SpawnAt(S1203_TRANSPORT, 20, 8);
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		if (m_sMode == "sight")
		{
			BeginSight();
			return;
		}

		if (m_sMode == "yaw")
		{
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		if (m_sMode == "photo" || m_sMode == "photo_preview")
		{
			BeginPhoto();
			return;
		}

		if (m_sMode == "coyota")
		{
			BeginCoyota();
			return;
		}

		if (m_sMode == "mk19place")
		{
			BeginMk19Place();
			return;
		}

		if (m_sMode == "compass")
		{
			// a seated driver is possessed so the script camera can be used (the GM camera stays outside the cab)
			m_Vehicle = SpawnAt(S1203_REBEL, 20, 0);
			EntitySpawnParams cp = new EntitySpawnParams();
			cp.TransformMode = ETransformMode.WORLD;
			GroundFrame(20, 5, cp.Transform);
			m_aCrew.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), cp));
			GetGame().GetCallqueue().CallLater(Tick, 250, true);
			return;
		}

		if (m_sMode == "mk19shots")
		{
			m_aPlaceVans = {NOTAIL_MK19};
			m_aPlaceDz = {0};
			BeginMk19Place();
			SCR_MenuEditorComponent menu = SCR_MenuEditorComponent.Cast(SCR_MenuEditorComponent.GetInstance(SCR_MenuEditorComponent, true));
			if (menu)
				menu.SetVisible(false, true);
			return;
		}

		if (m_sMode == "mk19")
		{
			m_sVehRes = NOTAIL_MK19;
			m_iExpectSeats = 6;	// driver, front Mk19 gunner, rear M249 gunner, 2 on the rear bench, roof
			m_sWinFront = "Window_front";
			m_sWinBack = "Window_rear";
			m_bRearOpen = true;
			m_iExpectBoxes = 15;
			m_iExpectMk19 = 25;
			m_bSpoiler = true;
			m_vFocus = Vector(0.45, 1.39, 1.3);
		}
		else if (m_sMode == "notail")
		{
			m_sVehRes = NOTAIL;
			m_iExpectSeats = 6;	// driver, front M249 gunner, rear M249 gunner, 2 on the rear bench, roof
			m_sWinFront = "Window_front";
			m_sWinBack = "Window_rear";
			m_bRearOpen = true;
			m_iExpectBoxes = 30;
			m_bSpoiler = true;
			m_vFocus = Vector(-0.001, 0.9827, -1.2926);
		}
		else if (m_sMode == "rearshots")
		{
			m_sVehRes = NOTAIL;
			m_iExpectSeats = 6;	// driver, front M249 gunner, rear M249 gunner, 2 on the rear bench, roof
			m_sWinFront = "Window_front";
			m_sWinBack = "Window_rear";
			m_bRearOpen = true;
			m_bSpoiler = true;
			m_vFocus = Vector(-0.001, 0.9827, -1.2926);
		}
		else if (m_sMode == "roofshots")
		{
			// -bvmroofcar=rebel: the S1203 Rebel (M249) instead of the No-Tail Mk19
			string roofCar;
			System.GetCLIParam("bvmroofcar", roofCar);
			m_sVehRes = NOTAIL_MK19;
			m_iExpectSeats = 6;	// driver, front Mk19 gunner, rear M249 gunner, 2 on the rear bench, roof
			if (roofCar == "rebel")
			{
				m_sVehRes = S1203_REBEL;
				m_iExpectSeats = 9;	// driver, M249 gunner, 6 rear, roof
			}
			m_sWinFront = "Window_front";
			m_sWinBack = "Window_rear";
			m_bSpoiler = true;
			m_vFocus = Vector(0, 1.9, 1.3);
		}
		else if (m_sMode == "spawn1203")
		{
			m_sVehRes = S1203_REBEL;
			m_iExpectSeats = 9;	// driver, M249 gunner (in the dropped co-driver seat's place), 6 rear, roof
			m_sWinFront = "Window_front";
			m_sWinBack = "Window_rear";
			m_bSpoiler = true;
			m_vFocus = Vector(0.45, 1.39, 1.3);
		}
		else
		{
			m_sMode = "spawn";
			m_sVehRes = REBEL;
			m_iExpectSeats = 5;
			m_sWinFront = "window_front";
			m_sWinBack = "window_back";
			m_bSpoiler = true;
			m_vFocus = Vector(0.35, 1.0, 0.4);
		}

		CheckCatalogs();
		// unarmed reference car off to the side: its bones and seats are dumped for placement
		m_Probe = SpawnAt(RALLY, 20, -14);
		m_Vehicle = SpawnAt(m_sVehRes, 20, 0);
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		DumpSlots(m_Vehicle);
		CollectSeats();
		Check(m_aSeats.Count() == m_iExpectSeats, string.Format("%1 crew positions (found %2)", m_iExpectSeats, m_aSeats.Count()));
		foreach (int i, BaseCompartmentSlot s : m_aSeats)
			Log(string.Format("seat %1 local pos %2", m_aSeatNames[i], m_Vehicle.CoordToLocal(s.GetPosition())));

		if (m_sMode == "mk19")
		{
			// target 32 m ahead of the van, same heading (the Mk19 hits its rear)
			m_Target = SpawnAt(S1203_REBEL, 52, 0);
		}

		if (m_sMode == "roofshots")
		{
			IEntity roofPart = SlotEnt(m_Vehicle, "BVM_RoofSeat");
			foreach (BaseCompartmentSlot rs : m_aSeats)
			{
				if (rs.GetOwner() == roofPart)
					m_RoofSeat = rs;
			}
			if (m_RoofSeat)
				m_aSeats.RemoveItem(m_RoofSeat);
			vector tm[4];
			Math3D.DirectionAndUpMatrix(vector.Zero - m_Vehicle.VectorToParent(vector.Forward), vector.Up, tm);
			vector testerPos = m_Vehicle.CoordToParent(Vector(0, 0, 2.65));	// just in front of the bumper, reaching up to the roof edge
			testerPos[1] = GroundY(testerPos);
			tm[3] = testerPos;
			EntitySpawnParams tp = new EntitySpawnParams();
			tp.TransformMode = ETransformMode.WORLD;
			tp.Transform = tm;
			m_RoofCrew = GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), tp);
		}

		if (m_sMode == "rearshots")
		{
			m_RefS1203 = SpawnAt(S1203_REBEL, 20, -7.5);	// compass on the S1203 Rebel too
			SCR_MenuEditorComponent menu = SCR_MenuEditorComponent.Cast(SCR_MenuEditorComponent.GetInstance(SCR_MenuEditorComponent, true));
			if (menu)
				menu.SetVisible(false, true);
		}

		if (m_sMode == "notail")
		{
			// the rear gunner walks in by himself later (get-in animation check); the others board now
			m_RearSeat = RearSeat();
			Check(m_RearSeat != null, "rear gunner seat found");
			if (m_RearSeat)
				m_aSeats.RemoveItem(m_RearSeat);
			// shooting target 15 m behind the van (it faces the same way: the rear gun hits its front);
			// the S1203 Rebel for the race to the right
			m_Target = SpawnAt(S1203_REBEL, 5, 0);
			m_RefS1203 = SpawnAt(S1203_REBEL, 20, 11);
			m_RefVanilla = SpawnAt(S1203_TRANSPORT, 20, -7);
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		for (int i = 0; i < m_aSeats.Count(); i++)
		{
			GroundFrame(20, 6 + i, params.Transform);
			m_aCrew.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params));
		}

		GetGame().GetCallqueue().CallLater(Board, 1500);
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CatalogHas(FactionKey faction, ResourceName prefab)
	{
		SCR_EntityCatalogManagerComponent mgr = SCR_EntityCatalogManagerComponent.GetInstance();
		if (!mgr)
			return false;

		SCR_EntityCatalog catalog = mgr.GetFactionEntityCatalogOfType(EEntityCatalogType.VEHICLE, faction);
		if (!catalog)
			return false;

		array<SCR_EntityCatalogEntry> entries = {};
		catalog.GetEntityList(entries);
		foreach (SCR_EntityCatalogEntry e : entries)
		{
			if (e.GetPrefab() == prefab)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCatalogs()
	{
		Check(CatalogHas("CIV", RALLY), "CIV catalog still has the unarmed WCS rally S105");
		Check(!CatalogHas("CIV", RALLY_M134), "CIV catalog no longer has S105 rally M134");
		Check(!CatalogHas("CIV", RALLY_M261), "CIV catalog no longer has S105 rally M134/M261");
		Check(CatalogHas("FIA", REBEL), "FIA catalog has the S105 Rally Rebel");
		Check(CatalogHas("FIA", REBEL_ORANGE), "FIA catalog has the S105 Rally Rebel (Orange)");
		Check(CatalogHas("FIA", S1203_REBEL), "FIA catalog has the S1203 Rally Rebel");
		Check(CatalogHas("FIA", S1203_REBEL_BLACK), "FIA catalog has the S1203 Rally Rebel (Black)");
		Check(!CatalogHas("CIV", REBEL_ORANGE) && !CatalogHas("CIV", S1203_REBEL) && !CatalogHas("CIV", S1203_REBEL_BLACK), "new Rebels not in civilian traffic catalog");
		Check(!CatalogHas("CIV", REBEL), "Rebel not in civilian traffic catalog");
		Check(CatalogHas("FIA", NOTAIL) && CatalogHas("FIA", NOTAIL_BLACK), "FIA catalog has both S1203 Rally Rebel No-Tail vans");
		Check(CatalogHas("FIA", NOTAIL_MK19) && CatalogHas("FIA", NOTAIL_MK19_BLACK), "FIA catalog has both No-Tail Mk19 vans");
		Check(!CatalogHas("CIV", NOTAIL_MK19) && !CatalogHas("CIV", NOTAIL_MK19_BLACK), "No-Tail Mk19 vans not in civilian traffic catalog");
		Check(!CatalogHas("CIV", NOTAIL) && !CatalogHas("CIV", NOTAIL_BLACK), "No-Tail vans not in civilian traffic catalog");

		SCR_EntityCatalogManagerComponent mgr = SCR_EntityCatalogManagerComponent.GetInstance();
		array<ResourceName> gm = {};
		if (mgr)
			mgr.GetFilteredEditorPrefabsOfAllFactions(EEntityCatalogType.VEHICLE, EEditorMode.EDIT, gm, getFactionLessPrefabs: true);

		Check(gm.Contains(REBEL), "Game Master vehicle list has the Rebel");
		Check(gm.Contains(REBEL_ORANGE) && gm.Contains(S1203_REBEL) && gm.Contains(S1203_REBEL_BLACK), "Game Master vehicle list has the 3 new Rebels");
		Check(gm.Contains(NOTAIL) && gm.Contains(NOTAIL_BLACK), "Game Master vehicle list has both No-Tail vans");
		Check(gm.Contains(NOTAIL_MK19) && gm.Contains(NOTAIL_MK19_BLACK), "Game Master vehicle list has both No-Tail Mk19 vans");
		Check(gm.Contains(RALLY), "Game Master vehicle list has the unarmed rally S105");
		Check(!gm.Contains(RALLY_M134) && !gm.Contains(RALLY_M261), "Game Master vehicle list has no M134 rally S105");

		Check(SCR_AmbientVehicleSpawnPointComponent.BVM_IsBlockedPrefab(RALLY_M134), "ambient blocker matches M134");
		Check(SCR_AmbientVehicleSpawnPointComponent.BVM_IsBlockedPrefab(RALLY_M261), "ambient blocker matches M134/M261");
		Check(!SCR_AmbientVehicleSpawnPointComponent.BVM_IsBlockedPrefab(RALLY), "ambient blocker lets the unarmed rally through");
		Check(!SCR_AmbientVehicleSpawnPointComponent.BVM_IsBlockedPrefab(REBEL), "ambient blocker lets the Rebel through");
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fTime += 0.25;
		if (m_sMode == "probe")
		{
			if (m_fTime >= 4 && Once("dump"))
			{
				DumpProbe(m_Vehicle);
				DumpProbe(m_Probe);
			}
			if (m_fTime >= 4.5 && Once("profile"))
			{
				ProfileRoof(m_Probe);
				ProfileRoof(m_Vehicle);
			}

			if (m_fTime >= 5 && Once("end"))
				EndTest();

			return;
		}

		if (m_sMode == "sight")
		{
			TickSight();
			return;
		}

		if (m_sMode == "yaw")
		{
			TickYaw();
			return;
		}

		if (m_sMode == "photo" || m_sMode == "photo_preview")
		{
			TickPhoto();
			return;
		}

		if (m_sMode == "coyota")
		{
			TickCoyota();
			return;
		}

		if (m_sMode == "mk19place" || m_sMode == "mk19shots")
		{
			TickMk19Place();
			return;
		}

		if (m_sMode == "compass")
		{
			TickCompassAngles();
			return;
		}

		if (m_fTime >= 4 && Once("probe_dump"))
			DumpProbe(m_Probe);

		if (m_sMode == "notail")
		{
			TickNoTail();
			return;
		}

		if (m_sMode == "rearshots")
		{
			TickRearShots();
			return;
		}

		if (m_sMode == "roofshots")
		{
			TickRoofShots();
			return;
		}

		if (m_sMode == "mk19")
		{
			TickMk19();
			return;
		}

		TickSpawn();
	}

	//------------------------------------------------------------------------------------------------
	//! Per car: spawn, put a gunner in the turret, take over, ADS, then each yaw angle 2 s apart with a screenshot.
	protected void TickYaw()
	{
		array<ResourceName> cars = {REBEL, S1203_REBEL};
		array<string> names = {"S105", "S1203"};
		float perCar = 4 + Math.Max(m_aYawS105.Count(), m_aYawS1203.Count()) * 2 + 1;
		if (m_iYawCar < 0 || m_fTime >= m_fYawT0 + perCar)
		{
			if (m_Vehicle)
				SCR_EntityHelper.DeleteEntityAndChildren(m_Vehicle);
			if (m_YawGunner)
				SCR_EntityHelper.DeleteEntityAndChildren(m_YawGunner);

			m_iYawCar++;
			if (m_iYawCar >= cars.Count())
			{
				EndTest();
				return;
			}

			if (m_iYawCar == 0)
				m_aYawTest = m_aYawS105;
			else
				m_aYawTest = m_aYawS1203;

			m_Vehicle = SpawnAt(cars[m_iYawCar], 20, 0);
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			GroundFrame(20, 5, params.Transform);
			m_YawGunner = GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params);
			m_fYawT0 = m_fTime;
			return;
		}

		TurretControllerComponent tc = GunnerTurret();
		IEntity mount;
		if (tc)
			mount = tc.GetOwner();

		if (m_fTime < m_fYawT0 + 2.5)
		{
			// board the turret seat (retry while the vehicle settles)
			ChimeraCharacter ch = ChimeraCharacter.Cast(m_YawGunner);
			if (ch && mount && !ch.IsInVehicle())
			{
				SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(mount.FindComponent(SCR_BaseCompartmentManagerComponent));
				array<BaseCompartmentSlot> slots = {};
				mgr.GetCompartments(slots);
				ch.GetCompartmentAccessComponent().GetInVehicle(mount, slots[0], true, -1, ECloseDoorAfterActions.INVALID, false);
			}
			return;
		}

		if (Once("yaw_possess" + m_iYawCar))
		{
			Check(m_YawGunner && ChimeraCharacter.Cast(m_YawGunner).IsInVehicle(), "gunner in the " + names[m_iYawCar] + " turret");
			Possess(m_YawGunner);
		}

		if (!tc)
			return;

		tc.SetWeaponADSInput(true);
		tc.SetWeaponADS(true);
		foreach (int i, float a : m_aYawTest)
		{
			float t = m_fYawT0 + 4 + i * 2;
			if (m_fTime >= t && m_fTime < t + 2)
				tc.SetAimingAngles(a * Math.DEG2RAD, 0);	// radians (degrees clamp to the limit)
			if (m_fTime >= t + 1.6 && Once(string.Format("yaw_shot_%1_%2", m_iYawCar, i)))
			{
				float real = 0;
				Animation anim = mount.GetAnimation();
				if (anim)
				{
					vector m[4];
					anim.GetBoneMatrix(anim.GetBoneIndex("v_mount_jaw"), m);
					// the UAZ yaw bone is turned (local X = up); its forward still lies in the horizontal plane
					real = Math.Atan2(m[2][0], m[2][2]) * Math.RAD2DEG;
				}
				Log(string.Format("YAW %1 asked %2 bone %3", names[m_iYawCar], a, real.ToString(6, 1)));
				Shot(string.Format("yaw_%1_%2", names[m_iYawCar], a));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginSight()
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		foreach (int i, ResourceName res : m_aSightTests)
		{
			// mount frozen 1.2 m above the runway, gun along the runway; its gunner 3 m behind it
			GroundFrame(20, -6 + 3 * i, params.Transform);
			params.Transform[3] = params.Transform[3] + Vector(0, 1.2, 0);
			IEntity turret = GetGame().SpawnEntityPrefab(Resource.Load(res), GetGame().GetWorld(), params);
			Check(turret != null, "spawned " + res);
			if (!turret)
				continue;

			if (turret.GetPhysics())
				turret.GetPhysics().ChangeSimulationState(SimulationState.COLLISION);

			m_aSightTurrets.Insert(turret);
			GroundFrame(17, -6 + 3 * i, params.Transform);
			m_aCrew.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params));
			SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(turret.FindComponent(SCR_BaseCompartmentManagerComponent));
			array<BaseCompartmentSlot> slots = {};
			mgr.GetCompartments(slots);
			m_aSeats.Insert(slots[0]);
			m_aSeatNames.Insert(string.Format("sight test y=%1", m_aSightYs[i]));
		}

		GetGame().GetCallqueue().CallLater(Board, 1500);
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void TickSight()
	{
		foreach (int i, IEntity turret : m_aSightTurrets)
		{
			float t0 = 4 + i * 3;
			TurretControllerComponent tc = TurretControllerComponent.Cast(turret.FindComponent(TurretControllerComponent));
			if (m_fTime >= t0 && Once("possess" + i))
				Possess(m_aSeats[i].GetOccupant());
			if (m_fTime >= t0 + 0.5 && m_fTime < t0 + 2.2 && tc)
			{
				tc.SetWeaponADSInput(true);
				tc.SetWeaponADS(true);
			}
			if (m_fTime >= t0 + 2.2 && Once("shot" + i))
			{
				Check(tc && tc.IsWeaponADS(), "ADS at sight y=" + m_aSightYs[i]);
				Shot(string.Format("sight_%1", Math.Round(m_aSightYs[i] * 10000)));
			}
			if (m_fTime >= t0 + 2.5 && Once("ads_off" + i) && tc)
			{
				tc.SetWeaponADSInput(false);
				tc.SetWeaponADS(false);
			}
		}

		if (m_fTime >= 4 + m_aSightTurrets.Count() * 3 + 1 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected float GroundY(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 30, pos[2]);
		tp.End = Vector(pos[0], ground - 3, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		if (m_Vehicle)
			tp.Exclude = m_Vehicle;
		float frac = world.TraceMove(tp, null);
		return tp.Start[1] + frac * (tp.End[1] - tp.Start[1]);
	}

	//------------------------------------------------------------------------------------------------
	//! True when the first thing straight down from above is a road surface (RoadEntity).
	protected bool IsRoad(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 6, pos[2]);
		tp.End = Vector(pos[0], ground - 2, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		world.TraceMove(tp, null);
		return tp.TraceEnt && RoadEntity.Cast(tp.TraceEnt);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectHouse(IEntity e)
	{
		if (!Building.Cast(e))
			return true;

		VObject obj = e.GetVObject();
		if (obj && obj.GetResourceName().Contains("/Houses/"))
			m_aHouses.Insert(e.GetOrigin());

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Asphalt road spots inside villages: densest 60 m cells of houses, road points (RoadEntity) on a 4 m grid
	//! around them, scored by houses 10-45 m away (and none closer than 7 m); road direction from road hits
	//! 6 m either side. The car is turned so that more houses stand behind it (on its right, seen from front-left).
	protected void ScoutVillageRoads()
	{
		BaseWorld world = GetGame().GetWorld();
		vector mins, maxs;
		world.GetBoundBox(mins, maxs);
		world.QueryEntitiesByAABB(mins, maxs, CollectHouse);
		Log(string.Format("scout: %1 houses", m_aHouses.Count()));

		map<int, int> cells = new map<int, int>();
		foreach (vector h : m_aHouses)
		{
			int cx = Math.Floor(h[0] / 60);
			int cz = Math.Floor(h[2] / 60);
			int key = cx * 1000 + cz;
			cells.Set(key, cells.Get(key) + 1);
		}

		// the 12 densest cells
		array<int> topKeys = {};
		for (int n = 0; n < 12; n++)
		{
			int bestKey = -1;
			int bestCount = 0;
			foreach (int k, int c : cells)
			{
				if (c > bestCount && !topKeys.Contains(k))
				{
					bestCount = c;
					bestKey = k;
				}
			}

			if (bestKey < 0)
				break;

			topKeys.Insert(bestKey);
		}

		foreach (int key2 : topKeys)
		{
			int cellX = key2 / 1000;
			int cellZ = key2 - cellX * 1000;
			vector centre = Vector((cellX + 0.5) * 60, 0, (cellZ + 0.5) * 60);
			array<vector> near = {};
			foreach (vector h2 : m_aHouses)
			{
				if (vector.DistanceXZ(h2, centre) < 110)
					near.Insert(h2);
			}

			vector bestPos;
			vector bestDir;
			int best = 0;
			for (float x = -40; x <= 40; x += 4)
			{
				for (float z = -40; z <= 40; z += 4)
				{
					vector p = centre + Vector(x, 0, z);
					if (!IsRoad(p))
						continue;

					bool tooClose = false;
					foreach (vector h3 : near)
					{
						if (vector.DistanceXZ(h3, p) < 7)
							tooClose = true;
					}

					if (tooClose)
						continue;

					// road direction: both points 6 m away (and 12 m) on the road
					vector dir;
					bool found = false;
					for (float a = 0; a < 180 && !found; a += 10)
					{
						vector d = Vector(Math.Sin(a * Math.DEG2RAD), 0, Math.Cos(a * Math.DEG2RAD));
						if (IsRoad(p + d * 6) && IsRoad(p - d * 6) && IsRoad(p + d * 12) && IsRoad(p - d * 12))
						{
							dir = d;
							found = true;
						}
					}

					if (!found)
						continue;

					// both driving directions: score = houses in the view's background, if the view is usable
					for (int flip = 0; flip < 2; flip++)
					{
						vector fwd = dir;
						if (flip == 1)
							fwd = dir * -1;

						int score = ViewScore(p, fwd, near);
						if (score > best)
						{
							best = score;
							bestPos = p;
							bestDir = fwd;
						}
					}
				}
			}

			if (best == 0)
				continue;

			bestPos[1] = GroundY(bestPos);
			// keep the list sorted by score
			int at = 0;
			while (at < m_aSpotScore.Count() && m_aSpotScore[at] >= best)
				at++;

			m_aSpotPos.InsertAt(bestPos, at);
			m_aSpotDir.InsertAt(bestDir, at);
			m_aSpotScore.InsertAt(best, at);
		}

		foreach (int i, vector sp : m_aSpotPos)
			Log(string.Format("scout: spot %1 at %2 dir %3 houses %4", i + 1, sp, m_aSpotDir[i], m_aSpotScore[i]));
	}

	//------------------------------------------------------------------------------------------------
	//! Houses behind a car at `p` facing `fwd`, seen from the photo camera (front-left, 6-10 m, eye 1.7 m).
	//! 0 when the view is unusable: camera ground more than 0.6 m above/below the car's ground (no looking
	//! down a slope), or something between camera and car.
	protected int ViewScore(vector p, vector fwd, array<vector> near)
	{
		BaseWorld world = GetGame().GetWorld();
		vector right = Vector(fwd[2], 0, -fwd[0]);
		float carGround = GroundY(p);
		vector carCentre = Vector(p[0], carGround + 0.8, p[2]);
		foreach (float d : m_aPhotoDist)
		{
			vector cam = p - right * (d * 0.7071) + fwd * (d * 0.7071);
			float camGround = GroundY(cam);
			if (Math.AbsFloat(camGround - carGround) > 0.6)
				return 0;

			TraceParam tp = new TraceParam();
			tp.Start = Vector(cam[0], camGround + 1.7, cam[2]);
			tp.End = carCentre;
			tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			if (world.TraceMove(tp, null) < 0.98)
				return 0;
		}

		// background: beyond the car along the 8 m view line, within 70 m and 25 m to either side of it
		vector view = right + fwd * -1;
		view.Normalize();
		int score = 0;
		foreach (vector h : near)
		{
			vector rel = h - p;
			rel[1] = 0;
			float along = vector.Dot(rel, view);
			float side = Math.AbsFloat(vector.Dot(rel, Vector(view[2], 0, -view[0])));
			if (along > 6 && along < 70 && side < 25)
				score++;
		}

		return score;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnAtSpot(ResourceName res, int spot)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(m_aSpotDir[spot], vector.Up, params.Transform);
		params.Transform[3] = m_aSpotPos[spot] + Vector(0, 0.3, 0);
		IEntity e = GetGame().SpawnEntityPrefab(Resource.Load(res), GetGame().GetWorld(), params);
		Check(e != null, "spawned " + res);
		return e;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetCamWorld(vector eye, vector target)
	{
		ParkCursor();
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
	protected void BeginPhoto()
	{
		// -bvmtest=photo_preview : the van at the 3 best villa spots (one shot each)
		// -bvmtest=photo -bvmspot=N : all four Rebels at villa spot N (1 = best, default)
		ScoutVillaRoads();
		Check(!m_aSpotPos.IsEmpty(), "found a road spot with a villa in the background");
		if (m_sMode == "photo_preview")
		{
			for (int i = 0; i < m_aSpotPos.Count() && i < 3; i++)
				AddPhotoJob(S1203_REBEL, 0.9, i, string.Format("preview_spot%1", i + 1));
		}
		else
		{
			string spotArg;
			int spot = 0;
			if (System.GetCLIParam("bvmspot", spotArg))
				spot = spotArg.ToInt() - 1;
			if (spot < 0 || spot >= m_aSpotPos.Count())
				spot = 0;

			string only;
			System.GetCLIParam("bvmonly", only);
			if (only != "notail" && only != "mk19" && only != "notails")
			{
				AddPhotoJob(REBEL, 0.7, spot, "S105Rebel");
				AddPhotoJob(REBEL_ORANGE, 0.7, spot, "S105RebelOrange");
				AddPhotoJob(S1203_REBEL, 0.9, spot, "S1203Rebel");
				AddPhotoJob(S1203_REBEL_BLACK, 0.9, spot, "S1203RebelBlack");
			}
			// warm-up: the first photo of a fresh world came out low and blurry (terrain not streamed in yet); the
			// real shot of the same car follows and overwrites it in make_icons (newest file wins)
			if (only == "notail" || only == "notails")
				AddPhotoJob(NOTAIL, 0.9, spot, "S1203NoTail");
			if (only == "mk19")
			{
				AddPhotoJob(NOTAIL_MK19, 0.9, spot, "S1203NoTailMk19");	// warm-up (see notail)
				AddPhotoJob(NOTAIL_MK19, 0.9, spot, "S1203NoTailMk19");
				AddPhotoJob(NOTAIL_MK19_BLACK, 0.9, spot, "S1203NoTailMk19Black");
			}
			else
			{
				AddPhotoJob(NOTAIL, 0.9, spot, "S1203NoTail");
				AddPhotoJob(NOTAIL_BLACK, 0.9, spot, "S1203NoTailBlack");
			}
			// -bvmonly=notails: all four No-Tail vans (plain + Mk19, both colours)
			if (only == "notails")
			{
				AddPhotoJob(NOTAIL_MK19, 0.9, spot, "S1203NoTailMk19");
				AddPhotoJob(NOTAIL_MK19_BLACK, 0.9, spot, "S1203NoTailMk19Black");
			}
		}

		SCR_MenuEditorComponent menu = SCR_MenuEditorComponent.Cast(SCR_MenuEditorComponent.GetInstance(SCR_MenuEditorComponent, true));
		if (menu)
			menu.SetVisible(false, true);
		Check(menu != null, "GM interface hidden");
		SetClearNoon();
		// give the sky a moment to settle before the first photo
		GetGame().GetCallqueue().CallLater(StartTicks, 3000);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartTicks()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity tw;
		if (world)
			tw = world.GetTimeAndWeatherManager();
		if (tw && tw.GetCurrentWeatherState())
			Log(string.Format("weather now %1, time %2", tw.GetCurrentWeatherState().GetStateName(), tw.GetTimeOfTheDay()));

		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	//! User: photos in clear weather at noon. Time frozen at 12:00, weather forced to "Clear" (looping).
	protected void SetClearNoon()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity tw;
		if (world)
			tw = world.GetTimeAndWeatherManager();
		Check(tw != null, "time and weather manager found");
		if (!tw)
			return;

		tw.SetIsDayAutoAdvanced(false);
		tw.SetTimeOfTheDay(12, true);
		tw.ForceWeatherTo(true, "Clear");
		tw.UpdateWeather(0.01);
		Log("time 12:00 frozen, weather forced to Clear");
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPhotoJob(ResourceName car, float targetY, int spot, string name)
	{
		m_aPhotoCars.Insert(car);
		m_aPhotoTargetY.Insert(targetY);
		m_aPhotoSpot.Insert(spot);
		m_aPhotoNames.Insert(name);
	}

	//------------------------------------------------------------------------------------------------
	//! One job at a time: spawn the car at its spot, camera 45 deg front-left at eye height (1.7 m above the
	//! ground under the camera) per distance, turned left by PHOTO_YAW_FRAC (user framing), screenshot, delete.
	protected void TickPhoto()
	{
		float jobTime = 1.5 + m_aPhotoDist.Count() * 1.5 + 0.5;
		if (m_iPhotoCar < 0 || m_fTime >= m_fPhotoT0 + jobTime)
		{
			if (m_Vehicle)
				SCR_EntityHelper.DeleteEntityAndChildren(m_Vehicle);

			m_iPhotoCar++;
			if (m_iPhotoCar >= m_aPhotoCars.Count() || m_aSpotPos.IsEmpty())
			{
				EndTest();
				return;
			}

			m_Vehicle = SpawnAtSpot(m_aPhotoCars[m_iPhotoCar], m_aPhotoSpot[m_iPhotoCar]);
			m_fPhotoT0 = m_fTime;
			return;
		}

		if (!m_Vehicle)
			return;

		foreach (int i, float d : m_aPhotoDist)
		{
			float t = m_fPhotoT0 + 1.5 + i * 1.5;
			string key = string.Format("%1_%2", m_iPhotoCar, i);
			if (m_fTime >= t && Once("cam" + key))
			{
				vector eye = m_Vehicle.CoordToParent(Vector(-d * 0.7071, 0, d * 0.7071));
				eye[1] = GroundY(eye) + 1.7;
				SetCamWorldYaw(eye, m_Vehicle.CoordToParent(Vector(0, m_aPhotoTargetY[m_iPhotoCar], 0)), PHOTO_YAW_FRAC);
			}
			if (m_fTime >= t + 1.0 && Once("shot" + key))
				Shot(string.Format("icon_%1_%2m", m_aPhotoNames[m_iPhotoCar], d));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Like SetCamWorld, then turned left so that the point `frac` of the half screen width left of the centre
	//! becomes the centre (user marked 700 px of 1600 instead of 800 px -> frac 0.125). Uses the camera's FOV.
	protected void SetCamWorldYaw(vector eye, vector target, float frac)
	{
		SCR_ManualCamera cam = SCR_CameraEditorComponent.GetCameraInstance();
		if (!cam)
			return;

		float vfov = cam.GetVerticalFOV();
		float hfov = 2 * Math.Atan2(Math.Tan(vfov * 0.5 * Math.DEG2RAD) * 16 / 9, 1);
		float yaw = Math.Atan2(frac * Math.Tan(hfov * 0.5), 1);
		vector dir = target - eye;
		float dx = dir[0];
		float dz = dir[2];
		// turn left about the up axis (x' = x cos a - z sin a, z' = x sin a + z cos a maps forward z to -x)
		dir[0] = dx * Math.Cos(yaw) - dz * Math.Sin(yaw);
		dir[2] = dx * Math.Sin(yaw) + dz * Math.Cos(yaw);
		Log(string.Format("photo camera vfov %1 hfov %2 yaw %3 deg", vfov, hfov * Math.RAD2DEG, yaw * Math.RAD2DEG));
		SetCamWorld(eye, eye + dir);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectVilla(IEntity e)
	{
		if (!Building.Cast(e))
			return true;

		VObject obj = e.GetVObject();
		if (!obj)
			return true;

		string res = obj.GetResourceName();
		if (res.Contains("/Houses/"))
			m_aHouses.Insert(e.GetOrigin());
		if (res.Contains("/Houses/Villa/") && !res.Contains("Ruin") && !res.Contains("ruin"))
			m_aVillas.Insert(e.GetOrigin());

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Road spots with a villa behind the car in the photo: for every villa, road points (RoadEntity) on a 4 m grid
	//! within 40 m, both driving directions; usable views only (ViewScore); score = 50 if the villa is in the
	//! background corridor + houses in the background. Best spot per villa, sorted.
	protected void ScoutVillaRoads()
	{
		BaseWorld world = GetGame().GetWorld();
		vector mins, maxs;
		world.GetBoundBox(mins, maxs);
		world.QueryEntitiesByAABB(mins, maxs, CollectVilla);
		Log(string.Format("scout: %1 houses, %2 villas", m_aHouses.Count(), m_aVillas.Count()));

		foreach (vector villa : m_aVillas)
		{
			array<vector> near = {};
			foreach (vector h : m_aHouses)
			{
				if (vector.DistanceXZ(h, villa) < 110)
					near.Insert(h);
			}

			vector bestPos;
			vector bestDir;
			int best = 0;
			for (float x = -40; x <= 40; x += 4)
			{
				for (float z = -40; z <= 40; z += 4)
				{
					vector p = villa + Vector(x, 0, z);
					if (!IsRoad(p))
						continue;

					bool tooClose = false;
					foreach (vector h3 : near)
					{
						if (vector.DistanceXZ(h3, p) < 7)
							tooClose = true;
					}

					if (tooClose)
						continue;

					vector dir;
					bool found = false;
					for (float a = 0; a < 180 && !found; a += 10)
					{
						vector d = Vector(Math.Sin(a * Math.DEG2RAD), 0, Math.Cos(a * Math.DEG2RAD));
						if (IsRoad(p + d * 6) && IsRoad(p - d * 6) && IsRoad(p + d * 12) && IsRoad(p - d * 12))
						{
							dir = d;
							found = true;
						}
					}

					if (!found)
						continue;

					for (int flip = 0; flip < 2; flip++)
					{
						vector fwd = dir;
						if (flip == 1)
							fwd = dir * -1;

						int score = ViewScore(p, fwd, near);
						if (score <= 0)
							continue;

						// the villa itself in the background corridor of the view
						vector right = Vector(fwd[2], 0, -fwd[0]);
						vector view = right + fwd * -1;
						view.Normalize();
						vector rel = villa - p;
						rel[1] = 0;
						float along = vector.Dot(rel, view);
						float side = Math.AbsFloat(vector.Dot(rel, Vector(view[2], 0, -view[0])));
						if (along > 8 && along < 45 && side < 12)
							score += 50;

						if (score > best)
						{
							best = score;
							bestPos = p;
							bestDir = fwd;
						}
					}
				}
			}

			if (best < 50)
				continue;

			bestPos[1] = GroundY(bestPos);
			int at = 0;
			while (at < m_aSpotScore.Count() && m_aSpotScore[at] >= best)
				at++;

			m_aSpotPos.InsertAt(bestPos, at);
			m_aSpotDir.InsertAt(bestDir, at);
			m_aSpotScore.InsertAt(best, at);
		}

		foreach (int i, vector sp : m_aSpotPos)
			Log(string.Format("scout: villa spot %1 at %2 dir %3 score %4", i + 1, sp, m_aSpotDir[i], m_aSpotScore[i]));
	}

	//------------------------------------------------------------------------------------------------
	//! Roof line (traces straight down at x = 0 and x = 0.6) and front face (traces backwards at several heights),
	//! in vehicle space - for wing and gun placement. The bounding box is not usable (S1203 reports 2.69 m).
	protected void ProfileRoof(IEntity veh)
	{
		if (!veh)
			return;

		BaseWorld world = GetGame().GetWorld();
		array<float> xs = {0.0, 0.6};
		foreach (float x : xs)
		{
			for (float z = -2.4; z <= 2.41; z += 0.1)
			{
				TraceParam tp = new TraceParam();
				tp.Start = veh.CoordToParent(Vector(x, 4, z));
				tp.End = veh.CoordToParent(Vector(x, 0.3, z));
				tp.Flags = TraceFlags.ENTS;
				float frac = world.TraceMove(tp, null);
				if (frac < 1 && tp.TraceEnt)
					Log(string.Format("ROOF %1 x=%2 z=%3 y=%4", veh.GetPrefabData().GetPrefabName(), x, z.ToString(4, 1), (4 - frac * 3.7).ToString(5, 3)));
			}
		}

		array<float> ys = {0.8, 1.0, 1.2, 1.4, 1.6, 1.8};
		foreach (float y : ys)
		{
			TraceParam tf = new TraceParam();
			tf.Start = veh.CoordToParent(Vector(0.45, y, 4));
			tf.End = veh.CoordToParent(Vector(0.45, y, -1));
			tf.Flags = TraceFlags.ENTS;
			float fr = world.TraceMove(tf, null);
			if (fr < 1 && tf.TraceEnt)
				Log(string.Format("FRONT %1 x=0.45 y=%2 z=%3", veh.GetPrefabData().GetPrefabName(), y, (4 - fr * 5).ToString(5, 3)));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DumpProbe(IEntity veh)
	{
		if (!veh)
			return;

		DumpEntity(veh, 0);
		vector mins, maxs;
		veh.GetBounds(mins, maxs);
		Log(string.Format("BOUNDS %1 mins %2 maxs %3", veh.GetPrefabData().GetPrefabName(), mins, maxs));
		DumpSlots(veh);
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(veh.FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		foreach (int i, BaseCompartmentSlot s : slots)
			Log(string.Format("COMPARTMENT %1 %2 %3 local pos %4", i, s.Type().ToString(), s.GetOwner().GetPrefabData().GetPrefabName(), veh.CoordToLocal(s.GetPosition())));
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
			Check(s.GetOccupant() != null, "crew in " + m_aSeatNames[i]);
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent GunnerTurret()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("BVM_GunnerMG");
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
	protected void CheckWindowsAndTrunk()
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo front = slots.GetSlotByName(m_sWinFront);
		Check(!front || !front.GetAttachedEntity(), "windshield removed");
		EntitySlotInfo back = slots.GetSlotByName(m_sWinBack);
		if (m_bRearOpen)
			Check(!back || !back.GetAttachedEntity(), "rear window (liftgate glass) removed");
		else
			Check(back && back.GetAttachedEntity(), "rear window still there");
		if (m_bSpoiler)
		{
			EntitySlotInfo wing = slots.GetSlotByName("Spoiler");
			Check(wing && wing.GetAttachedEntity(), "rally wing attached");
		}

		InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(m_Vehicle.FindComponent(InventoryStorageManagerComponent));
		array<IEntity> items = {};
		if (inv)
			inv.GetItems(items);

		int medkits, dressings, wrenches, grenades, boxes, mk19boxes;
		foreach (IEntity it : items)
		{
			if (!it.GetPrefabData())
				continue;

			string name = it.GetPrefabData().GetPrefabName();
			if (name.Contains("MedicalKit_01"))
				medkits++;
			else if (name.Contains("FieldDressing"))
				dressings++;
			else if (name.Contains("RepairKit_01_wrench"))
				wrenches++;
			else if (name.Contains("Grenade_M67"))
				grenades++;
			else if (name.Contains("Box_556x45_M249"))
				boxes++;
			else if (name.Contains("Mk19_32rnd"))
				mk19boxes++;
		}

		Log(string.Format("trunk: %1 items, dressings %2, medkits %3, wrenches %4, M67 %5, M249 boxes %6", items.Count(), dressings, medkits, wrenches, grenades, boxes));
		if (inv)
		{
			array<BaseInventoryStorageComponent> storages = {};
			inv.GetStorages(storages);
			foreach (BaseInventoryStorageComponent st : storages)
				Log(string.Format("storage %1 on %2", st.Type().ToString(), st.GetOwner().GetPrefabData().GetPrefabName()));
		}
		Check(dressings == 5, "trunk has 5 first aid (field dressings)");
		Check(medkits == 0, "no medical kit boxes in the trunk");
		Check(wrenches == 1, "trunk has 1 wrench");
		Check(grenades == 15, "trunk has 15 M67 grenades");
		Check(boxes == m_iExpectBoxes, string.Format("trunk has %1 M249 200-round boxes", m_iExpectBoxes));
		if (m_iExpectMk19 > 0)
			Check(mk19boxes == m_iExpectMk19, string.Format("trunk has %1 Mk19 belt boxes (found %2)", m_iExpectMk19, mk19boxes));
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

		if (m_fTime >= 3 && Once("trunk"))
			CheckWindowsAndTrunk();

		// exterior views (Game Master camera, vehicle space: x right, y up, z forward). The camera aims
		// above the subject so the car sits low in the frame and the GM hover tooltip (screen centre) misses it.
		if (m_fTime >= 6 && Once("cam1"))
			SetCam(Vector(3.5, 1.8, 5.5), Vector(0.2, 1.6, 0.5));
		if (m_fTime >= 7 && Once("shot1"))
			Shot("front_right");
		if (m_fTime >= 7.5 && Once("cam2"))
			SetCam(Vector(5, 1.3, 0.3), Vector(0, 1.7, 0.3));
		if (m_fTime >= 8.5 && Once("shot2"))
			Shot("right");
		if (m_fTime >= 9 && Once("cam3"))
			SetCam(Vector(0.3, 1.5, 5), Vector(0.3, 1.8, 0.5));
		if (m_fTime >= 10 && Once("shot3"))
			Shot("front");
		if (m_fTime >= 10.5 && Once("cam4"))
			SetCam(m_vFocus + Vector(1.55, 0.4, 1.0), m_vFocus + Vector(0, 0.5, 0));
		if (m_fTime >= 11.5 && Once("shot4"))
			Shot("gunner_side");
		if (m_fTime >= 12 && Once("cam4b"))
			SetCam(m_vFocus + Vector(0.55, 0.35, 2.2), m_vFocus + Vector(-0.05, 0.45, 0));
		if (m_fTime >= 13 && Once("shot4b"))
			Shot("gunner_windshield");
		if (m_fTime >= 13.2 && Once("cam5"))
			SetCam(Vector(-4, 2.2, -4.5), Vector(0, 1.6, -0.5));
		if (m_fTime >= 14.2 && Once("shot5"))
			Shot("rear_left");

		// the gunner fires for 2 s
		if (m_fTime >= 14.5 && Once("fire_on"))
		{
			m_iAmmo = Ammo(GunnerTurret());
			Log(string.Format("M249 ammo before: %1", m_iAmmo));
			SetCam(Vector(4.5, 1.8, 6), Vector(0, 1.7, 1.5));
			if (GunnerTurret())
				GunnerTurret().SetFireWeaponWanted(true);
		}
		if (m_fTime >= 15.5 && Once("shot_fire"))
			Shot("firing");
		if (m_fTime >= 16.5 && Once("fire_off"))
		{
			if (GunnerTurret())
				GunnerTurret().SetFireWeaponWanted(false);
		}
		if (m_fTime >= 17.5 && Once("ammo_after"))
		{
			int ammo = Ammo(GunnerTurret());
			Log(string.Format("M249 ammo after: %1", ammo));
			Check(ammo >= 0 && ammo < m_iAmmo, "M249 fired");
		}

		// first-person views: gunner, driver, rear middle
		if (m_fTime >= 18 && Once("pov_gunner"))
			Possess(GunnerOccupant());
		if (m_fTime >= 20 && Once("shot_pov_gunner"))
			Shot("pov_gunner");
		// turret sights: the turret controller owns ADS in a gun seat (the character's SetWeaponADS is ignored)
		if (m_fTime >= 20.2 && m_fTime < 21.8 && GunnerTurret())
		{
			GunnerTurret().SetWeaponADSInput(true);
			GunnerTurret().SetWeaponADS(true);
		}
		if (m_fTime >= 21.8 && Once("shot_ads"))
		{
			TurretControllerComponent tcAds = GunnerTurret();
			Check(tcAds && tcAds.IsWeaponADS(), "gunner aims down the sights");
			Shot("ads_gunner");
		}
		if (m_fTime >= 22.2 && Once("ads_off") && GunnerTurret())
		{
			GunnerTurret().SetWeaponADSInput(false);
			GunnerTurret().SetWeaponADS(false);
		}
		if (m_fTime >= 22.5 && Once("tp_gunner"))
		{
			IEntity g = GunnerOccupant();
			if (g)
			{
				CameraHandlerComponent camHandler = CameraHandlerComponent.Cast(g.FindComponent(CameraHandlerComponent));
				if (camHandler)
					camHandler.SetThirdPerson(true);
			}
		}
		if (m_fTime >= 24.5 && Once("shot_tp_gunner"))
			Shot("third_person_gunner");
		if (m_fTime >= 25 && Once("pov_driver"))
			Possess(m_aSeats[0].GetOccupant());
		if (m_fTime >= 27 && Once("shot_pov_driver"))
			Shot("pov_driver");
		if (m_fTime >= 28 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Grid on the runway, 4 per row, first row furthest ahead (the first entries drive off without hitting anything).
	protected void BeginCoyota()
	{
		Resource tyre = Resource.Load(OLD_S1203_TYRE);
		Check(tyre && tyre.IsValid(), "old S1203 tyre config (Coyota's axles inherit it) resolves - the 1.8 shim");

		// GM list: exactly one random-colour truck per weapon (PKM, M2HB, DShK, SPG-9) + the civilian one, no colours
		SCR_EntityCatalogManagerComponent mgr = SCR_EntityCatalogManagerComponent.GetInstance();
		array<ResourceName> gm = {};
		if (mgr)
			mgr.GetFilteredEditorPrefabsOfAllFactions(EEntityCatalogType.VEHICLE, EEditorMode.EDIT, gm, getFactionLessPrefabs: true);
		array<ResourceName> expect = { "{9CD543776A016BF0}Prefabs/Vehicles/Wheeled/SR5/Civ/SR5_Randomized.et", "{AC4C7B662ED0A7E3}Prefabs/Vehicles/Wheeled/SR5/Armed/PKM/SR5_Armed_PKM_Randomized.et", "{91080DC5BDDE8D18}Prefabs/Vehicles/Wheeled/SR5/Armed/M2HB/SR5_Armed_M2HB_Randomized.et", "{0DFF3CCFEB1257BA}Prefabs/Vehicles/Wheeled/SR5/Armed/DShK/SR5_Armed_DShK_Randomized.et", "{5DEE8EB6A3BEB636}Prefabs/Vehicles/Wheeled/SR5/Armed/SPG9/SR5_Armed_SPG9_Randomized.et" };
		int coyotaInGm;
		foreach (ResourceName res : gm)
		{
			if (!res.Contains("Wheeled/SR5/"))
				continue;
			coyotaInGm++;
			Log("GM list has Coyota " + res);
		}
		int expectedFound;
		foreach (ResourceName exp : expect)
		{
			if (gm.Contains(exp))
				expectedFound++;
		}
		Check(expectedFound == expect.Count() && coyotaInGm == expect.Count(), string.Format("GM list: one random-colour Coyota per weapon + civilian (%1 expected found of %2, %3 Coyota entries in total)", expectedFound, expect.Count(), coyotaInGm));

		foreach (int i, ResourceName truck : m_aCoyota)
		{
			int row = i / 4;
			int col = i - row * 4;
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			GroundFrame(64 - row * 10, -9 + col * 6, params.Transform);
			IEntity e = GetGame().SpawnEntityPrefab(Resource.Load(truck), GetGame().GetWorld(), params);
			Check(e != null, "spawned " + truck);
			m_aCoyotaEnts.Insert(e);
			m_aCoyotaY.Insert(params.Transform[3][1]);
		}

		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCoyotaTruck(int i)
	{
		IEntity e = m_aCoyotaEnts[i];
		string name = m_aCoyota[i];

		if (!e)
		{
			Check(false, name + " still exists after 4 s");
			return;
		}

		bool editable = SCR_EditableEntityComponent.GetEditableEntity(e) != null;
		float drop = m_aCoyotaY[i] - e.GetOrigin()[1];
		VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(e.FindComponent(VehicleWheeledSimulation));
		int wheels, contact;
		float rough, lng, lat;
		if (sim)
		{
			wheels = sim.WheelCount();
			for (int w = 0; w < wheels; w++)
			{
				if (sim.WheelHasContact(w))
					contact++;
			}
			if (wheels > 0)
			{
				rough = sim.WheelTyreGetRoughness(0);
				lng = sim.WheelTyreGetLongitudinalFriction(0);
				lat = sim.WheelTyreGetLateralFriction(0);
			}
		}

		Log(string.Format("COYOTA %1: editable %2, dropped %3 m, wheels %4 (%5 on the ground), tyre roughness %6 lng %7 lat %8", name, editable, drop.ToString(5, 2), wheels, contact, rough, lng, lat));
		Check(editable && wheels == 4 && contact == 4 && drop < 0.8, name + " stands on 4 wheels and is GM-editable");
		Check(Math.AbsFloat(rough - 0.15) < 0.01 && Math.AbsFloat(lng - 0.985) < 0.01 && Math.AbsFloat(lat - 0.73) < 0.01, name + " tyres have Coyota's values (0.15 / 0.985 / 0.73)");

		// armed trucks: a turret somewhere in the hierarchy with a weapon in it (DShK / SPG-9 come from the Integrity mods)
		if (name.Contains("/Armed/"))
		{
			TurretControllerComponent tc = FindTurret(e);
			BaseWeaponComponent weapon;
			if (tc && tc.GetWeaponManager())
				weapon = tc.GetWeaponManager().GetCurrentWeapon();
			string weaponName = "none";
			if (weapon && weapon.GetOwner().GetPrefabData())
				weaponName = weapon.GetOwner().GetPrefabData().GetPrefabName();
			Log(string.Format("COYOTA %1: turret %2, weapon %3, ammo %4", name, tc != null, weaponName, Ammo(tc)));
			Check(weapon != null, name + " has its gun");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent FindTurret(IEntity e)
	{
		TurretControllerComponent tc = TurretControllerComponent.Cast(e.FindComponent(TurretControllerComponent));
		if (tc)
			return tc;

		IEntity child = e.GetChildren();
		while (child)
		{
			tc = FindTurret(child);
			if (tc)
				return tc;
			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void TickCoyota()
	{
		if (m_fTime >= 4 && Once("coy_check"))
		{
			for (int i = 0; i < m_aCoyotaEnts.Count(); i++)
				CheckCoyotaTruck(i);
		}

		if (m_fTime >= 4.5 && Once("coy_cam") && m_aCoyotaEnts[0])
		{
			vector fwd = m_aCoyotaEnts[0].GetTransformAxis(2);
			vector centre = m_aCoyotaEnts[0].GetOrigin() - fwd * 20;
			SetCamWorld(centre - fwd * 32 + Vector(0, 14, 0) + m_aCoyotaEnts[0].GetTransformAxis(0) * 18, centre + Vector(0, 3, 0));
		}
		if (m_fTime >= 5.5 && Once("coy_shot"))
			Shot("coyota_overview");

		// first row: SR5_Red (0) and PKM_Red (2) drive off, empty (a seated driver brakes against scripted throttle)
		if (m_fTime >= 6 && Once("coy_drive_on"))
		{
			array<int> drivers = {0, 2};
			foreach (int d : drivers)
			{
				CarControllerComponent rc = CarControllerComponent.Cast(m_aCoyotaEnts[d].FindComponent(CarControllerComponent));
				if (rc)
				{
					rc.ForceStartEngine();
					rc.SetPersistentHandBrake(false);
				}
			}
		}
		if (m_fTime >= 6.5 && m_fTime < 13)
		{
			DriveFlatOut(m_aCoyotaEnts[0]);
			DriveFlatOut(m_aCoyotaEnts[2]);
		}
		if (m_fTime >= 10 && Once("coy_drive_shot"))
		{
			vector f2 = m_aCoyotaEnts[0].GetTransformAxis(2);
			SetCamWorld(m_aCoyotaEnts[0].GetOrigin() - f2 * 12 + Vector(0, 4, 0) + m_aCoyotaEnts[0].GetTransformAxis(0) * 6, m_aCoyotaEnts[0].GetOrigin() + Vector(0, 1, 0));
		}
		if (m_fTime >= 11 && Once("coy_drive_shot2"))
			Shot("coyota_driving");
		if (m_fTime >= 13 && Once("coy_drive_check"))
		{
			array<int> drivers2 = {0, 2};
			foreach (int d2 : drivers2)
			{
				float kmh = 0;
				if (m_aCoyotaEnts[d2] && m_aCoyotaEnts[d2].GetPhysics())
					kmh = m_aCoyotaEnts[d2].GetPhysics().GetVelocity().Length() * 3.6;
				Log(string.Format("COYOTA drive %1: %2 km/h after 6.5 s", m_aCoyota[d2], kmh.ToString(5, 1)));
				Check(kmh > 7, "Coyota truck drives (> 7 km/h): " + m_aCoyota[d2]);
			}
		}
		if (m_fTime >= 14 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Yaw of the 6T5 cradle in the mount's frame (the UAZ yaw bone is turned: local X = up; its forward stays level).
	protected float MountYaw(TurretControllerComponent tc)
	{
		if (!tc)
			return 0;

		Animation anim = tc.GetOwner().GetAnimation();
		if (!anim)
			return 0;

		vector m[4];
		anim.GetBoneMatrix(anim.GetBoneIndex("v_mount_jaw"), m);
		return Math.Atan2(m[2][0], m[2][2]) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	protected void TickMk19()
	{
		if (!m_Vehicle)
		{
			Check(false, "vehicle still exists");
			EndTest();
			return;
		}

		TurretControllerComponent tc = GunnerTurret();
		if (m_fTime >= 3 && Once("trunk"))
		{
			CheckWindowsAndTrunk();
			BaseWeaponComponent weapon;
			if (tc && tc.GetWeaponManager())
				weapon = tc.GetWeaponManager().GetCurrentWeapon();
			string weaponName = "none";
			if (weapon && weapon.GetOwner().GetPrefabData())
				weaponName = weapon.GetOwner().GetPrefabData().GetPrefabName();
			Check(weaponName.Contains("JMK_HGL_Mk19_Pintle"), "front gunner has the Jackal's Mk19 (" + weaponName + ")");
			Check(Ammo(tc) == 32, string.Format("Mk19 loaded with a 32-round belt (%1)", Ammo(tc)));
			if (weapon)
			{
				vector wmin, wmax;
				weapon.GetOwner().GetWorldBounds(wmin, wmax);
				Log(string.Format("Mk19 at %1 (vehicle space), bounds %2 .. %3, scale %4", m_Vehicle.CoordToLocal(weapon.GetOwner().GetOrigin()), m_Vehicle.CoordToLocal(wmin), m_Vehicle.CoordToLocal(wmax), weapon.GetOwner().GetScale()));
			}
			Check(RearTurret() && Ammo(RearTurret()) > 0, "rear M249 still there and loaded");
		}

		// outside views of the gun on the dash
		if (m_fTime >= 4 && Once("cam1"))
			SetCam(Vector(3.5, 1.8, 5.5), Vector(0.2, 1.6, 0.5));
		if (m_fTime >= 5 && Once("shot1"))
			Shot("mk19_front_right");
		if (m_fTime >= 5.2 && Once("cam2"))
			SetCam(Vector(0.4, 1.6, 5.2), Vector(0.4, 1.6, 1.0));
		if (m_fTime >= 6 && Once("shot2"))
			Shot("mk19_front");
		if (m_fTime >= 6.2 && Once("cam3"))
			SetCam(m_vFocus + Vector(1.55, 0.4, 1.0), m_vFocus + Vector(0, 0.4, 0.3));
		if (m_fTime >= 7 && Once("shot3"))
			Shot("mk19_gunner_side");
		if (m_fTime >= 7.2 && Once("cam4"))
			SetCam(m_vFocus + Vector(0.5, 0.45, 2.4), m_vFocus + Vector(-0.05, 0.4, 0));
		if (m_fTime >= 8 && Once("shot4"))
			Shot("mk19_through_windshield");
		if (m_fTime >= 8.2 && Once("cam5"))
			SetCam(Vector(-3.8, 2.4, -6.0), Vector(0, 1.5, -0.8));
		if (m_fTime >= 9 && Once("shot5"))
			Shot("mk19_rear_left");

		// Mk19 fires 3 s at the car 32 m ahead
		if (m_fTime >= 9.5 && Once("fire_on"))
		{
			m_iAmmo = Ammo(tc);
			m_fTargetHealth = TotalHealth(m_Target);
			m_fOwnHealth = TotalHealth(m_Vehicle);
			Log(string.Format("Mk19 ammo before: %1, target health %2, own health %3", m_iAmmo, m_fTargetHealth, m_fOwnHealth));
			SetCam(Vector(7, 3, 6), Vector(0, 1.2, 20));
			if (tc)
				tc.SetFireWeaponWanted(true);
		}
		if (m_fTime >= 11 && Once("shot_fire"))
			Shot("mk19_firing");
		if (m_fTime >= 12.5 && Once("fire_off") && tc)
			tc.SetFireWeaponWanted(false);
		if (m_fTime >= 14.5 && Once("fire_check"))
		{
			int ammo = Ammo(tc);
			float tgt = TotalHealth(m_Target);
			float own = TotalHealth(m_Vehicle);
			Log(string.Format("Mk19 ammo after: %1, target health %2, own health %3", ammo, tgt, own));
			Check(ammo >= 0 && ammo < m_iAmmo, "Mk19 fired");
			Check(tgt < m_fTargetHealth - 1, "Mk19 grenades hit the car 32 m ahead");
			Check(own >= m_fOwnHealth - 1, "Mk19 does not damage its own van");
		}

		// gunner's view: ADS straight ahead, then the swing sweep (radians!) with an ADS shot per angle
		if (m_fTime >= 15 && Once("pov"))
			Possess(GunnerOccupant());
		if (m_fTime >= 17 && Once("shot_pov"))
			Shot("mk19_pov_gunner");
		float sweepT0 = 17.5;
		if (m_fTime >= sweepT0 && tc)
		{
			tc.SetWeaponADSInput(true);
			tc.SetWeaponADS(true);
		}
		foreach (int i, float a : m_aMk19Yaw)
		{
			float t0 = sweepT0 + i * 2.5;
			if (m_fTime >= t0 && m_fTime < t0 + 2.5 && tc)
				tc.SetAimingAngles(a * Math.DEG2RAD, 0);
			if (m_fTime >= t0 + 2 && Once(string.Format("yaw_%1", i)))
			{
				float real = MountYaw(tc);
				Log(string.Format("MK19 YAW asked %1 cradle %2 ADS %3", a, real.ToString(6, 1), tc && tc.IsWeaponADS()));
				Shot(string.Format("mk19_ads_yaw_%1", a));
				if (a == 0)
					Check(tc && tc.IsWeaponADS(), "Mk19 gunner aims down the sights");
				if (a == -60)
					Check(Math.AbsFloat(real + 32) < 1.5, string.Format("Mk19 swings left to the pillar limit -32 (%1)", real.ToString(6, 1)));
				if (a == 89)
					Check(Math.AbsFloat(real - 80) < 1.5, string.Format("Mk19 swings right to the limit +80 (%1)", real.ToString(6, 1)));
			}
		}

		// outside look at the gun at both limits (third person off, GM camera back)
		float outT0 = sweepT0 + m_aMk19Yaw.Count() * 2.5;
		if (m_fTime >= outT0 && Once("ads_off") && tc)
		{
			tc.SetWeaponADSInput(false);
			tc.SetWeaponADS(false);
			OpenEditor();
		}
		if (m_fTime >= outT0 && m_fTime < outT0 + 2.5 && tc)
			tc.SetAimingAngles(-32 * Math.DEG2RAD, 0);
		if (m_fTime >= outT0 + 0.5 && m_fTime < outT0 + 2.5)
			SetCam(Vector(-1.2, 2.6, 4.2), Vector(0.3, 1.5, 1.4));
		if (m_fTime >= outT0 + 2 && Once("out_left"))
			Shot("mk19_outside_left_limit");
		if (m_fTime >= outT0 + 2.5 && m_fTime < outT0 + 5 && tc)
			tc.SetAimingAngles(80 * Math.DEG2RAD, 0);
		if (m_fTime >= outT0 + 2.5 && m_fTime < outT0 + 5)
			SetCam(Vector(3.2, 2.4, 2.4), Vector(0.5, 1.5, 1.3));
		if (m_fTime >= outT0 + 4.5 && Once("out_right"))
			Shot("mk19_outside_right_limit");

		// rear M249 still works
		if (m_fTime >= outT0 + 5 && Once("rear_fire_on"))
		{
			m_iAmmo = Ammo(RearTurret());
			if (RearTurret())
				RearTurret().SetFireWeaponWanted(true);
		}
		if (m_fTime >= outT0 + 6 && Once("rear_fire_off") && RearTurret())
			RearTurret().SetFireWeaponWanted(false);
		if (m_fTime >= outT0 + 7 && Once("rear_fire_check"))
		{
			int rearAmmo = Ammo(RearTurret());
			Check(rearAmmo >= 0 && rearAmmo < m_iAmmo, "rear M249 fired");
		}
		if (m_fTime >= outT0 + 8 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginMk19Place()
	{
		// probe without a gun for the dash/hood profile, then one test van per offset with a gunner in the front turret
		m_Probe = SpawnAt(S1203_TRANSPORT, 20, -9);
		foreach (int i, ResourceName van : m_aPlaceVans)
		{
			IEntity e = SpawnAt(van, 20, i * 7);
			m_aPlaceEnts.Insert(e);
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			GroundFrame(16, i * 7 + 3, params.Transform);
			m_aCrew.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params));
		}

		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent FrontTurretOf(IEntity veh)
	{
		if (!veh)
			return null;

		SlotManagerComponent slots = SlotManagerComponent.Cast(veh.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("BVM_GunnerMG");
		if (!info || !info.GetAttachedEntity())
			return null;

		return TurretControllerComponent.Cast(info.GetAttachedEntity().FindComponent(TurretControllerComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected void TickMk19Place()
	{
		// seat the gunners (teleport, retried while the vans settle)
		if (m_fTime >= 1 && m_fTime < 3.5)
		{
			foreach (int i, IEntity van : m_aPlaceEnts)
			{
				TurretControllerComponent tc = FrontTurretOf(van);
				ChimeraCharacter ch = ChimeraCharacter.Cast(m_aCrew[i]);
				if (!tc || !ch || ch.IsInVehicle())
					continue;

				SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(tc.GetOwner().FindComponent(SCR_BaseCompartmentManagerComponent));
				array<BaseCompartmentSlot> slots = {};
				mgr.GetCompartments(slots);
				ch.GetCompartmentAccessComponent().GetInVehicle(tc.GetOwner(), slots[0], true, -1, ECloseDoorAfterActions.INVALID, false);
			}
		}

		if (m_fTime >= 4 && Once("measure"))
		{
			// dash / windshield-frame / hood line along the gun (x = 0.449), straight down from just under the roof
			BaseWorld world = GetGame().GetWorld();
			for (float z = 1.2; z <= 2.81; z += 0.05)
			{
				TraceParam tp = new TraceParam();
				tp.Start = m_Probe.CoordToParent(Vector(0.449, 1.78, z));
				tp.End = m_Probe.CoordToParent(Vector(0.449, 0.3, z));
				tp.Flags = TraceFlags.ENTS;
				float frac = world.TraceMove(tp, null);
				if (frac < 1)
					Log(string.Format("DASH x=0.449 z=%1 top y=%2", z.ToString(4, 2), (1.78 - frac * 1.48).ToString(5, 3)));
			}

			foreach (int j, IEntity v2 : m_aPlaceEnts)
			{
				TurretControllerComponent tc2 = FrontTurretOf(v2);
				BaseWeaponComponent weapon;
				if (tc2 && tc2.GetWeaponManager())
					weapon = tc2.GetWeaponManager().GetCurrentWeapon();
				if (!weapon)
				{
					Log(string.Format("PLACE dz=%1: no weapon", m_aPlaceDz[j]));
					continue;
				}

				vector wmin, wmax;
				weapon.GetOwner().GetWorldBounds(wmin, wmax);
				vector a = v2.CoordToLocal(wmin);
				vector b = v2.CoordToLocal(wmax);
				Log(string.Format("PLACE dz=%1: Mk19 root %2, z %3 .. %4, y %5 .. %6, gunner seated %7", m_aPlaceDz[j], v2.CoordToLocal(weapon.GetOwner().GetOrigin()), Math.Min(a[2], b[2]), Math.Max(a[2], b[2]), Math.Min(a[1], b[1]), Math.Max(a[1], b[1]), ChimeraCharacter.Cast(m_aCrew[j]).IsInVehicle()));
			}
		}

		if (m_sMode == "mk19shots")
		{
			TickMk19Shots();
			return;
		}

		// per van: side view at gun height from the right, and a close-up from the driver's side onto the gunner and grips
		foreach (int k, IEntity v3 : m_aPlaceEnts)
		{
			float t0 = 5 + k * 3;
			if (m_fTime >= t0 && Once(string.Format("side_cam_%1", k)))
			{
				m_Vehicle = v3;
				SetCam(Vector(2.8, 1.55, 1.9), Vector(0.45, 1.4, 1.9));
			}
			if (m_fTime >= t0 + 1 && Once(string.Format("side_shot_%1", k)))
				Shot(string.Format("mk19place_dz%1_side", (m_aPlaceDz[k] * 100).ToString()));
			if (m_fTime >= t0 + 1.25 && Once(string.Format("in_cam_%1", k)))
				SetCam(Vector(-0.35, 1.55, 1.15), Vector(0.5, 1.3, 1.8));
			if (m_fTime >= t0 + 2.25 && Once(string.Format("in_shot_%1", k)))
				Shot(string.Format("mk19place_dz%1_inside", (m_aPlaceDz[k] * 100).ToString()));
		}

		if (m_fTime >= 5 + m_aPlaceEnts.Count() * 3 + 0.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Mk19 placement review on the real van (one van, gunner seated by TickMk19Place): bounds, hands, five views.
	protected void TickMk19Shots()
	{
		IEntity van = m_aPlaceEnts[0];
		if (!van)
			return;

		m_Vehicle = van;
		// dash top under the gun on the vanilla S1203 (probe), windshield glass excluded: grid x 0.00..0.70, z 1.30..2.25
		if (m_fTime >= 4.25 && Once("dash_grid") && m_Probe)
		{
			SlotManagerComponent probeSlots = SlotManagerComponent.Cast(m_Probe.FindComponent(SlotManagerComponent));
			EntitySlotInfo glass = probeSlots.GetSlotByName("Window_front");
			IEntity glassEnt;
			if (glass)
				glassEnt = glass.GetAttachedEntity();
			BaseWorld world = GetGame().GetWorld();
			for (float gx = 0.0; gx <= 0.71; gx += 0.1)
			{
				string row = "";
				for (float gz = 1.30; gz <= 2.26; gz += 0.05)
				{
					TraceParam tp = new TraceParam();
					tp.Start = m_Probe.CoordToParent(Vector(gx, 1.70, gz));
					tp.End = m_Probe.CoordToParent(Vector(gx, 0.3, gz));
					tp.Flags = TraceFlags.ENTS;
					tp.Exclude = glassEnt;
					float frac = world.TraceMove(tp, null);
					row += " " + (1.70 - frac * 1.4).ToString(4, 2);
				}
				Log(string.Format("DASHGRID x=%1 z1.30..2.25/0.05:%2", gx.ToString(3, 1), row));
			}
		}
		if (m_fTime >= 4.5 && Once("shots_log"))
		{
			TurretControllerComponent tc = FrontTurretOf(van);
			BaseWeaponComponent weapon;
			if (tc && tc.GetWeaponManager())
				weapon = tc.GetWeaponManager().GetCurrentWeapon();
			if (weapon)
			{
				// the gun and its children (the belt box hangs on the weapon as an attached entity)
				IEntity part = weapon.GetOwner();
				vector wmin, wmax;
				part.GetWorldBounds(wmin, wmax);
				Log(string.Format("SHOTS Mk19 root %1, bounds %2 .. %3", van.CoordToLocal(part.GetOrigin()), van.CoordToLocal(wmin), van.CoordToLocal(wmax)));
				IEntity child = part.GetChildren();
				while (child)
				{
					vector cmin, cmax;
					child.GetWorldBounds(cmin, cmax);
					string cname = "?";
					if (child.GetPrefabData())
						cname = child.GetPrefabData().GetPrefabName();
					Log(string.Format("SHOTS child %1 at %2, bounds %3 .. %4", cname, van.CoordToLocal(child.GetOrigin()), van.CoordToLocal(cmin), van.CoordToLocal(cmax)));
					child = child.GetSibling();
				}
			}

			IEntity gunner = m_aCrew[0];
			Animation anim = gunner.GetAnimation();
			if (anim)
			{
				array<string> bones = {"RightHand", "LeftHand", "Head", "Hips"};
				foreach (string b : bones)
				{
					vector m[4];
					anim.GetBoneMatrix(anim.GetBoneIndex(b), m);
					Log(string.Format("SHOTS gunner %1 at %2 (vehicle space)", b, van.CoordToLocal(gunner.CoordToParent(m[3]))));
				}
			}
		}

		array<vector> eyes = {Vector(2.8, 1.55, 1.9), Vector(2.7, 1.8, 4.3), Vector(0.95, 1.6, 3.4), Vector(-0.35, 1.55, 1.15), Vector(-0.05, 1.6, 1.25), Vector(1.5, 1.2, 2.5), Vector(-0.1, 1.45, 1.55)};
		array<vector> targets = {Vector(0.45, 1.4, 1.9), Vector(0.45, 1.35, 1.8), Vector(0.45, 1.3, 1.9), Vector(0.5, 1.3, 1.8), Vector(0.45, 1.2, 1.55), Vector(0.45, 1.2, 1.95), Vector(0.45, 1.15, 1.95)};
		array<string> names = {"side", "45_front_right", "front_close", "inside_gunner", "inside_hands", "rod_low_right", "rod_inside"};
		foreach (int i, string n : names)
		{
			float t0 = 5 + i * 1.5;
			if (m_fTime >= t0 && Once("shots_cam_" + n))
				SetCam(eyes[i], targets[i]);
			if (m_fTime >= t0 + 1 && Once("shots_shot_" + n))
				Shot("mk19_" + n);
		}

		// aimed poses at the limits (gunner possessed, script camera: the GM camera cannot be steered then)
		float poseT0 = 5 + names.Count() * 1.5 + 0.5;
		if (m_fTime >= poseT0 && Once("poses_possess"))
			Possess(m_aCrew[0]);
		array<float> poseYaw = {0, 0, -32, 80};
		array<float> posePitch = {-45, 30, 0, 0};	// beyond the limits on purpose: logs where the gun stops
		array<string> poseName = {"down", "up", "left", "right"};
		TurretControllerComponent ptc = FrontTurretOf(van);
		foreach (int k, string pn : poseName)
		{
			float p0 = poseT0 + 1 + k * 3;
			if (m_fTime >= p0 && m_fTime < p0 + 3 && ptc)
				ptc.SetAimingAngles(poseYaw[k] * Math.DEG2RAD, posePitch[k] * Math.DEG2RAD);
			if (m_fTime >= p0 + 1 && m_fTime < p0 + 1.75)
				ScriptCam(Vector(2.8, 1.55, 2.0), Vector(0.45, 1.45, 2.0));
			if (m_fTime >= p0 + 1.75 && Once("pose_side_" + pn))
				Shot("mk19_pose_" + pn + "_side");
			if (m_fTime >= p0 + 2 && m_fTime < p0 + 2.75)
				ScriptCam(Vector(-0.35, 1.6, 1.2), Vector(0.5, 1.35, 1.9));
			if (m_fTime >= p0 + 2.75 && Once("pose_in_" + pn))
			{
				TurretComponent ptur = TurretComponent.Cast(ptc.GetOwner().FindComponent(TurretComponent));
				vector aimRot;
				if (ptur)
					aimRot = ptur.GetAimingRotation();
				Log(string.Format("POSE %1: asked yaw %2 pitch %3, cradle yaw %4, turret aiming rotation %5", pn, poseYaw[k], posePitch[k], MountYaw(ptc).ToString(6, 1), aimRot));
				Shot("mk19_pose_" + pn + "_inside");
			}
		}

		if (m_fTime >= poseT0 + 1 + poseName.Count() * 3 + 0.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Script camera at a vehicle-space eye point looking at a target (for shots while a character is possessed).
	protected void ScriptCam(vector eyeLocal, vector targetLocal)
	{
		if (!m_ScriptCam)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			m_ScriptCam = CameraBase.Cast(GetGame().SpawnEntity(CameraBase, GetGame().GetWorld(), params));
		}
		if (!m_ScriptCam)
			return;

		vector eye = m_Vehicle.CoordToParent(eyeLocal);
		vector dir = m_Vehicle.CoordToParent(targetLocal) - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		m_ScriptCam.SetWorldTransform(m);
		GetGame().GetCameraManager().SetCamera(m_ScriptCam);
	}

	//------------------------------------------------------------------------------------------------
	protected TurretControllerComponent RearTurret()
	{
		if (!m_Vehicle)
			return null;

		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		EntitySlotInfo info = slots.GetSlotByName("BVM_RearMG");
		if (!info || !info.GetAttachedEntity())
			return null;

		return TurretControllerComponent.Cast(info.GetAttachedEntity().FindComponent(TurretControllerComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected BaseCompartmentSlot RearSeat()
	{
		TurretControllerComponent tc = RearTurret();
		if (!tc)
			return null;

		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(tc.GetOwner().FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		if (mgr)
			mgr.GetCompartments(slots);
		if (slots.IsEmpty())
			return null;

		return slots[0];
	}

	//------------------------------------------------------------------------------------------------
	//! Sum of all hit zone health of a vehicle and its parts (windows, wheels, turrets).
	protected float TotalHealth(IEntity veh)
	{
		if (!veh)
			return 0;

		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.Cast(veh.FindComponent(SCR_DamageManagerComponent));
		if (!dmg)
			return 0;

		array<HitZone> zones = {};
		dmg.GetAllHitZonesInHierarchy(zones);
		float sum;
		foreach (HitZone hz : zones)
			sum += hz.GetHealth();

		return sum;
	}

	//------------------------------------------------------------------------------------------------
	//! Vehicle-space trace; logs where it hits (or "clear").
	protected float TraceLocal(string what, vector from, vector to, IEntity exclude = null)
	{
		TraceParam tp = new TraceParam();
		tp.Start = m_Vehicle.CoordToParent(from);
		tp.End = m_Vehicle.CoordToParent(to);
		tp.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		tp.Exclude = exclude;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		if (frac >= 1)
		{
			Log(string.Format("TRACE %1: clear", what));
			return 1;
		}

		string ent = "world";
		if (tp.TraceEnt && tp.TraceEnt.GetPrefabData())
			ent = tp.TraceEnt.GetPrefabData().GetPrefabName();
		Log(string.Format("TRACE %1: hit at %2 (%3)", what, m_Vehicle.CoordToLocal(tp.Start + (tp.End - tp.Start) * frac), ent));
		return frac;
	}

	//------------------------------------------------------------------------------------------------
	protected void MeasureCargo()
	{
		// cargo floor at the centre line, from the cabin to the rear edge
		for (float z = 0.4; z >= -2.01; z -= 0.3)
			TraceLocal(string.Format("floor z=%1", z.ToString(4, 1)), Vector(0, 1.5, z), Vector(0, 0.2, z));
		TraceLocal("floor at the stool", Vector(0.35, 1.5, -0.6), Vector(0.35, 0.2, -0.6));
		// is the (hidden) liftgate still solid? from inside out and from outside in, two heights
		array<float> ys = {0.9, 1.4};
		foreach (float y : ys)
		{
			TraceLocal(string.Format("rear opening inside->out y=%1", y), Vector(0, y, -1.75), Vector(0, y, -3.5));
			TraceLocal(string.Format("rear opening outside->in y=%1", y), Vector(0, y, -3.5), Vector(0, y, -1.75));
		}

		// props (crate stack, 5.56 box, stool): built, attached to the van, with a model
		SlotManagerComponent slotMgr = SlotManagerComponent.Cast(m_Vehicle.FindComponent(SlotManagerComponent));
		array<string> props = {"BVM_Crate1", "BVM_Crate2", "BVM_RearSeat", "BVM_BenchFootL", "BVM_BenchFootR", "BVM_Bench", "BVM_Compass", "BVM_RoofSeat"};
		int propsOk;
		foreach (string propSlot : props)
		{
			EntitySlotInfo propInfo = slotMgr.GetSlotByName(propSlot);
			IEntity prop;
			if (propInfo)
				prop = propInfo.GetAttachedEntity();
			// the roof seat part has no model (only its compartment)
			bool ok = prop && prop.GetParent() == m_Vehicle && (prop.GetVObject() || propSlot == "BVM_RoofSeat");
			if (ok)
			{
				propsOk++;
				Log(string.Format("prop %1 at %2 (vehicle space)", propSlot, m_Vehicle.CoordToLocal(prop.GetOrigin())));
			}
			else
				Log("prop missing or not attached: " + propSlot);
		}
		Check(propsOk == props.Count(), "crate stack, seat box, bench (+ its two cans), compass and roof seat are attached to the van");

		BVM_HiddenBonesComponent hidden = BVM_HiddenBonesComponent.Cast(m_Vehicle.FindComponent(BVM_HiddenBonesComponent));
		Check(hidden && hidden.GetHiddenBoneCount() == 3, "liftgate bones found for hiding (v_door_rear + 2 struts)");
		Animation anim = m_Vehicle.GetAnimation();
		if (anim)
		{
			vector m[4];
			anim.GetBoneMatrix(anim.GetBoneIndex("v_door_rear"), m);
			Log(string.Format("v_door_rear bone axis lengths %1 %2 %3", m[0].Length(), m[1].Length(), m[2].Length()));
		}
	}

	//------------------------------------------------------------------------------------------------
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
		if (sim.EngineGetRPM() > 0.85 * sim.EngineGetRPMMax() && gear < top)
			gear++;
		m_mGear.Set(veh, gear);
		sim.SetBreak(0, false);
		sim.SetGear(gear);
		sim.SetClutch(1);
		sim.SetThrottle(1);
		return veh.GetPhysics().GetVelocity().Length() * 3.6;
	}

	//------------------------------------------------------------------------------------------------
	protected void TickNoTail()
	{
		if (!m_Vehicle)
		{
			Check(false, "vehicle still exists");
			EndTest();
			return;
		}

		if (m_fTime >= 2.5 && Once("measure"))
			MeasureCargo();
		if (m_fTime >= 3 && Once("trunk"))
			CheckWindowsAndTrunk();

		// rear gunner: from 3.5 m behind the van, normal (animated) get-in, filmed from the left rear
		if (m_fTime >= 3.5 && Once("rear_walkin"))
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			GroundFrame(16.5, 0, params.Transform);
			m_RearCrew = GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params);
			SetCam(Vector(-3.4, 1.8, -4.2), Vector(0, 1.1, -1.2));
		}
		if (m_fTime >= 4.5 && Once("rear_getin"))
		{
			ChimeraCharacter ch = ChimeraCharacter.Cast(m_RearCrew);
			if (ch && m_RearSeat)
				ch.GetCompartmentAccessComponent().GetInVehicle(m_RearSeat.GetOwner(), m_RearSeat, false, -1, ECloseDoorAfterActions.INVALID, false);
		}
		if (m_fTime >= 4.5 && m_fTime < 11 && m_RearCrew)
		{
			// root and head (the root jumps into the seat; the head shows where the body really is)
			vector head = m_RearCrew.GetOrigin();
			Animation crewAnim = m_RearCrew.GetAnimation();
			if (crewAnim)
			{
				vector hm[4];
				crewAnim.GetBoneMatrix(crewAnim.GetBoneIndex("Head"), hm);
				head = m_RearCrew.CoordToParent(hm[3]);
			}
			Log(string.Format("GETIN rear gunner root %1 head %2 (vehicle space), in vehicle %3", m_Vehicle.CoordToLocal(m_RearCrew.GetOrigin()), m_Vehicle.CoordToLocal(head), ChimeraCharacter.Cast(m_RearCrew).IsInVehicle()));
		}
		// dense shots around the moment the root jumps into the seat (the body showed on the roof there)
		if (m_fTime >= 6 && m_fTime <= 7 && Once(string.Format("getin_dense_%1", m_fTime)))
			Shot(string.Format("rear_getin_t%1", (m_fTime * 100).ToString()));
		if (m_fTime >= 5.5 && Once("getin_a"))
			Shot("rear_getin_1");
		if (m_fTime >= 6.5 && Once("getin_b"))
			Shot("rear_getin_2");
		if (m_fTime >= 7.5 && Once("getin_c"))
			Shot("rear_getin_3");
		if (m_fTime >= 9.5 && Once("getin_d"))
			Shot("rear_getin_4");
		if (m_fTime >= 11 && Once("getin_check"))
		{
			bool animated = m_RearSeat && m_RearSeat.GetOccupant() == m_RearCrew;
			Check(animated, "rear gunner got in by himself (animated get-in, not teleported)");
			ChimeraCharacter ch2 = ChimeraCharacter.Cast(m_RearCrew);
			if (!animated && ch2 && m_RearSeat)
				ch2.GetCompartmentAccessComponent().GetInVehicle(m_RearSeat.GetOwner(), m_RearSeat, true, -1, ECloseDoorAfterActions.INVALID, false);
		}
		if (m_fTime >= 12 && Once("rear_seated"))
		{
			Check(m_RearSeat && m_RearSeat.GetOccupant() != null, "rear gunner seated");
			if (m_RearSeat && m_RearSeat.GetOccupant())
				Log(string.Format("rear gunner at %1 (vehicle space)", m_Vehicle.CoordToLocal(m_RearSeat.GetOccupant().GetOrigin())));
		}

		// exterior / interior views
		if (m_fTime >= 12.2 && Once("cam1"))
			SetCam(Vector(3.5, 1.8, 5.5), Vector(0.2, 1.6, 0.5));
		if (m_fTime >= 13 && Once("shot1"))
			Shot("front_right");
		if (m_fTime >= 13.2 && Once("cam2"))
			SetCam(Vector(-3.8, 2.4, -6.0), Vector(0, 1.5, -0.8));
		if (m_fTime >= 14 && Once("shot2"))
			Shot("rear_left");
		if (m_fTime >= 14.2 && Once("cam3"))
			SetCam(Vector(0.3, 1.6, -5.2), Vector(0, 1.3, -1.0));
		if (m_fTime >= 15 && Once("shot3"))
			Shot("rear_open");
		if (m_fTime >= 15.2 && Once("cam4"))
			SetCam(Vector(0.7, 1.55, -3.0), Vector(0, 1.15, -1.0));
		if (m_fTime >= 16 && Once("shot4"))
			Shot("rear_closeup");
		if (m_fTime >= 16.2 && Once("cam5"))
			SetCam(Vector(-0.05, 1.6, 0.85), Vector(0, 1.1, -1.5));
		if (m_fTime >= 17 && Once("shot5"))
			Shot("cargo_from_cab");
		if (m_fTime >= 17.2 && Once("cam6"))
			SetCam(Vector(-2.6, 1.5, -0.9), Vector(0, 1.15, -0.9));
		if (m_fTime >= 18 && Once("shot6"))
			Shot("cargo_left_side");
		if (m_fTime >= 18.2 && Once("cam7"))
			SetCam(m_vFocus + Vector(1.6, 0.3, 0.2), m_vFocus);
		if (m_fTime >= 19 && Once("shot7"))
			Shot("rear_gunner_right_side");

		// rear gun fires 2 s at the car 15 m behind
		if (m_fTime >= 19.5 && Once("rear_fire_on"))
		{
			m_iAmmo = Ammo(RearTurret());
			m_fTargetHealth = TotalHealth(m_Target);
			m_fOwnHealth = TotalHealth(m_Vehicle);
			Log(string.Format("rear M249 ammo before: %1, target health %2, own health %3", m_iAmmo, m_fTargetHealth, m_fOwnHealth));
			SetCam(Vector(-6, 2.6, -7), Vector(0, 1.2, -8));
			if (RearTurret())
				RearTurret().SetFireWeaponWanted(true);
		}
		if (m_fTime >= 20.5 && Once("shot_rear_fire"))
			Shot("rear_firing");
		if (m_fTime >= 21.5 && Once("rear_fire_off") && RearTurret())
			RearTurret().SetFireWeaponWanted(false);
		if (m_fTime >= 22.5 && Once("rear_fire_check"))
		{
			int ammo = Ammo(RearTurret());
			float tgt = TotalHealth(m_Target);
			float own = TotalHealth(m_Vehicle);
			Log(string.Format("rear M249 ammo after: %1, target health %2, own health %3", ammo, tgt, own));
			Check(ammo >= 0 && ammo < m_iAmmo, "rear M249 fired");
			Check(tgt < m_fTargetHealth, "rear M249 hits the car 15 m behind (through the open rear)");
			Check(own >= m_fOwnHealth - 0.01, "rear M249 does not hit its own van");
		}

		// front gun still works
		if (m_fTime >= 23 && Once("front_fire_on"))
		{
			m_iAmmo = Ammo(GunnerTurret());
			if (GunnerTurret())
				GunnerTurret().SetFireWeaponWanted(true);
		}
		if (m_fTime >= 24 && Once("front_fire_off") && GunnerTurret())
			GunnerTurret().SetFireWeaponWanted(false);
		if (m_fTime >= 25 && Once("front_fire_check"))
		{
			int ammoF = Ammo(GunnerTurret());
			Check(ammoF >= 0 && ammoF < m_iAmmo, "front M249 fired");
		}

		// rear gunner's views
		if (m_fTime >= 25.2 && Once("pov_rear") && m_RearSeat)
			Possess(m_RearSeat.GetOccupant());
		if (m_fTime >= 27 && Once("shot_pov_rear"))
			Shot("pov_rear_gunner");
		if (m_fTime >= 27.2 && m_fTime < 28.8 && RearTurret())
		{
			RearTurret().SetWeaponADSInput(true);
			RearTurret().SetWeaponADS(true);
		}
		if (m_fTime >= 28.8 && Once("shot_ads_rear"))
		{
			Check(RearTurret() && RearTurret().IsWeaponADS(), "rear gunner aims down the sights");
			Shot("ads_rear_gunner");
		}
		if (m_fTime >= 29 && Once("ads_off_rear") && RearTurret())
		{
			RearTurret().SetWeaponADSInput(false);
			RearTurret().SetWeaponADS(false);
		}
		if (m_fTime >= 29.2 && Once("tp_rear") && m_RearSeat)
		{
			IEntity g = m_RearSeat.GetOccupant();
			if (g)
			{
				CameraHandlerComponent camHandler = CameraHandlerComponent.Cast(g.FindComponent(CameraHandlerComponent));
				if (camHandler)
					camHandler.SetThirdPerson(true);
			}
		}
		if (m_fTime >= 31 && Once("shot_tp_rear"))
			Shot("third_person_rear_gunner");

		// rear gunner gets out (animated, like the player's get-out action), filmed from the left rear
		if (m_fTime >= 31.2 && Once("getout_editor"))
			OpenEditor();
		// the reopened editor moves its camera for a while: keep setting ours
		if (m_fTime >= 32 && m_fTime < 37)
			SetCam(Vector(3.6, 1.8, -3.6), Vector(0.3, 1.0, -0.8));
		if (m_fTime >= 32.25 && Once("rear_getout") && m_RearSeat && m_RearSeat.GetOccupant())
		{
			ChimeraCharacter leaver = ChimeraCharacter.Cast(m_RearSeat.GetOccupant());
			m_RearCrew = leaver;
			leaver.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false);
		}
		if (m_fTime >= 31.5 && m_fTime < 37 && m_RearCrew)
			Log(string.Format("GETOUT rear gunner at %1 (vehicle space), in vehicle %2", m_Vehicle.CoordToLocal(m_RearCrew.GetOrigin()), ChimeraCharacter.Cast(m_RearCrew).IsInVehicle()));
		if (m_fTime >= 33 && Once("getout_a"))
			Shot("rear_getout_1");
		if (m_fTime >= 33.5 && Once("getout_b"))
			Shot("rear_getout_2");
		if (m_fTime >= 35.5 && Once("getout_c"))
			Shot("rear_getout_3");
		if (m_fTime >= 37 && Once("getout_check"))
		{
			bool outside = m_RearCrew && !ChimeraCharacter.Cast(m_RearCrew).IsInVehicle();
			Check(outside, "rear gunner got out");
			if (outside)
				Log(string.Format("rear gunner stands at %1 (vehicle space)", m_Vehicle.CoordToLocal(m_RearCrew.GetOrigin())));
		}

		// race: No-Tail vs S1203 Rebel vs vanilla S1203 vs WCS rally S105, 12 s flat out, empty (a seated driver brakes)
		if (m_fTime >= 37.5 && Once("drive_on"))
		{
			if (m_Target)
				SCR_EntityHelper.DeleteEntityAndChildren(m_Target);
			IEntity drv = m_aSeats[0].GetOccupant();
			if (drv)
				SCR_EntityHelper.DeleteEntityAndChildren(drv);
			array<IEntity> racers = {m_Vehicle, m_RefS1203, m_RefVanilla, m_Probe};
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
			SetCam(Vector(-5, 3, -9), Vector(0, 1, 6));
		}
		if (m_fTime >= 38.5 && m_fTime < 50.5)
		{
			float vN = DriveFlatOut(m_Vehicle);
			float vS = DriveFlatOut(m_RefS1203);
			float vR = DriveFlatOut(m_Probe);
			float vV = DriveFlatOut(m_RefVanilla);
			m_fTopVanilla = Math.Max(m_fTopVanilla, vV);
			if (m_fT80Vanilla < 0 && vV >= 80)
				m_fT80Vanilla = m_fTime - 38.5;
			m_fTopNoTail = Math.Max(m_fTopNoTail, vN);
			m_fTopS1203 = Math.Max(m_fTopS1203, vS);
			m_fTopRally = Math.Max(m_fTopRally, vR);
			float tr = m_fTime - 38.5;
			if (m_fT80NoTail < 0 && vN >= 80)
				m_fT80NoTail = tr;
			if (m_fT80S1203 < 0 && vS >= 80)
				m_fT80S1203 = tr;
			if (m_fT80Rally < 0 && vR >= 80)
				m_fT80Rally = tr;
			if (Math.AbsFloat(m_fTime - Math.Round(m_fTime)) < 0.01)
			{
				VehicleWheeledSimulation sim = VehicleWheeledSimulation.Cast(m_Vehicle.FindComponent(VehicleWheeledSimulation));
				Log(string.Format("race t=%1 No-Tail %2 km/h (gear %3, %4 rpm) | S1203 Rebel %5 | vanilla S1203 %6 | S105 rally %7", tr.ToString(4, 0), vN.ToString(5, 1), sim.GetGear(), sim.EngineGetRPM().ToString(4, 0), vS.ToString(5, 1), vV.ToString(5, 1), vR.ToString(5, 1)));
			}
		}
		if (m_fTime >= 46 && Once("shot_race"))
			Shot("racing");
		if (m_fTime >= 50.5 && Once("drive_check"))
		{
			Log(string.Format("top speed (12 s): No-Tail %1 km/h, S1203 Rebel %2, vanilla S1203 %3, S105 rally %4", m_fTopNoTail.ToString(5, 1), m_fTopS1203.ToString(5, 1), m_fTopVanilla.ToString(5, 1), m_fTopRally.ToString(5, 1)));
			Log(string.Format("0-80 km/h: No-Tail %1 s, S1203 Rebel %2 s, vanilla S1203 %3 s, S105 rally %4 s (-1 = not reached)", m_fT80NoTail.ToString(4, 1), m_fT80S1203.ToString(4, 1), m_fT80Vanilla.ToString(4, 1), m_fT80Rally.ToString(4, 1)));
			Check(m_fTopNoTail > m_fTopVanilla + 15 && m_fTopS1203 > m_fTopVanilla + 15, "No-Tail and S1203 Rebel clearly faster than the vanilla S1203");
			Check(m_fT80NoTail > 0 && m_fT80S1203 > 0, "No-Tail and S1203 Rebel reach 80 km/h");
			Check(Math.AbsFloat(m_fTopNoTail - m_fTopS1203) < 0.15 * m_fTopS1203, "No-Tail and S1203 Rebel perform alike (same drivetrain, within 15 %)");
		}
		if (m_fTime >= 51.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Compass angle candidates on the S1203 dash: the housing back (local z +0.035) stays on one panel point; face-up
	//! tilt u (deg, +Z into the panel tilted down) and yaw y (deg, +Z towards +X = face towards the driver).
	protected void TickCompassAngles()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		ChimeraCharacter drv = ChimeraCharacter.Cast(m_aCrew[0]);
		if (m_fTime >= 3 && Once("cmp_possess"))
			Possess(drv);

		IEntity compass = SlotEnt(m_Vehicle, "BVM_Compass");
		if (!compass)
			return;

		// candidates: face-up tilt u, yaw y towards the driver; "none" = compass moved away (bare panel)
		array<float> tilts = {-1, 50, 55, 60, 65, 70};
		array<float> yaws = {0, 0, 0, 0, 0, 0};
		array<string> tags = {"none", "t50", "t55", "t60", "t65", "t70"};
		// user 2026-10-14: the panel is almost horizontal -> the compass lies on it; shelf top measured straight down
		if (m_fTime >= 3.5 && Once("cmp_shelf"))
		{
			for (float sz = 1.58; sz <= 1.90; sz += 0.02)
			{
				float sf = TraceLocal(string.Format("SHELF z=%1", sz.ToString(5, 2)), Vector(-0.327, 1.35, sz), Vector(-0.327, 0.85, sz), compass);
				if (sf < 1 && Math.AbsFloat(sz - 1.70) < 0.011)
					m_vCompassPanel = Vector(-0.327, 1.35 - sf * 0.5 + 0.002, sz);
			}
			Log(string.Format("compass panel point %1", m_vCompassPanel));
		}
		vector panel = m_vCompassPanel;
		array<vector> eyes = {Vector(-0.457, 1.649, 1.071), Vector(-0.12, panel[1] + 0.02, panel[2] - 0.02), Vector(-0.10, 1.25, 1.45), Vector(-0.33, 1.34, 1.60)};
		array<vector> looks = {panel, Vector(-0.45, panel[1] + 0.02, panel[2] + 0.02), panel, panel};
		array<string> views = {"eye", "profile", "side", "top"};
		foreach (int k, string tag : tags)
		{
			float t0 = 4 + k * 3.25;
			if (m_fTime >= t0 && Once("cmp_set_" + tag))
			{
				float u = tilts[k] * Math.DEG2RAD;
				float y = yaws[k] * Math.DEG2RAD;
				vector z = Vector(Math.Sin(y) * Math.Cos(u), -Math.Sin(u), Math.Cos(y) * Math.Cos(u));
				vector x = Vector(z[2], 0, -z[0]);	// up x z
				x.Normalize();
				vector yy = Vector(z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]);	// z x x
				vector m[4];
				m[0] = x;
				m[1] = yy;
				m[2] = z;
				m[3] = panel - z * 0.035;
				if (tilts[k] < 0)
					m[3] = Vector(0, -5, 0);
				compass.SetLocalTransform(m);
				Log(string.Format("COMPASS candidate %1: tilt %2 yaw %3 -> prefab Angles %4 %5 0, Offset %6", tag, tilts[k], yaws[k], -tilts[k], yaws[k], m[3]));
			}
			foreach (int vi, string vn : views)
			{
				float tv = t0 + 0.25 + vi * 0.75;
				if (m_fTime >= tv && m_fTime < tv + 0.75)
					ScriptCam(eyes[vi], looks[vi]);
				if (m_fTime >= tv + 0.5 && Once("cmp_" + tag + "_" + vn))
				{
					ScriptCam(eyes[vi], looks[vi]);
					Shot("cmp_" + tag + "_" + vn);
				}
			}
		}

		if (m_fTime >= 4 + tags.Count() * 3.25 + 0.25 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	//! Roof seat review: roof profile at the centre line, seated crew (roof passenger hips/feet), outside shots, the front
	//! gun at both swing limits next to the dangling legs, driver and roof passenger first person.
	protected void TickRoofShots()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		if (m_fTime >= 0.5 && m_fTime <= 8.0)
		{
			SCR_MenuEditorComponent menu = SCR_MenuEditorComponent.Cast(SCR_MenuEditorComponent.GetInstance(SCR_MenuEditorComponent, true));
			if (menu && menu.IsVisible())
				menu.SetVisible(false, true);
		}

		IEntity roofPart = SlotEnt(m_Vehicle, "BVM_RoofSeat");
		if (m_fTime >= 0.75 && Once("roof_profile"))
		{
			Check(roofPart != null, "roof seat part attached");
			for (float rz = 0.9; rz <= 1.76; rz += 0.05)
				TraceLocal(string.Format("ROOFLINE z=%1", rz.ToString(5, 2)), Vector(0, 2.6, rz), Vector(0, 0.9, rz), roofPart);
		}

		BaseCompartmentSlot roofSeat = m_RoofSeat;
		// the roof get-in prompt for a player standing in front of the van: contexts, shown/performable, first person view
		if (m_fTime >= 1.0 && Once("roof_prompt_log") && roofPart)
		{
			// the roof contexts are on the van (its actions manager); the roof part's actions attach to them
			BaseActionsManagerComponent vam = BaseActionsManagerComponent.Cast(m_Vehicle.FindComponent(BaseActionsManagerComponent));
			if (vam)
			{
				array<UserActionContext> vcontexts = {};
				vam.GetContextList(vcontexts);
				foreach (UserActionContext vctx : vcontexts)
				{
					if (vctx.GetContextName().StartsWith("bvm_roof"))
						Log(string.Format("ROOF context '%1' (van) at %2 (vehicle space), radius %3, %4 actions", vctx.GetContextName(), m_Vehicle.CoordToLocal(vctx.GetOrigin()), vctx.GetRadius(), vctx.GetActionsCount()));
				}
			}
			BaseActionsManagerComponent am = BaseActionsManagerComponent.Cast(roofPart.FindComponent(BaseActionsManagerComponent));
			if (am)
			{
				array<BaseUserAction> actions = {};
				am.GetActionsList(actions);
				// a player looking at the prompt gets the door from the context (PickDoorIndexForPoint); the roof has one door
				foreach (BaseUserAction ga : actions)
				{
					SCR_CompartmentUserAction ca = SCR_CompartmentUserAction.Cast(ga);
					if (ca)
						ca.SetCompartmentDoorInfoIndex(0);
				}
				SCR_BaseCompartmentManagerComponent rmgr = SCR_BaseCompartmentManagerComponent.Cast(roofPart.FindComponent(SCR_BaseCompartmentManagerComponent));
				ChimeraCharacter tester = ChimeraCharacter.Cast(m_RoofCrew);
				if (rmgr && tester)
					Log(string.Format("ROOF door 0 usable from in front of the van: %1", tester.GetCompartmentAccessComponent().CanGetInVehicleViaDoor(roofPart, rmgr, 0)));
				foreach (BaseUserAction a : actions)
				{
					ScriptedUserAction sa = ScriptedUserAction.Cast(a);
					if (sa)
						Log(string.Format("ROOF action %1 '%2': shown %3, performable %4 (tester in front of the van)", a.Type().ToString(), a.GetActionName(), sa.CanBeShownScript(m_RoofCrew), sa.CanBePerformedScript(m_RoofCrew)));
				}
			}
		}
		if (m_fTime >= 1.25 && Once("roof_prompt_possess"))
			Possess(m_RoofCrew);
		// what the player's look-at (interaction handler) has picked: must be the roof get-in context
		if (m_fTime >= 3.25 && Once("roof_prompt_pick"))
		{
			InteractionHandlerComponent ih = InteractionHandlerComponent.Cast(GetGame().GetPlayerController().FindComponent(InteractionHandlerComponent));
			UserActionContext cur;
			if (ih)
				cur = ih.GetCurrentContext();
			string curName = "none";
			if (cur)
				curName = cur.GetContextName();
			Log(string.Format("ROOF look-at picks context '%1' (player at the bumper, looking ahead)", curName));
			Check(curName == "bvm_roof_door", "player at the bumper gets the roof get-in prompt (look-at picks bvm_roof_door)");
		}
		if (m_fTime >= 3.5 && Once("roof_prompt_shot"))
			Shot("roof_prompt_view");
		if (m_fTime >= 3.75 && Once("roof_getin") && roofPart)
		{
			ActionsManagerComponent am2 = ActionsManagerComponent.Cast(roofPart.FindComponent(ActionsManagerComponent));
			array<BaseUserAction> actions2 = {};
			if (am2)
				am2.GetActionsList(actions2);
			bool done;
			foreach (BaseUserAction a2 : actions2)
			{
				SCR_GetInUserAction gi = SCR_GetInUserAction.Cast(a2);
				if (gi && !done && gi.CanBePerformedScript(m_RoofCrew))
				{
					gi.PerformAction(roofPart, m_RoofCrew);
					done = true;
				}
			}
			Check(done, "roof get-in action can be performed by a player in front of the van");
		}
		if (m_fTime >= 5.5 && Once("roof_getin_check"))
		{
			Check(roofSeat && roofSeat.GetOccupant() == m_RoofCrew, "player got onto the roof seat through its get-in prompt");
			OpenEditor();
		}
		if (m_fTime >= 6 && Once("roof_seated"))
		{
			Check(roofSeat != null && roofSeat.GetOccupant() != null, "roof passenger seated");
			foreach (int i, BaseCompartmentSlot s : m_aSeats)
			{
				if (s == roofSeat || PilotCompartmentSlot.Cast(s) || TurretCompartmentSlot.Cast(s))
					LogCrewBones(s.GetOccupant(), m_aSeatNames[i]);
			}
		}

		array<vector> eyes = {Vector(3.2, 2.3, 4.6), Vector(3.4, 1.9, 1.4), Vector(0.3, 1.8, 5.2), Vector(-1.4, 2.4, 3.2)};
		array<vector> targets = {Vector(0, 1.8, 1.5), Vector(0, 1.75, 1.45), Vector(0, 1.7, 1.6), Vector(0, 1.75, 1.5)};
		array<string> names = {"45_front_right", "side_right", "front", "front_left_high"};
		foreach (int n, string nm : names)
		{
			float t0 = 7.0 + n * 1.25;
			if (m_fTime >= t0 && Once("roof_cam_" + nm))
				SetCam(eyes[n], targets[n]);
			if (m_fTime >= t0 + 1 && Once("roof_shot_" + nm))
				Shot("roof_" + nm);
		}

		// front gun swung to both limits next to the legs
		float tg = 7.0 + names.Count() * 1.25;
		TurretControllerComponent ftc = FrontTurretOf(m_Vehicle);
		array<float> gunYaw = {-45, 89};
		array<string> gunName = {"left_limit", "right_limit"};
		foreach (int g, string gn : gunName)
		{
			float tg0 = tg + g * 2;
			if (m_fTime >= tg0 && m_fTime < tg0 + 2 && ftc)
				ftc.SetAimingAngles(gunYaw[g] * Math.DEG2RAD, 0);
			if (m_fTime >= tg0 + 0.25 && Once("roof_gcam_" + gn))
				SetCam(Vector(0.2, 2.6, 4.0), Vector(0.1, 1.6, 1.7));
			if (m_fTime >= tg0 + 1.5 && Once("roof_gshot_" + gn))
			{
				Log(string.Format("ROOF front gun at %1: mount yaw %2", gn, MountYaw(ftc).ToString(6, 1)));
				Shot("roof_gun_" + gn);
			}
		}

		// driver, then roof passenger first person
		float tp = tg + gunName.Count() * 2 + 0.25;
		if (m_fTime >= tp && Once("roof_pov_driver"))
		{
			foreach (BaseCompartmentSlot ps : m_aSeats)
			{
				if (PilotCompartmentSlot.Cast(ps) && ps.GetOccupant())
					Possess(ps.GetOccupant());
			}
		}
		if (m_fTime >= tp + 2 && Once("roof_shot_pov_driver"))
			Shot("roof_pov_driver");
		if (m_fTime >= tp + 2.25 && Once("roof_pov_roof") && roofSeat)
			Possess(roofSeat.GetOccupant());
		if (m_fTime >= tp + 4.25 && Once("roof_shot_pov_roof"))
		{
			CameraBase cur = GetGame().GetCameraManager().CurrentCamera();
			if (cur)
				Log(string.Format("roof passenger camera at %1 (vehicle space)", m_Vehicle.CoordToLocal(cur.GetOrigin())));
			Shot("roof_pov_roof");
		}

		if (m_fTime >= tp + 4.75 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SlotEnt(IEntity owner, string slot)
	{
		if (!owner)
			return null;

		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots)
			return null;

		EntitySlotInfo info = slots.GetSlotByName(slot);
		if (!info)
			return null;

		return info.GetAttachedEntity();
	}

	//------------------------------------------------------------------------------------------------
	//! Hips, head and feet of a character in vehicle space (bones checked by name).
	protected void LogCrewBones(IEntity ch, string tag)
	{
		if (!ch || !ch.GetAnimation())
			return;

		Animation anim = ch.GetAnimation();
		array<string> names = {};
		anim.GetBoneNames(names);
		array<string> bones = {"Hips", "Head", "LeftFoot", "RightFoot", "LeftToeBase", "RightToeBase"};
		string line = "";
		foreach (string b : bones)
		{
			if (!names.Contains(b))
				continue;

			vector m[4];
			anim.GetBoneMatrix(anim.GetBoneIndex(b), m);
			line += string.Format(" %1 %2", b, m_Vehicle.CoordToLocal(ch.CoordToParent(m[3])));
		}
		Log(string.Format("CREW %1 root %2:%3", tag, m_Vehicle.CoordToLocal(ch.GetOrigin()), line));
	}

	//------------------------------------------------------------------------------------------------
	//! Compass check: card built and turned to the shown heading, shown heading = vehicle heading.
	protected void CheckCompass(IEntity veh, string tag)
	{
		IEntity compass = SlotEnt(veh, "BVM_Compass");
		BVM_CompassComponent cc;
		if (compass)
			cc = BVM_CompassComponent.Cast(compass.FindComponent(BVM_CompassComponent));
		Check(cc != null, tag + ": dash compass present");
		if (!cc)
			return;

		vector fwd = veh.VectorToParent(vector.Forward);
		float heading = Math.Repeat(Math.Atan2(fwd[0], fwd[2]) * Math.RAD2DEG, 360);
		float shown = cc.GetShownHeading();
		IEntity card = cc.GetCard();
		float cardAngle = -1;
		if (card)
		{
			vector cm[4];
			card.GetLocalTransform(cm);
			cardAngle = Math.Repeat(Math.Atan2(cm[0][1], cm[0][0]) * Math.RAD2DEG, 360);
		}
		Log(string.Format("COMPASS %1 at %2 (vehicle space), vehicle heading %3, shown %4, card turned %5 deg", tag, veh.CoordToLocal(compass.GetOrigin()), heading.ToString(5, 1), shown.ToString(5, 1), cardAngle.ToString(5, 1)));
		float diff = Math.AbsFloat(Math.Repeat(shown - heading + 180, 360) - 180);
		Check(diff < 1, tag + ": compass shows the vehicle heading");
		Check(card != null && Math.AbsFloat(Math.Repeat(cardAngle - shown + 180, 360) - 180) < 1, tag + ": compass card turned to the heading");
	}

	//------------------------------------------------------------------------------------------------
	//! Gaps behind the crates, the front wall (for the bench) and the dash panel (for the compass), before boarding.
	protected void MeasureRear()
	{
		// crates: from inside each crate backwards (the crate itself excluded) -> rear panel inner face
		array<string> crates = {"BVM_Crate1", "BVM_Crate2"};
		array<float> crateYs = {0.58, 0.72, 0.85, 0.89, 1.02, 1.18};
		foreach (int ci, string cs : crates)
		{
			IEntity crate = SlotEnt(m_Vehicle, cs);
			if (!crate)
				continue;

			vector cmin, cmax;
			crate.GetWorldBounds(cmin, cmax);
			Log(string.Format("CRATE %1 at %2, world bounds -> vehicle %3 .. %4", cs, m_Vehicle.CoordToLocal(crate.GetOrigin()), m_Vehicle.CoordToLocal(cmin), m_Vehicle.CoordToLocal(cmax)));
			vector c = m_Vehicle.CoordToLocal(crate.GetOrigin());
			for (int k = 0; k < 3; k++)
			{
				float y = crateYs[ci * 3 + k];
				for (float x = -0.3; x <= 0.31; x += 0.3)
					TraceLocal(string.Format("REARGAP %1 x=%2 y=%3", cs, x.ToString(4, 1), y), Vector(x, y, c[2]), Vector(x, y, -2.8), crate);
			}
		}

		// front wall behind the front seats, from the cargo area forwards (bench excluded)
		IEntity bench = SlotEnt(m_Vehicle, "BVM_Bench");
		for (float wx = -0.5; wx <= 0.51; wx += 0.25)
		{
			for (float wy = 0.65; wy <= 1.46; wy += 0.15)
				TraceLocal(string.Format("FRONTWALL x=%1 y=%2", wx.ToString(5, 2), wy.ToString(4, 2)), Vector(wx, wy, -0.4), Vector(wx, wy, 1.8), bench);
		}

		// lower dash panel right of the steering column (compass excluded); from in front of and behind the wheel rim
		IEntity compass = SlotEnt(m_Vehicle, "BVM_Compass");
		array<float> starts = {1.30, 1.56};
		foreach (float z0 : starts)
		{
			for (float dx = -0.42; dx <= -0.21; dx += 0.04)
			{
				for (float dy = 1.00; dy <= 1.17; dy += 0.04)
					TraceLocal(string.Format("DASH z0=%1 x=%2 y=%3", z0, dx.ToString(5, 2), dy.ToString(4, 2)), Vector(dx, dy, z0), Vector(dx, dy, 2.2), compass);
			}
		}
		if (compass)
			Log(string.Format("compass housing at %1 (vehicle space)", m_Vehicle.CoordToLocal(compass.GetOrigin())));
		if (bench)
		{
			vector bmin, bmax;
			bench.GetWorldBounds(bmin, bmax);
			Log(string.Format("BENCH at %1, world bounds -> vehicle %2 .. %3", m_Vehicle.CoordToLocal(bench.GetOrigin()), m_Vehicle.CoordToLocal(bmin), m_Vehicle.CoordToLocal(bmax)));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Review of the No-Tail rear rework, the rear bench and the dash compass (short run, screenshots for the user).
	protected void TickRearShots()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		// GM interface off (also its hover info card); the editor UI exists only a moment after the start
		if (m_fTime >= 0.5 && m_fTime <= 6.5)
		{
			SCR_MenuEditorComponent menu = SCR_MenuEditorComponent.Cast(SCR_MenuEditorComponent.GetInstance(SCR_MenuEditorComponent, true));
			if (menu && menu.IsVisible())
				menu.SetVisible(false, true);
		}

		if (m_fTime >= 0.75 && Once("rs_measure"))
		{
			MeasureRear();
			MeasureCargo();
		}

		if (m_fTime >= 6 && Once("rs_seated"))
		{
			foreach (int i, BaseCompartmentSlot s : m_aSeats)
			{
				Check(s.GetOccupant() != null, "crew in " + m_aSeatNames[i]);
				LogCrewBones(s.GetOccupant(), m_aSeatNames[i]);
				if (s.GetOccupant())
				{
					vector f = m_Vehicle.VectorToLocal(s.GetOccupant().VectorToParent(vector.Forward));
					Log(string.Format("CREW %1 faces %2 (vehicle space; -z = rearwards)", m_aSeatNames[i], f));
				}
			}
			CheckCompass(m_Vehicle, "No-Tail");
			CheckCompass(m_RefS1203, "S1203 Rebel");
		}

		array<vector> eyes = {Vector(0.45, 1.75, -3.6), Vector(0.55, 1.6, -2.85), Vector(2.0, 1.6, -0.1), Vector(-2.4, 1.6, -0.9), Vector(-0.55, 1.55, -1.45), Vector(0.62, 1.5, -1.6)};
		array<vector> targets = {Vector(0, 1.15, -1.5), Vector(0, 1.15, -1.6), Vector(0.0, 0.95, 0.35), Vector(0, 0.95, -0.9), Vector(0.1, 0.95, 0.4), Vector(0, 0.75, -0.95)};
		array<string> names = {"rear", "rear_close", "door_bench", "left_gunner", "inside_bench", "inside_gunner_feet"};
		foreach (int n, string nm : names)
		{
			float t0 = 6.5 + n * 1.25;
			if (m_fTime >= t0 && Once("rs_cam_" + nm))
				SetCam(eyes[n], targets[n]);
			if (m_fTime >= t0 + 1 && Once("rs_shot_" + nm))
				Shot("rs_" + nm);
		}

		// rear gunner first person + ADS
		float tp = 6.5 + names.Count() * 1.25 + 0.25;
		if (m_fTime >= tp && Once("rs_pov_rear") && RearSeat())
			Possess(RearSeat().GetOccupant());
		if (m_fTime >= tp + 2 && Once("rs_shot_pov_rear"))
		{
			CameraBase cur = GetGame().GetCameraManager().CurrentCamera();
			if (cur)
				Log(string.Format("rear gunner camera at %1 (vehicle space)", m_Vehicle.CoordToLocal(cur.GetOrigin())));
			Shot("rs_pov_rear_gunner");
		}
		if (m_fTime >= tp + 2.25 && m_fTime < tp + 3.75 && RearTurret())
		{
			RearTurret().SetWeaponADSInput(true);
			RearTurret().SetWeaponADS(true);
		}
		if (m_fTime >= tp + 3.75 && Once("rs_shot_ads_rear"))
			Shot("rs_ads_rear_gunner");
		if (m_fTime >= tp + 4 && Once("rs_ads_off") && RearTurret())
		{
			RearTurret().SetWeaponADSInput(false);
			RearTurret().SetWeaponADS(false);
		}

		// driver first person (compass), then a close-up from the driver's eye
		if (m_fTime >= tp + 4.25 && Once("rs_pov_driver"))
		{
			foreach (BaseCompartmentSlot ps : m_aSeats)
			{
				if (PilotCompartmentSlot.Cast(ps) && ps.GetOccupant())
					Possess(ps.GetOccupant());
			}
		}
		if (m_fTime >= tp + 6.25 && Once("rs_shot_pov_driver"))
		{
			CameraBase cur2 = GetGame().GetCameraManager().CurrentCamera();
			if (cur2)
			{
				m_vDriverEye = m_Vehicle.CoordToLocal(cur2.GetOrigin());
				Log(string.Format("driver camera at %1 (vehicle space)", m_vDriverEye));
			}
			Shot("rs_pov_driver");
		}
		IEntity compass = SlotEnt(m_Vehicle, "BVM_Compass");
		if (m_fTime >= tp + 6.5 && m_fTime < tp + 7.25 && compass && m_vDriverEye != vector.Zero)
		{
			vector c = m_Vehicle.CoordToLocal(compass.GetOrigin());
			ScriptCam(m_vDriverEye + (c - m_vDriverEye) * 0.55, c);
		}
		if (m_fTime >= tp + 7.25 && Once("rs_shot_compass"))
			Shot("rs_compass_close");

		// -bvmtestkeep (manual look / user screenshots): end in the rear gunner's seat, game stays open
		if (m_fTime >= tp + 7.5 && Once("rs_keep_rear") && System.IsCLIParam("bvmtestkeep") && RearSeat())
			Possess(RearSeat().GetOccupant());
		if (m_fTime >= tp + 7.75 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GunnerOccupant()
	{
		foreach (BaseCompartmentSlot s : m_aSeats)
		{
			if (TurretCompartmentSlot.Cast(s))
				return s.GetOccupant();
		}

		return null;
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
	//! Back to the Game Master view after Possess() closed it (camera shots need the editor camera).
	protected void OpenEditor()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (!pc || !core)
			return;

		SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
		if (editor && !editor.IsOpened())
			editor.Open();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetCam(vector eyeLocal, vector targetLocal)
	{
		ParkCursor();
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
	//! Logs the entity, its transform relative to its parent and all its bones (model space), then recurses
	//! into child entities (turrets, weapons, wheels, slot parts).
	protected void DumpEntity(IEntity e, int depth)
	{
		string name = "?";
		if (e.GetPrefabData())
			name = e.GetPrefabData().GetPrefabName();

		vector lt[4];
		e.GetLocalTransform(lt);
		vector bmin, bmax;
		e.GetBounds(bmin, bmax);
		Log(string.Format("ENT d=%1 %2 local pos %3 fwd %4 angles %5 bounds %6 %7", depth, name, lt[3], lt[2], e.GetLocalAngles(), bmin, bmax));
		if (depth > 0)
			return;

		Animation anim = e.GetAnimation();
		if (anim)
		{
			array<string> bones = {};
			anim.GetBoneNames(bones);
			foreach (string b : bones)
			{
				vector m[4];
				anim.GetBoneMatrix(anim.GetBoneIndex(b), m);
				Log(string.Format("BONE %1 pos %2 fwd %3 up %4", b, m[3], m[2], m[1]));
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
		if (!System.IsCLIParam("bvmtestkeep"))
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
		if (System.IsCLIParam("bvmtest") && !System.IsConsoleApp())
			BVM_AutoTest.Start();
	}
}
