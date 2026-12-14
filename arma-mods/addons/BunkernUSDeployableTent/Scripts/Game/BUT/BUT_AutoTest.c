//! Automated in-game test for the Bunkern US Deployable Tent. Runs only with -buttest (inactive otherwise).
//! Checks the US ITEM catalog entry (and that the AN/PRC-77 radio backpack is still there), the item list of a
//! spawned US arsenal box, then deploys the tent for a US group and checks the spawn point. Screenshots of the
//! deployed tent next to the vanilla FIA tent from a script camera, then destroys it (debris + item cleanup).
//! Logs "[BUT]" lines with PASS/FAIL, ends with "TEST COMPLETE failures=N". -buttestkeep leaves the game open.
class BUT_AutoTest
{
	static const ResourceName US_SOLDIER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const ResourceName TENT_ITEM = "{9AC45254C989EC1E}Prefabs/Items/Equipment/Tents/BUT_Tent_Deployable_US.et";
	static const ResourceName RADIO_US = "{9B6B61BB3FE3DFB0}Prefabs/Items/Equipment/Radios/Radio_ANPRC77.et";
	static const ResourceName ARSENAL_US = "{BE99D77D1155B127}Prefabs/Props/Military/Arsenal/ArsenalBoxes/US/ArsenalBox_US.et";
	static const ResourceName VANILLA_TENT = "{B16ECE2CE1C0E176}Prefabs/Systems/DeployableRadios/DeployableSpawnPointTent.et";
	static const string DEPLOYED_NAME = "BUT_DeployableSpawnPointTent_US";

	protected static ref BUT_AutoTest s_Instance;

	protected vector m_vBase;
	protected vector m_vSide;
	protected ref array<vector> m_aRunwayMarks = {};
	protected IEntity m_Soldier;
	protected IEntity m_TentItem;
	protected IEntity m_DisplayItem;
	protected IEntity m_Deployed;
	protected IEntity m_Found;
	protected SCR_RestrictedDeployableSpawnPointComponent m_TentComp;
	protected CameraBase m_ScriptCam;
	protected int m_iShot;
	protected int m_iFails;

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		s_Instance = new BUT_AutoTest();
		Print("[BUT] scheduled");
		GetGame().GetCallqueue().CallLater(s_Instance.Setup, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		Print("[BUT] " + msg);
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
	protected void Shot(string tag)
	{
		m_iShot++;
		string path = string.Format("$profile:BUT_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	protected vector Ground(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		// start only 2 m above the terrain: finds runway pieces and floors but never tree tops (a 30 m trace put the
		// first test's soldier on a tree crown, 10 m up - he fell and died)
		tp.Start = Vector(pos[0], ground + 2, pos[2]);
		tp.End = Vector(pos[0], ground - 1, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		float frac = world.TraceMove(tp, null);
		return Vector(pos[0], tp.Start[1] - frac * 3, pos[2]);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnAt(ResourceName prefab, vector pos, float yaw = 0)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), params.Transform);
		params.Transform[3] = pos;
		return GetGame().SpawnEntityPrefab(Resource.Load(prefab), GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	//! Clear weather at 12:00 with the clock stopped
	protected void SetClearNoon()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity tw;
		if (world)
			tw = world.GetTimeAndWeatherManager();
		if (!tw)
		{
			Log("no time and weather manager - shots keep the world's weather");
			return;
		}

		tw.SetIsDayAutoAdvanced(false);
		tw.SetTimeOfTheDay(12, true);
		tw.ForceWeatherTo(true, "Clear");
		tw.UpdateWeather(0.01);
	}

	//------------------------------------------------------------------------------------------------
	//! the GM editor reopens (and takes the camera) when the possessed soldier dies
	protected void CloseEditor()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (!pc || !core)
			return;

		SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
		if (editor && editor.IsOpened())
		{
			Log("GM editor was open - closing it for the shot");
			editor.Close();
		}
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
	//! Longest pair of runway marking decals (from the FAV test): start 60 m in, heading along the runway.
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
	protected void Setup()
	{
		SetClearNoon();

		// flat and open: on the Arland airfield runway, 25 m from its centre line (fixed fallback spot if none found)
		vector rwStart, rwDir;
		m_vSide = vector.Right;
		if (FindRunway(GetGame().GetWorld(), rwStart, rwDir))
		{
			m_vSide = Vector(rwDir[2], 0, -rwDir[0]);
			m_vBase = Ground(rwStart + rwDir * 200);
		}
		else
		{
			m_vBase = Ground(Vector(2581, 0, 2198));
		}

		Log(string.Format("test spot %1", m_vBase));
		m_Soldier = SpawnAt(US_SOLDIER, Ground(m_vBase - m_vSide * 14) + Vector(0, 0.2, 0));
		Check(m_Soldier != null, "soldier spawned");
		if (!m_Soldier)
		{
			EndTest();
			return;
		}

		// a packed tent 1.5 m in front of the soldier: camo close-up + the inventory's vicinity preview at the end
		m_DisplayItem = SpawnAt(TENT_ITEM, Ground(m_Soldier.GetOrigin() + Vector(0, 0, 1.5)) + Vector(0, 0.05, 0), 30);

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
		{
			pc.SetPossessedEntity(m_Soldier);
			SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
			if (core)
			{
				SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
				if (editor)
					editor.Close();
			}
		}

		GetGame().GetCallqueue().CallLater(CheckCatalog, 1000);
		GetGame().GetCallqueue().CallLater(CheckArsenal, 2000);
		GetGame().GetCallqueue().CallLater(DeployTent, 5000);
		GetGame().GetCallqueue().CallLater(CheckDeployed, 8000);
		GetGame().GetCallqueue().CallLater(PhotoTour, 9000, false, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCatalog()
	{
		SCR_EntityCatalogManagerComponent manager = SCR_EntityCatalogManagerComponent.GetInstance();
		SCR_EntityCatalog catalog;
		if (manager)
			catalog = manager.GetFactionEntityCatalogOfType(EEntityCatalogType.ITEM, "US");

		Check(catalog != null, "US ITEM catalog found");
		if (!catalog)
			return;

		SCR_EntityCatalogEntry tent = catalog.GetEntryWithPrefab(TENT_ITEM);
		Check(tent != null, "US catalog has the tent " + TENT_ITEM);
		Check(catalog.GetEntryWithPrefab(RADIO_US) != null, "US catalog still has the AN/PRC-77 radio backpack");
		if (!tent)
			return;

		SCR_ArsenalItem arsenalData = SCR_ArsenalItem.Cast(tent.GetEntityDataOfType(SCR_ArsenalItem));
		Check(arsenalData != null, "tent entry has arsenal data");
		if (arsenalData)
			Check(arsenalData.GetItemType() == SCR_EArsenalItemType.RADIO_BACKPACK, "tent arsenal item type RADIO_BACKPACK (" + typename.EnumToString(SCR_EArsenalItemType, arsenalData.GetItemType()) + ")");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckArsenal()
	{
		IEntity box = SpawnAt(ARSENAL_US, Ground(m_vBase - m_vSide * 14 + Vector(0, 0, 6)));
		SCR_ArsenalComponent arsenal;
		if (box)
			arsenal = SCR_ArsenalComponent.Cast(box.FindComponent(SCR_ArsenalComponent));

		Check(arsenal != null, "US arsenal box spawned");
		if (!arsenal)
			return;

		array<ResourceName> prefabs = {};
		arsenal.GetAvailablePrefabs(prefabs);
		Log(string.Format("US arsenal box lists %1 prefabs", prefabs.Count()));
		Check(prefabs.Contains(TENT_ITEM), "US arsenal box offers the US tent");
		Check(prefabs.Contains(RADIO_US), "US arsenal box still offers the AN/PRC-77 radio backpack");
	}

	//------------------------------------------------------------------------------------------------
	protected void DeployTent()
	{
		m_TentItem = SpawnAt(TENT_ITEM, m_vBase + Vector(0, 0.05, 0), 0);
		Check(m_TentItem != null, "tent item spawned");
		if (!m_TentItem)
			return;

		InventoryItemComponent inv = InventoryItemComponent.Cast(m_TentItem.FindComponent(InventoryItemComponent));
		SCR_ItemAttributeCollection attr;
		if (inv)
			attr = SCR_ItemAttributeCollection.Cast(inv.GetAttributes());
		string itemName;
		if (attr && attr.GetUIInfo())
			itemName = attr.GetUIInfo().GetName();
		Check(itemName == "US Spawn Tent", "tent item name in arsenal/inventory: '" + itemName + "'");

		m_TentComp = SCR_RestrictedDeployableSpawnPointComponent.Cast(m_TentItem.FindComponent(SCR_RestrictedDeployableSpawnPointComponent));
		Check(m_TentComp != null, "tent item has SCR_RestrictedDeployableSpawnPointComponent");

		SCR_GroupsManagerComponent groups = SCR_GroupsManagerComponent.GetInstance();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		Faction us = GetGame().GetFactionManager().GetFactionByKey("US");
		if (!m_TentComp || !groups || !pc || !us)
		{
			Check(false, string.Format("deploy prerequisites (groups manager %1, player controller %2, US faction %3)", groups != null, pc != null, us != null));
			return;
		}

		int playerId = pc.GetPlayerId();
		SCR_AIGroup group = groups.GetPlayerGroup(playerId);
		if (!group)
		{
			group = groups.CreateNewPlayableGroup(us);
			if (group)
				groups.AddPlayerToGroup(group.GetGroupID(), playerId);
		}

		Check(group != null, "player has a US group");
		if (!group)
			return;

		Log(string.Format("deploying as group %1 (deployed radios before: %2)", group.GetGroupID(), group.GetDeployedRadioCount()));
		m_TentComp.DeployByGroup(group, m_Soldier);

		// the vanilla FIA tent for comparison, 6 m to the side
		IEntity vanillaTent = SpawnAt(VANILLA_TENT, Ground(m_vBase + m_vSide * 6), 0);
		Check(vanillaTent != null, "vanilla FIA tent spawned for comparison");
	}

	//------------------------------------------------------------------------------------------------
	protected bool FindDeployed(IEntity e)
	{
		EntityPrefabData data = e.GetPrefabData();
		if (data && data.GetPrefabName().Contains(DEPLOYED_NAME))
		{
			m_Found = e;
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckDeployed()
	{
		if (!m_TentComp)
			return;

		Check(m_TentComp.IsDeployed(), "tent deployed");
		SCR_SpawnPoint sp = m_TentComp.GetSpawnPoint();
		Check(sp != null, "deployed tent created a spawn point");
		if (sp)
		{
			Check(sp.GetFactionKey() == "US", "spawn point faction US (" + sp.GetFactionKey() + ")");
			Check(SCR_SpawnPoint.GetSpawnPointsForFaction("US").Contains(sp), "spawn point listed for faction US");
			Log(string.Format("spawn point budget %1", typename.EnumToString(SCR_ESpawnPointBudgetType, m_TentComp.GetBudgetType())));
		}

		m_Found = null;
		GetGame().GetWorld().QueryEntitiesBySphere(m_vBase, 5, FindDeployed);
		m_Deployed = m_Found;
		Check(m_Deployed != null, "deployed tent entity " + DEPLOYED_NAME + " found");
		if (m_Deployed)
		{
			FactionAffiliationComponent fac = FactionAffiliationComponent.Cast(m_Deployed.FindComponent(FactionAffiliationComponent));
			string key;
			if (fac && fac.GetAffiliatedFaction())
				key = fac.GetAffiliatedFaction().GetFactionKey();

			Check(key == "US", "deployed tent affiliated with US (" + key + ")");
			Log(string.Format("deployed tent at %1, base spot %2", m_Deployed.GetOrigin(), m_vBase));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Cam(vector eye, vector target)
	{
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

		CloseEditor();
		m_ScriptCam.SetWorldTransform(m);
		GetGame().GetCameraManager().SetCamera(m_ScriptCam);
	}

	//------------------------------------------------------------------------------------------------
	//! camera on a circle around the tent (deg from north, clockwise)
	protected void Orbit(vector centre, float deg, float dist, float height)
	{
		float a = deg * Math.DEG2RAD;
		vector eye = centre + Vector(Math.Sin(a) * dist, 0, Math.Cos(a) * dist);
		eye[1] = GetGame().GetWorld().GetSurfaceY(eye[0], eye[2]) + height;
		Cam(eye, centre + Vector(0, 0.6, 0));
	}

	//------------------------------------------------------------------------------------------------
	protected void PhotoTour(int step)
	{
		vector c = m_vBase;
		if (m_Deployed)
			c = m_Deployed.GetOrigin();

		switch (step)
		{
			case 0: Orbit(c, -135, 4.5, 1.7); break;
			case 1: Shot("us_frontleft"); Orbit(c, 45, 4.5, 1.7); break;
			case 2: Shot("us_backright"); Orbit(c, -45, 4.5, 1.7); break;
			case 3: Shot("us_side"); Cam(Ground(c + m_vSide * 3 + Vector(0, 0, -9)) + Vector(0, 2.2, 0), c + m_vSide * 3 + Vector(0, 0.5, 0)); break;
			case 4: Shot("us_vs_vanilla_fia"); Orbit(c, -135, 2.2, 1.2); break;
			case 5: Shot("us_close"); Orbit(c, -135, 60, 6); break;
			case 6: Shot("us_far60m"); Orbit(c, -135, 4.5, 1.7); DestroyTent(); break;
			case 7: Shot("us_destroyed"); CheckDestroyed(); PackedCloseUp(); break;
			case 8: Shot("packed_item"); OpenInventory(); break;
			case 9: Shot("inventory_vicinity"); EndTest(); return;
		}

		GetGame().GetCallqueue().CallLater(PhotoTour, 2500, false, step + 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void PackedCloseUp()
	{
		if (!m_DisplayItem)
		{
			Check(false, "packed display tent exists");
			return;
		}

		vector c = m_DisplayItem.GetOrigin();
		vector eye = c + Vector(-0.9, 0, -0.9);
		eye[1] = GetGame().GetWorld().GetSurfaceY(eye[0], eye[2]) + 0.9;
		Cam(eye, c + Vector(0, 0.1, 0));
	}

	//------------------------------------------------------------------------------------------------
	//! vanilla inventory: the packed tent lies in the vicinity list, rendered by the same item preview as the arsenal
	protected void OpenInventory()
	{
		SCR_InventoryStorageManagerComponent inv;
		if (m_Soldier)
			inv = SCR_InventoryStorageManagerComponent.Cast(m_Soldier.FindComponent(SCR_InventoryStorageManagerComponent));

		Check(inv != null, "soldier inventory manager for the vicinity preview");
		if (inv)
			inv.OpenInventory();
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyTent()
	{
		if (!m_Deployed)
			return;

		SCR_DamageManagerComponent dm = SCR_DamageManagerComponent.GetDamageManager(m_Deployed);
		Check(dm != null, "deployed tent has a damage manager");
		if (dm)
			dm.Kill(Instigator.CreateInstigatorGM());
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckDestroyed()
	{
		Check(!m_Deployed || m_Deployed.IsDeleted() || SCR_DamageManagerComponent.GetDamageManager(m_Deployed).IsDestroyed(), "deployed tent destroyed");
		// like the vanilla FIA tent (no m_bDeleteWhenDestroyed): the packed item may stay - logged, not checked
		bool itemLeft = m_TentItem && !m_TentItem.IsDeleted();
		bool stillDeployed;
		if (itemLeft && m_TentComp)
			stillDeployed = m_TentComp.IsDeployed();

		Log(string.Format("after destruction: tent item left %1, still deployed %2, spawn point left %3", itemLeft, stillDeployed, m_TentComp && m_TentComp.GetSpawnPoint() != null));
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		Log(string.Format("TEST COMPLETE failures=%1", m_iFails));
		if (System.IsCLIParam("buttestkeep"))
			return;

		// close the inventory first: quitting with it open makes the shutdown (boots detached -> damage effect) call
		// into its hit-zone UI and pops a vanilla "Virtual Machine Exception" dialog (test 3, 2026-10-14)
		MenuManager menus = GetGame().GetMenuManager();
		if (menus.FindMenuByPreset(ChimeraMenuPreset.Inventory20Menu))
		{
			menus.CloseMenuByPreset(ChimeraMenuPreset.Inventory20Menu);
			Log("inventory closed before quitting");
		}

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
		if (System.IsCLIParam("buttest") && !System.IsConsoleApp())
			BUT_AutoTest.Start();
	}
}
