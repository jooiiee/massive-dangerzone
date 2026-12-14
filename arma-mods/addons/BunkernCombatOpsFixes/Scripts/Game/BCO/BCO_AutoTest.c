//! Automated in-game test of the Bunkern Combat-Ops scenarios (development aid). Stays in published builds (user
//! decision 2026-10-12): it only starts with the -bcotest launch option and never on a dedicated server.
//! Start the game with the scenario's mission header as -world and -bcotest[=mode]:
//!   (none)    factions (4 loaded, only US playable, vehicle catalogs), faction aliases, player spawn points,
//!             arsenals next to the spawn points (number of items offered), spawn the player through the
//!             respawn system, check the player is US, screenshots at the spawn
//!   hideouts  Everon: for every added arsenal slot (BCO_Arsenal_*) show the crate as seen from the hideout's
//!             spawn point (crates of not-yet-unlocked hideouts are spawned for the picture)
//! Logs "[BCO]" lines with PASS/FAIL, ends with "TEST COMPLETE ... failures=N" and closes the game unless
//! -bcotestkeep is given. Screenshots: <profile>\profile\BCO_<n>_<tag>.bmp.
class BCO_AutoTest
{
	static const ResourceName OBSERVER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const ResourceName CRATE = "{4B18F6E9CCC8AEAC}Prefabs/BCO/BCO_ArsenalCrate_US.et";
	static const int FULL_ARSENAL_MIN_ITEMS = 100;

	protected static ref BCO_AutoTest s_Instance;

	protected string m_sMode;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};
	protected ref array<IEntity> m_aQuery = {};
	protected ref array<IEntity> m_aSlots = {};
	protected ref array<IEntity> m_aTemp = {};
	protected int m_iSlot = -1;
	protected float m_fNextSlot;
	protected SCR_SpawnPoint m_SpawnPoint;
	protected SCR_SpawnPoint m_AnySpawnPoint;	//!< first spawn point of any faction (comparison runs on vanilla scenarios)
	protected CameraBase m_Cam;
	protected ref array<ref Shape> m_aMarkers = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		string mode;
		System.GetCLIParam("bcotest", mode);
		s_Instance = new BCO_AutoTest();
		s_Instance.m_sMode = mode;
		Print("[BCO] scheduled, mode=" + mode);
		// give the scenario framework time to spawn the start areas and spawn points
		GetGame().GetCallqueue().CallLater(s_Instance.Tick, 500, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[BCO] t=%1 %2", m_fTime.ToString(5, 1), msg);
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
		string path = string.Format("$profile:BCO_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fTime += 0.5;

		if (m_fTime >= 20 && Once("checks"))
		{
			CheckScenario();
			CheckSpawnPointsAndArsenals();
			// spawn first in every mode: until then the deploy menu covers the screen
			SpawnPlayer();
		}

		if (m_sMode == "hideouts" && m_fTime >= 35 && Once("tour"))
			CollectArsenalSlots();

		if (m_sMode == "hideouts")
		{
			TickHideouts();
			return;
		}

		if (m_fTime >= 35 && Once("player"))
			CheckPlayer();

		if (m_fTime >= 38 && Once("shot_spawn"))
			Shot("spawn_view");

		if (m_fTime >= 39 && Once("observer"))
			LookAtNearestArsenal();

		if (m_fTime >= 43 && Once("shot_arsenal"))
			Shot("arsenal_at_spawn");

		if (m_fTime >= 45 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckScenario()
	{
		SCR_MissionHeader header = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());
		Check(header != null, "mission header loaded");
		if (header)
			Log("mission: " + header.m_sName);

		FactionManager fm = GetGame().GetFactionManager();
		array<Faction> factions = {};
		fm.GetFactionsList(factions);
		array<string> keys = {};
		string playable;
		foreach (Faction f : factions)
		{
			string key = f.GetFactionKey();
			keys.Insert(key);
			SCR_Faction sf = SCR_Faction.Cast(f);
			if (sf && sf.IsPlayable())
				playable += key + " ";

			int vehicles;
			int items;
			if (sf)
			{
				array<SCR_EntityCatalogEntry> entries = {};
				SCR_EntityCatalog cat = sf.GetFactionEntityCatalogOfType(EEntityCatalogType.VEHICLE, false);
				if (cat)
					vehicles = cat.GetEntityList(entries);
				cat = sf.GetFactionEntityCatalogOfType(EEntityCatalogType.ITEM, false);
				if (cat)
					items = cat.GetEntityList(entries);
			}

			Log(string.Format("faction %1: vehicles in GM catalog %2, items in arsenal catalog %3", key, vehicles, items));
			Check(vehicles > 0, "faction " + key + " has Game Master vehicles");
		}

		Check(keys.Contains("US") && keys.Contains("USSR") && keys.Contains("FIA") && keys.Contains("CIV"), "all four factions loaded (" + keys.Count() + ")");
		Check(playable.Trim() == "US", "only US is playable (playable: " + playable + ")");

		SCR_FactionAliasComponent alias = SCR_FactionAliasComponent.Cast(fm.FindComponent(SCR_FactionAliasComponent));
		Check(alias != null, "faction alias component present");
		if (alias)
		{
			Log(string.Format("aliases: PLAYERS->%1 OPFOR->%2 FIA->%3", alias.ResolveFactionAlias("PLAYERS"), alias.ResolveFactionAlias("OPFOR"), alias.ResolveFactionAlias("FIA")));
			Check(alias.ResolveFactionAlias("PLAYERS") == "US", "PLAYERS resolves to US");
			Check(alias.ResolveFactionAlias("OPFOR") == "USSR", "OPFOR (enemy AI) resolves to USSR");
		}

		// start time within 06:00-18:00 (the test runs ~20 s in); weather is random, only logged
		ChimeraWorld cw = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity tw = cw.GetTimeAndWeatherManager();
		if (tw)
		{
			int hh, mm, ss;
			tw.GetHoursMinutesSeconds(hh, mm, ss);
			string weather = "?";
			if (tw.GetCurrentWeatherState())
				weather = tw.GetCurrentWeatherState().GetStateName();
			Log(string.Format("time %1:%2, weather %3", hh, mm, weather));
			Check(hh >= 6 && (hh < 18 || (hh == 18 && mm < 5)), "start time within 06:00-18:00");
		}

		SCR_LoadoutManager lm = GetGame().GetLoadoutManager();
		for (int i = 0, n = lm.GetLoadoutCount(); i < n; i++)
		{
			SCR_FactionPlayerLoadout lo = SCR_FactionPlayerLoadout.Cast(lm.GetLoadoutByIndex(i));
			if (!lo)
				continue;
			Log(string.Format("loadout %1: %2 (%3) %4", i, lo.GetLoadoutName(), lo.m_sAffiliatedFaction, lo.GetLoadoutResource()));
			Check(lo.m_sAffiliatedFaction == "US", "loadout " + i + " is US");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddArsenal(IEntity e)
	{
		if (e.FindComponent(SCR_ArsenalComponent))
			m_aQuery.Insert(e);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Best arsenal within radius: logs each one, returns the largest number of offered items.
	protected int ArsenalsNear(vector pos, float radius, out IEntity best)
	{
		m_aQuery.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(pos, radius, AddArsenal, null, EQueryEntitiesFlags.ALL);
		int bestCount = -1;
		foreach (IEntity e : m_aQuery)
		{
			SCR_ArsenalComponent ars = SCR_ArsenalComponent.Cast(e.FindComponent(SCR_ArsenalComponent));
			array<ResourceName> prefabs = {};
			ars.GetAvailablePrefabs(prefabs);
			string faction = "?";
			if (ars.GetAssignedFaction())
				faction = ars.GetAssignedFaction().GetFactionKey();
			string prefab = "?";
			if (e.GetPrefabData())
				prefab = e.GetPrefabData().GetPrefabName();
			Log(string.Format("  arsenal %1 (%2) %3 m away: %4 items", prefab, faction, vector.Distance(pos, e.GetOrigin()).ToString(4, 1), prefabs.Count()));
			if (prefabs.Count() > bestCount)
			{
				bestCount = prefabs.Count();
				best = e;
			}
		}
		return bestCount;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckSpawnPointsAndArsenals()
	{
		array<SCR_SpawnPoint> points = SCR_SpawnPoint.GetSpawnPoints();
		int us;
		foreach (SCR_SpawnPoint sp : points)
		{
			string key = sp.GetFactionKey();
			Log(string.Format("spawn point %1 faction %2 at %3", sp.GetPrefabData().GetPrefabName(), key, sp.GetOrigin()));
			if (!m_AnySpawnPoint)
				m_AnySpawnPoint = sp;
			if (key != "US")
				continue;

			us++;
			if (!m_SpawnPoint)
				m_SpawnPoint = sp;
			IEntity best;
			int items = ArsenalsNear(sp.GetOrigin(), 40, best);
			Check(items >= FULL_ARSENAL_MIN_ITEMS, string.Format("full US arsenal within 40 m of spawn point at %1 (%2 items)", sp.GetOrigin(), items));
		}

		Check(us > 0, "at least one US spawn point at start (" + us + " of " + points.Count() + ")");
		Check(us == points.Count(), "all spawn points are US");
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnPlayer()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		SCR_RespawnComponent rc = SCR_RespawnComponent.Cast(pc.GetRespawnComponent());
		SCR_BasePlayerLoadout lo = GetGame().GetLoadoutManager().GetLoadoutByIndex(0);
		if (!m_SpawnPoint && m_AnySpawnPoint)
		{
			Log("no US spawn point - using " + m_AnySpawnPoint.GetFactionKey() + " spawn point (comparison run)");
			m_SpawnPoint = m_AnySpawnPoint;
		}
		if (!rc || !lo || !m_SpawnPoint)
		{
			Check(false, "can request a spawn (respawn component, loadout, US spawn point)");
			return;
		}

		// like the deploy menu: pick the loadout first (spawn checks read it, e.g. supply cost), then spawn
		SCR_PlayerLoadoutComponent plc = SCR_PlayerLoadoutComponent.Cast(pc.FindComponent(SCR_PlayerLoadoutComponent));
		if (plc)
			plc.RequestLoadout(lo);
		GetGame().GetCallqueue().CallLater(RequestSpawnNow, 2000);
	}

	//------------------------------------------------------------------------------------------------
	protected void RequestSpawnNow()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		SCR_RespawnComponent rc = SCR_RespawnComponent.Cast(pc.GetRespawnComponent());
		SCR_BasePlayerLoadout lo = GetGame().GetLoadoutManager().GetLoadoutByIndex(0);
		bool ok = rc.RequestSpawn(new SCR_SpawnPointSpawnData(lo.GetLoadoutResource(), m_SpawnPoint.GetRplId()));
		Check(ok, "spawn request sent with loadout " + lo.GetLoadoutResource());
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPlayer()
	{
		PlayerController pc = GetGame().GetPlayerController();
		SCR_PlayerFactionAffiliationComponent pfa = SCR_PlayerFactionAffiliationComponent.Cast(pc.FindComponent(SCR_PlayerFactionAffiliationComponent));
		string key = "none";
		if (pfa && pfa.GetAffiliatedFaction())
			key = pfa.GetAffiliatedFaction().GetFactionKey();
		Check(key == "US", "player faction is US (" + key + ")");

		IEntity ch = pc.GetControlledEntity();
		Check(ch != null, "player spawned");
		if (!ch)
			return;

		FactionAffiliationComponent fac = FactionAffiliationComponent.Cast(ch.FindComponent(FactionAffiliationComponent));
		string chKey = "none";
		if (fac && fac.GetAffiliatedFaction())
			chKey = fac.GetAffiliatedFaction().GetFactionKey();
		Check(chKey == "US", "spawned character is US (" + chKey + ") at " + ch.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	//! Second character 3 m from the nearest arsenal, facing it; the player takes it over for the picture.
	protected void LookAtNearestArsenal()
	{
		IEntity ch = GetGame().GetPlayerController().GetControlledEntity();
		if (!ch && !m_SpawnPoint)
		{
			Log("no player and no spawn point - skipping the arsenal picture");
			return;
		}
		vector from;
		if (ch)
			from = ch.GetOrigin();
		else
			from = m_SpawnPoint.GetOrigin();
		IEntity best;
		ArsenalsNear(from, 40, best);
		if (!best)
		{
			Log("no arsenal near the player to look at");
			return;
		}
		Observe(from, best.GetOrigin(), 3.5);
	}

	//------------------------------------------------------------------------------------------------
	protected void Observe(vector from, vector target, float dist)
	{
		vector dir = target - from;
		dir[1] = 0;
		if (dir.LengthSq() < 0.01)
			dir = vector.Forward;
		dir.Normalize();
		vector eye = target - dir * dist;
		eye[1] = Math.Max(eye[1], target[1]);

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(dir, vector.Up, params.Transform);
		params.Transform[3] = eye;
		IEntity obs = GetGame().SpawnEntityPrefab(Resource.Load(OBSERVER), GetGame().GetWorld(), params);
		m_aTemp.Insert(obs);
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && obs)
			pc.SetPossessedEntity(obs);
	}

	//------------------------------------------------------------------------------------------------
	//! Script camera (created once) from eye looking at target.
	protected void FreeCam(vector eye, vector target)
	{
		vector dir = target - eye;
		dir.Normalize();
		vector m[4];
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
	protected void CollectArsenalSlots()
	{
		m_aSlots.Clear();
		BaseWorld world = GetGame().GetWorld();
		// slot names from BCO_EditWorldsPlugin: BCO_Arsenal_<spawn slot name>
		array<string> names = {"Slot913", "spawm_mta_co", "spawn_morton_co2", "HO5_Spawn4", "HO5_Spawn5", "HO5_Spawn6",
			"HO5_Spawn7", "HO5_Spawn8", "HO_4_Spawn", "HO5_Spawn2", "HO6_Spawn", "HO7_Spawn", "HO_8_Spawn", "HO5_Spawn3",
			"spawn2", "spawn", "jzd_spawn", "spawn3", "laruns_ho_spawn", "HO_4_Spawn3", "HO_4_Spawn2", "HO7_Spawn2",
			"HO5_Spawn9", "provins_spawn", "swood_spawn"};
		foreach (string n : names)
		{
			IEntity slot = world.FindEntityByName("BCO_Arsenal_" + n);
			if (slot)
				m_aSlots.Insert(slot);
			else
				Log("slot BCO_Arsenal_" + n + " not found in game world");
		}
		Check(m_aSlots.Count() == names.Count(), string.Format("arsenal slots in the game world: %1 of %2", m_aSlots.Count(), names.Count()));
		m_iSlot = 0;
		if (System.IsCLIParam("bcostart"))
		{
			string first;
			System.GetCLIParam("bcostart", first);
			m_iSlot = first.ToInt();
		}
		m_fNextSlot = m_fTime + 2;
	}

	//------------------------------------------------------------------------------------------------
	//! Per slot: crate (spawned unless the hideout is active), observer at the hideout's spawn point looking at it,
	//! screenshot after the scene streamed in.
	protected void TickHideouts()
	{
		if (m_iSlot < 0 || m_fTime < m_fNextSlot)
			return;

		if (m_iSlot >= m_aSlots.Count())
		{
			if (Once("end"))
				EndTest();
			return;
		}

		IEntity slot = m_aSlots[m_iSlot];
		string tag = slot.GetName();
		if (Once("setup_" + tag))
		{
			vector m[4];
			slot.GetWorldTransform(m);
			IEntity best;
			int items = ArsenalsNear(m[3], 1.0, best);
			if (!best)
			{
				EntitySpawnParams params = new EntitySpawnParams();
				params.TransformMode = ETransformMode.WORLD;
				for (int i = 0; i < 4; i++)
					params.Transform[i] = m[i];
				m_aTemp.Insert(GetGame().SpawnEntityPrefab(Resource.Load(CRATE), GetGame().GetWorld(), params));
				Log(tag + ": hideout not active, crate spawned for the picture at " + m[3]);
			}
			else
			{
				Log(tag + ": crate already spawned by the slot (" + items + " items)");
			}
			// free camera at eye height above the hideout's spawn point (the slot's parent layer holds the spawn
			// point slot named like ours without the prefix), looking down at the crate; green marker = spawn point
			vector spawnPos = m[3] - m[0] * 1.5;
			IEntity spawnSlot = GetGame().GetWorld().FindEntityByName(tag.Substring(12, tag.Length() - 12));
			if (spawnSlot)
				spawnPos = spawnSlot.GetOrigin();
			m_aMarkers.Clear();
			m_aMarkers.Insert(Shape.CreateSphere(0xFF20FF20, ShapeFlags.VISIBLE | ShapeFlags.NOOUTLINE, spawnPos + vector.Up * 0.1, 0.12));
			vector toCrate = m[3] - spawnPos;
			toCrate[1] = 0;
			toCrate.Normalize();
			FreeCam(spawnPos - toCrate * 0.8 + vector.Up * 1.7, m[3] + vector.Up * 0.2);
			m_fNextSlot = m_fTime + 4;
			return;
		}

		Shot("hideout_" + tag);
		m_iSlot++;
		m_fNextSlot = m_fTime + 0.5;
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		Log(string.Format("TEST COMPLETE mode=%1 failures=%2", m_sMode, m_iFails));
		if (!System.IsCLIParam("bcotestkeep"))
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
		if (System.IsCLIParam("bcotest") && !System.IsConsoleApp())
			BCO_AutoTest.Start();
	}
}
