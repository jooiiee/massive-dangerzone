//! GM spawn-icon / showcase photos of vehicles in the real game (development aid, REMOVE FROM RELEASE BUILDS).
//! Proven in Bunkern Modded WZ Vehicles (BVM_AutoTest photo mode, 2026-10-12); see SKILL.md "GM icon photos".
//! Template: replace PFX with the mod's class prefix and pfxphoto with its CLI flag, fill in CARS / NAMES /
//! TARGET_Y, save as Scripts/Game/PFX/PFX_IconPhoto.c (UTF-8 without BOM). Run on Everon:
//!   game_test.ps1 -Mod <ModId> -Flag pfxphoto -Mode preview -World "{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent"
//!   game_test.ps1 -Mod <ModId> -Flag pfxphoto -Extra "-pfxphotospot=2" -World "{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent"
//! Modes: (none)  = every car in CARS at the approved fixed spot (USE_FIXED_SPOT, see SKILL.md 5b), or with
//!                  USE_FIXED_SPOT false at scouted villa spot -pfxphotospot=N (1 = best);
//!        preview = PREVIEW_CAR at the 3 best scouted villa road spots (one shot each) to choose a new location.
//! Each car alone on an asphalt road with a villa behind it, clear weather at 12:00, GM interface hidden, camera
//! 45 deg front-left at eye height (1.7 m above the ground under the camera), DIST metres, turned left by
//! YAW_FRAC of the half screen width (user framing). Screenshots: <profile>\profile\PFX_<n>_icon_<name>_<d>m.bmp,
//! then make_icons.py builds 16:9 + 1:1 (800x800) review/icon images.
class PFX_IconPhoto
{
	// ---- fill in ----
	protected ref array<ResourceName> CARS = {"{0000000000000000}Prefabs/Vehicles/CHANGE_ME.et"};
	protected ref array<string> NAMES = {"CHANGE_ME"};
	protected ref array<float> TARGET_Y = {0.8};	// aim height on the car (S105 0.7, S1203 van 0.9)
	static const int PREVIEW_CAR = 0;				// index in CARS used for the spot preview (the biggest car)
	// ---- user-approved settings (Rally Rebels, 2026-10-12) ----
	protected ref array<float> DIST = {4};		// metres; 6 m was too far, 3 m cuts cars off
	static const float YAW_FRAC = 0.125;			// turn left: the point 100 px left of centre (of 800) to the centre
	static const float EYE = 1.7;
	// the approved spot (Everon, villa behind the car, user pick 2026-10-12); set USE_FIXED_SPOT false to scout villas
	static const bool USE_FIXED_SPOT = true;
	static const vector FIXED_POS = "9642.49 18.3399 1607.88";
	static const vector FIXED_DIR = "0.642788 0 0.766044";	// heading 40 deg

	protected static ref PFX_IconPhoto s_Instance;

	protected string m_sMode;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};
	protected IEntity m_Vehicle;
	protected ref array<ResourceName> m_aJobCar = {};
	protected ref array<float> m_aJobY = {};
	protected ref array<int> m_aJobSpot = {};
	protected ref array<string> m_aJobName = {};
	protected int m_iJob = -1;
	protected float m_fJobT0;
	protected ref array<vector> m_aHouses = {};
	protected ref array<vector> m_aVillas = {};
	protected ref array<vector> m_aSpotPos = {};
	protected ref array<vector> m_aSpotDir = {};
	protected ref array<int> m_aSpotScore = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("pfxphoto", mode);
		s_Instance = new PFX_IconPhoto();
		s_Instance.m_sMode = mode;
		Print("[PFX] photo scheduled, mode=" + mode);
		GetGame().GetCallqueue().CallLater(s_Instance.Begin, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[PFX] t=%1 %2", m_fTime.ToString(5, 1), msg);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(bool ok, string what)
	{
		if (!ok)
			m_iFails++;

		if (ok)
			Log("PASS " + what);
		else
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
	protected void Begin()
	{
		if (USE_FIXED_SPOT && m_sMode != "preview")
		{
			m_aSpotPos.Insert(FIXED_POS);
			m_aSpotDir.Insert(FIXED_DIR);
			m_aSpotScore.Insert(100);
		}
		else
		{
			ScoutVillaRoads();
		}

		Check(!m_aSpotPos.IsEmpty(), "found a road spot with a villa in the background");
		if (m_sMode == "preview")
		{
			for (int i = 0; i < m_aSpotPos.Count() && i < 3; i++)
				AddJob(CARS[PREVIEW_CAR], TARGET_Y[PREVIEW_CAR], i, string.Format("preview_spot%1", i + 1));
		}
		else
		{
			string spotArg;
			int spot = 0;
			if (System.GetCLIParam("pfxphotospot", spotArg))
				spot = spotArg.ToInt() - 1;
			if (spot < 0 || spot >= m_aSpotPos.Count())
				spot = 0;

			foreach (int c, ResourceName car : CARS)
				AddJob(car, TARGET_Y[c], spot, NAMES[c]);
		}

		SCR_MenuEditorComponent menu = SCR_MenuEditorComponent.Cast(SCR_MenuEditorComponent.GetInstance(SCR_MenuEditorComponent, true));
		if (menu)
			menu.SetVisible(false, true);
		Check(menu != null, "GM interface hidden");
		SetClearNoon();
		GetGame().GetCallqueue().CallLater(StartTicks, 3000);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartTicks()
	{
		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddJob(ResourceName car, float targetY, int spot, string name)
	{
		m_aJobCar.Insert(car);
		m_aJobY.Insert(targetY);
		m_aJobSpot.Insert(spot);
		m_aJobName.Insert(name);
	}

	//------------------------------------------------------------------------------------------------
	//! Clear weather (forced, looping) at 12:00 with the clock stopped.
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
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fTime += 0.25;
		float jobTime = 1.5 + DIST.Count() * 1.5 + 0.5;
		if (m_iJob < 0 || m_fTime >= m_fJobT0 + jobTime)
		{
			if (m_Vehicle)
				SCR_EntityHelper.DeleteEntityAndChildren(m_Vehicle);

			m_iJob++;
			if (m_iJob >= m_aJobCar.Count() || m_aSpotPos.IsEmpty())
			{
				EndTest();
				return;
			}

			m_Vehicle = SpawnAtSpot(m_aJobCar[m_iJob], m_aJobSpot[m_iJob]);
			m_fJobT0 = m_fTime;
			return;
		}

		if (!m_Vehicle)
			return;

		foreach (int i, float d : DIST)
		{
			float t = m_fJobT0 + 1.5 + i * 1.5;
			string key = string.Format("%1_%2", m_iJob, i);
			if (m_fTime >= t && Once("cam" + key))
			{
				vector eye = m_Vehicle.CoordToParent(Vector(-d * 0.7071, 0, d * 0.7071));
				eye[1] = GroundY(eye) + EYE;
				SetCamWorldYaw(eye, m_Vehicle.CoordToParent(Vector(0, m_aJobY[m_iJob], 0)), YAW_FRAC);
			}
			if (m_fTime >= t + 1.0 && Once("shot" + key))
			{
				m_iShot++;
				string path = string.Format("$profile:PFX_%1_icon_%2_%3m", m_iShot, m_aJobName[m_iJob], d);
				ParkCursor();
				System.MakeScreenshot(path);
				Log("screenshot " + path);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! GM view: the pointer starts in the window centre and hovering a vehicle opens its info card over the
	//! subject. Park it at the right edge, half height (user rule 2026-10-12).
	protected void ParkCursor()
	{
		MouseDeviceHandler mouse = GetGame().GetInputManager().GetMouseDeviceHandler();
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!mouse || !workspace)
			return;

		float w, h;
		workspace.GetScreenSize(w, h);	// pixels, like vanilla SCR_MapCursorModule
		mouse.SetCursorPosition(2, h - 2);	// bottom-left corner: the GM hover traces the world even under toolbars (clean in close-ups)
	}

	//------------------------------------------------------------------------------------------------
	protected void SetCamWorldYaw(vector eye, vector target, float frac)
	{
		ParkCursor();
		SCR_ManualCamera cam = SCR_CameraEditorComponent.GetCameraInstance();
		if (!cam)
			return;

		float vfov = cam.GetVerticalFOV();
		float hfov = 2 * Math.Atan2(Math.Tan(vfov * 0.5 * Math.DEG2RAD) * 16 / 9, 1);
		float yaw = Math.Atan2(frac * Math.Tan(hfov * 0.5), 1);
		vector dir = target - eye;
		float dx = dir[0];
		float dz = dir[2];
		dir[0] = dx * Math.Cos(yaw) - dz * Math.Sin(yaw);
		dir[2] = dx * Math.Sin(yaw) + dz * Math.Cos(yaw);
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		cam.SetInputEnabled(false);
		cam.SetWorldTransform(m);
		cam.SetDirty(true);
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
	protected bool CollectBuilding(IEntity e)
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
	//! Houses behind the car in the photo; 0 if unusable (camera ground > 0.6 m above/below the car's, or the
	//! view to the car blocked) at any distance.
	protected int ViewScore(vector p, vector fwd, array<vector> near)
	{
		BaseWorld world = GetGame().GetWorld();
		vector right = Vector(fwd[2], 0, -fwd[0]);
		float carGround = GroundY(p);
		vector carCentre = Vector(p[0], carGround + 0.8, p[2]);
		foreach (float d : DIST)
		{
			vector cam = p - right * (d * 0.7071) + fwd * (d * 0.7071);
			float camGround = GroundY(cam);
			if (Math.AbsFloat(camGround - carGround) > 0.6)
				return 0;

			TraceParam tp = new TraceParam();
			tp.Start = Vector(cam[0], camGround + EYE, cam[2]);
			tp.End = carCentre;
			tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			if (world.TraceMove(tp, null) < 0.98)
				return 0;
		}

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
	//! Road spots (RoadEntity on a 4 m grid within 40 m of each villa), both driving directions, usable views
	//! only; score = 50 if the villa is in the background corridor + houses in the background. Sorted, best first.
	protected void ScoutVillaRoads()
	{
		BaseWorld world = GetGame().GetWorld();
		vector mins, maxs;
		world.GetBoundBox(mins, maxs);
		world.QueryEntitiesByAABB(mins, maxs, CollectBuilding);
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
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		Log(string.Format("TEST COMPLETE mode=photo%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("pfxphotokeep"))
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
		if (System.IsCLIParam("pfxphoto") && !System.IsConsoleApp())
			PFX_IconPhoto.Start();
	}
}
