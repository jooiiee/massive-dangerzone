#ifdef WORKBENCH
//! Dev tool: applies the Bunkern Combat-Ops changes to our copies of the vanilla Combat Ops worlds
//! (worlds/BCO/BCO_CombatOps_<Map>.ent, created by BunkernCombatOpsFixes_DevTools/make_scenarios.py) and saves them.
//! Idempotent: running it twice changes nothing more.
//! Command line: -wbModule=ResourceManager -plugin=BCO_EditWorldsPlugin -bcoMap=Arland|Everon|Kolguyev
[WorkbenchPluginAttribute(name: "BCO: Edit scenario worlds", description: "Applies the Bunkern Combat-Ops changes to a scenario world copy.", wbModules: {"ResourceManager"}, awesomeFontCode: 0xF0AD)]
class BCO_EditWorldsPlugin : WorkbenchPlugin
{
	static const string SLOT_PREFAB = "{AA01691FDC4E9167}Prefabs/Systems/ScenarioFramework/Components/Slot.et";
	static const string ARSENAL_BOX_US = "{BE99D77D1155B127}Prefabs/Props/Military/Arsenal/ArsenalBoxes/US/ArsenalBox_US.et";
	static const string ARSENAL_CRATE_US = "{4B18F6E9CCC8AEAC}Prefabs/BCO/BCO_ArsenalCrate_US.et";
	static const string TENT_US = "{E84857F77A7B3891}Prefabs/BCO/BCO_Tent_Deployable_US.et";
	static const string SPAWNPOINT_US = "{CEA2B24051A44525}PrefabsEditable/SpawnPoints/E_SpawnPoint_US.et";
	static const string FACTION_FIA = "{8053DB656DD18B14}Configs/Factions/FIA.conf";
	static const string FACTION_CIV = "{3FA20B01D950D31F}Configs/Factions/CIV.conf";

	protected WorldEditorAPI m_Api;
	protected int m_iSubScene = 1;
	protected int m_iChanges;
	protected int m_iErrors;
	protected bool m_bReplace;
	protected ref array<IEntitySource> m_aEntities = {};

	//------------------------------------------------------------------------------------------------
	protected void Log(string text)
	{
		Print("[BCOE] " + text);
	}

	//------------------------------------------------------------------------------------------------
	protected void Fail(string text)
	{
		m_iErrors++;
		Print("[BCOE] ERROR " + text, LogLevel.ERROR);
	}

	//------------------------------------------------------------------------------------------------
	protected void Changed(bool ok, string what)
	{
		if (ok)
		{
			m_iChanges++;
			Log("changed: " + what);
		}
		else
		{
			Fail("could not change: " + what);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string PrefabOf(BaseContainer src)
	{
		BaseContainer anc = src.GetAncestor();
		if (!anc)
			return string.Empty;
		return anc.GetResourceName();
	}

	//------------------------------------------------------------------------------------------------
	protected void CollectEntities()
	{
		m_aEntities.Clear();
		for (int i = 0, n = m_Api.GetEntityCount(m_iSubScene); i < n; i++)
		{
			IEntitySource src = m_Api.GetEntity(m_iSubScene, i);
			if (src)
				m_aEntities.Insert(src);
		}
		Log("entities in scenario subscene: " + m_aEntities.Count());
	}

	//------------------------------------------------------------------------------------------------
	protected IEntitySource FindByClass(string className)
	{
		foreach (IEntitySource src : m_aEntities)
		{
			if (src.GetClassName() == className)
				return src;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Index of the scenario framework slot component (SCR_ScenarioFrameworkSlotBase or derived), -1 if none
	protected int SlotComponentIndex(IEntitySource src)
	{
		for (int c = 0, n = src.GetComponentCount(); c < n; c++)
		{
			string cls = src.GetComponent(c).GetClassName();
			if (cls.StartsWith("SCR_ScenarioFrameworkSlot") || cls == "SCR_ScenarioFrameworkQRFSlotAI")
				return c;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	protected int ComponentIndex(IEntitySource src, string className)
	{
		for (int c = 0, n = src.GetComponentCount(); c < n; c++)
		{
			if (src.GetComponent(c).GetClassName() == className)
				return c;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	protected string SlotObject(IEntitySource src)
	{
		int c = SlotComponentIndex(src);
		if (c < 0)
			return string.Empty;
		string obj;
		src.GetComponent(c).Get("m_sObjectToSpawn", obj);
		return obj;
	}

	//------------------------------------------------------------------------------------------------
	protected bool SetSlotObject(IEntitySource src, string prefab)
	{
		int c = SlotComponentIndex(src);
		if (c < 0)
			return false;
		return m_Api.SetVariableValue(src, {new ContainerIdPathEntry("components", c)}, "m_sObjectToSpawn", prefab);
	}

	//------------------------------------------------------------------------------------------------
	//! Every slot that spawns a prefab whose name contains fromSubstring gets toPrefab instead.
	protected array<IEntitySource> ReplaceSlotObjects(string fromSubstring, string toPrefab)
	{
		array<IEntitySource> changed = {};
		foreach (IEntitySource src : m_aEntities)
		{
			string obj = SlotObject(src);
			if (obj.IsEmpty() || !obj.Contains(fromSubstring))
				continue;
			Changed(SetSlotObject(src, toPrefab), string.Format("slot %1: %2 -> %3", src.GetName(), obj, toPrefab));
			changed.Insert(src);
		}
		return changed;
	}

	//------------------------------------------------------------------------------------------------
	//! Index of the faction with this key in the faction manager's Factions array, -1 if absent
	protected int FactionIndex(IEntitySource fm, string key)
	{
		BaseContainerList factions = fm.GetObjectArray("Factions");
		for (int i = 0; i < factions.Count(); i++)
		{
			string k;
			factions.Get(i).Get("FactionKey", k);
			if (k == key)
				return i;
		}
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! The API cannot create an array member that inherits a config (CreateObjectArrayVariableMember with a
	//! resource name fails), so missing factions are added to the saved text layer by make_scenarios.py.
	protected void CheckFaction(IEntitySource fm, string key, string conf)
	{
		if (FactionIndex(fm, key) >= 0)
			Log("faction " + key + " present");
		else
			Log("faction " + key + " MISSING - run make_scenarios.py (adds " + conf + " to the saved layer), then this plugin again");
	}

	//------------------------------------------------------------------------------------------------
	//! Only US is playable; all four factions stay loaded for the Game Master.
	protected void SetupFactions()
	{
		IEntitySource fm = FindByClass("SCR_FactionManager");
		if (!fm)
		{
			Fail("no faction manager");
			return;
		}

		CheckFaction(fm, "FIA", FACTION_FIA);
		CheckFaction(fm, "CIV", FACTION_CIV);

		BaseContainerList factions = fm.GetObjectArray("Factions");
		for (int i = 0; i < factions.Count(); i++)
		{
			string key;
			factions.Get(i).Get("FactionKey", key);
			bool playable;
			factions.Get(i).Get("m_bIsPlayable", playable);
			bool want = key == "US";
			if (playable == want)
				continue;
			string value = "0";
			if (want)
				value = "1";
			Changed(m_Api.SetVariableValue(fm, {new ContainerIdPathEntry("Factions", i)}, "m_bIsPlayable", value), "faction " + key + " playable " + value);
		}

		// the scenario framework resolves faction aliases (mission header) only through this component
		if (ComponentIndex(fm, "SCR_FactionAliasComponent") < 0)
			Changed(m_Api.CreateComponent(fm, "SCR_FactionAliasComponent") != null, "added SCR_FactionAliasComponent to the faction manager");

		BaseContainerList result = fm.GetObjectArray("Factions");
		string list;
		for (int j = 0; j < result.Count(); j++)
		{
			string resKey;
			bool resPlayable;
			result.Get(j).Get("FactionKey", resKey);
			result.Get(j).Get("m_bIsPlayable", resPlayable);
			list += resKey + "(playable " + resPlayable.ToString() + ") ";
		}
		Log("factions: " + list);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetForcedFaction(string key)
	{
		IEntitySource gm = FindByClass("SCR_BaseGameMode");
		int c = ComponentIndex(gm, "SCR_RespawnSystemComponent");
		if (c < 0)
		{
			Fail("no SCR_RespawnSystemComponent");
			return;
		}
		BaseContainer logic = gm.GetComponent(c).GetObject("m_SpawnLogic");
		string current;
		logic.Get("m_sForcedFaction", current);
		if (current == key)
			return;
		Changed(m_Api.SetVariableValue(gm, {new ContainerIdPathEntry("components", c), new ContainerIdPathEntry("m_SpawnLogic")}, "m_sForcedFaction", key), "forced faction " + current + " -> " + key);
	}

	//------------------------------------------------------------------------------------------------
	//! Removes player loadouts that are not US.
	protected void RemoveNonUSLoadouts()
	{
		IEntitySource lm = FindByClass("SCR_LoadoutManager");
		BaseContainerList loadouts = lm.GetObjectArray("m_aPlayerLoadouts");
		for (int i = loadouts.Count() - 1; i >= 0; i--)
		{
			string faction, res;
			loadouts.Get(i).Get("m_sAffiliatedFaction", faction);
			loadouts.Get(i).Get("m_sLoadoutResource", res);
			if (faction == "US")
				continue;
			Changed(m_Api.RemoveObjectArrayVariableMember(lm, {}, "m_aPlayerLoadouts", i), "removed loadout " + faction + " " + res);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SetLoadout(IEntitySource lm, int i, string name, string res, string image)
	{
		string curRes, curFaction;
		BaseContainer loadout = lm.GetObjectArray("m_aPlayerLoadouts").Get(i);
		loadout.Get("m_sLoadoutResource", curRes);
		loadout.Get("m_sAffiliatedFaction", curFaction);
		if (curRes == res && curFaction == "US")
			return;

		array<ref ContainerIdPathEntry> path = {new ContainerIdPathEntry("m_aPlayerLoadouts", i)};
		bool ok = m_Api.SetVariableValue(lm, path, "m_sLoadoutName", name);
		ok = m_Api.SetVariableValue(lm, path, "m_sLoadoutResource", res) && ok;
		ok = m_Api.SetVariableValue(lm, path, "m_sLoadoutImage", image) && ok;
		ok = m_Api.SetVariableValue(lm, path, "m_sAffiliatedFaction", "US") && ok;
		Changed(ok, "loadout " + i + " -> US " + res);
	}

	protected vector m_vCrateMins;
	protected vector m_vCrateMaxs;
	protected ref array<IEntity> m_aDoors = {};

	//------------------------------------------------------------------------------------------------
	protected bool AddDoor(IEntity e)
	{
		if (e.FindComponent(BaseDoorComponent))
			m_aDoors.Insert(e);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Size of the arsenal crate, from a temporary instance.
	protected void MeasureCrate(int layerId)
	{
		IEntitySource tmp = m_Api.CreateEntity(ARSENAL_CRATE_US, "", layerId, null, Vector(10, 2000, 10), vector.Zero);
		IEntity e = m_Api.SourceToEntity(tmp);
		if (e)
			e.GetBounds(m_vCrateMins, m_vCrateMaxs);
		m_Api.DeleteEntity(tmp);
		Log(string.Format("crate bounds %1 .. %2", m_vCrateMins, m_vCrateMaxs));
	}

	//------------------------------------------------------------------------------------------------
	//! Finds a spot for the crate near a spawn point: same floor, crate box (+5 cm) free of anything solid,
	//! visible from the spawn point, no door within 1.4 m. Rings 1.3..2.6 m, 12 directions starting at the
	//! spawn point's right. Returns false when nothing fits (then the crate goes 1.5 m right, flagged).
	protected bool FindCrateSpot(vector spawnMat[4], out vector spot, out vector facing, out string why)
	{
		BaseWorld world = m_Api.GetWorld();
		vector s = spawnMat[3];
		array<float> rings = {1.3, 1.7, 2.1, 2.6};
		int noFloor, blocked, hidden, door;
		foreach (float r : rings)
		{
			for (int a = 0; a < 12; a++)
			{
				float ang = a * 30 * Math.DEG2RAD;
				vector dir = spawnMat[0] * Math.Cos(ang) + spawnMat[2] * Math.Sin(ang);
				dir[1] = 0;
				dir.Normalize();
				vector c = s + dir * r;

				// floor at the spawn point's height (not the floor below / a table top)
				TraceParam down = new TraceParam();
				down.Start = Vector(c[0], s[1] + 0.8, c[2]);
				down.End = Vector(c[0], s[1] - 0.8, c[2]);
				down.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
				down.LayerMask = EPhysicsLayerPresets.Projectile;
				float frac = world.TraceMove(down, null);
				float floorY = down.Start[1] - frac * 1.6;
				if (frac >= 1 || Math.AbsFloat(floorY - s[1]) > 0.3)
				{
					noFloor++;
					continue;
				}
				c[1] = floorY;

				// crate box free (faces the spawn point)
				vector face = dir * -1;
				vector m[4];
				Math3D.DirectionAndUpMatrix(face, vector.Up, m);
				TraceOBB box = new TraceOBB();
				box.Mat[0] = m[0];
				box.Mat[1] = m[1];
				box.Mat[2] = m[2];
				box.Start = c + vector.Up * 0.06;
				box.Mins = m_vCrateMins - Vector(0.05, 0, 0.05);
				box.Maxs = m_vCrateMaxs + Vector(0.05, 0.05, 0.05);
				box.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
				box.LayerMask = EPhysicsLayerPresets.Projectile;
				if (world.TracePosition(box, null) < 0)
				{
					blocked++;
					continue;
				}

				// visible from the spawn point (not behind a wall)
				TraceParam los = new TraceParam();
				los.Start = s + vector.Up * 1.2;
				los.End = c + vector.Up * 0.5;
				los.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
				los.LayerMask = EPhysicsLayerPresets.Projectile;
				if (world.TraceMove(los, null) < 0.99)
				{
					hidden++;
					continue;
				}

				// not in front of a door
				m_aDoors.Clear();
				world.QueryEntitiesBySphere(c, 1.4, AddDoor, null, EQueryEntitiesFlags.ALL);
				if (!m_aDoors.IsEmpty())
				{
					door++;
					continue;
				}

				spot = c;
				facing = face;
				why = string.Format("ring %1 m, dir %2 deg (rejected: floor %3, blocked %4, hidden %5, door %6)", r, a * 30, noFloor, blocked, hidden, door);
				return true;
			}
		}
		why = string.Format("no free spot (rejected: floor %1, blocked %2, hidden %3, door %4)", noFloor, blocked, hidden, door);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts a new scenario-framework slot spawning `prefab` near `anchor` (a spawn point slot; same parent layer, so
	//! it spawns together with it) on a free spot found by FindCrateSpot. With -bcoReplace existing ones are re-placed.
	protected void AddSlotNextTo(IEntitySource anchor, string prefab, float side, string name)
	{
		IEntitySource existing = m_Api.FindEntityByName(name);
		if (existing)
		{
			if (!m_bReplace)
			{
				Log("slot " + name + " already present");
				return;
			}
			m_Api.DeleteEntity(existing);
		}

		IEntity anchorEnt = m_Api.SourceToEntity(anchor);
		IEntitySource parent = IEntitySource.Cast(anchor.GetParent());
		if (!anchorEnt || !parent)
		{
			Fail("no entity/parent for anchor " + anchor.GetName());
			return;
		}

		vector mat[4];
		anchorEnt.GetWorldTransform(mat);
		if (m_vCrateMaxs == vector.Zero)
			MeasureCrate(anchor.GetLayerID());

		vector pos, face;
		string why;
		if (!FindCrateSpot(mat, pos, face, why))
		{
			pos = mat[3] + mat[0] * side;
			face = mat[2];
			Log("WARN " + name + ": " + why + " - placed " + side + " m right, CHECK BY HAND");
		}
		else
		{
			Log(name + ": " + why);
		}

		vector fm[4];
		Math3D.DirectionAndUpMatrix(face, vector.Up, fm);
		vector ypr = Math3D.MatrixToAngles(fm);

		IEntitySource slot = m_Api.CreateEntity(SLOT_PREFAB, name, anchor.GetLayerID(), null, pos, Vector(ypr[1], ypr[0], ypr[2]));
		if (!slot)
		{
			Fail("could not create slot " + name);
			return;
		}

		// CreateEntity ignores the name (auto "SlotNNNN"); the name is what makes re-runs idempotent
		if (!m_Api.RenameEntity(slot, name))
			Fail("could not rename new slot to " + name);

		if (!m_Api.ParentEntity(parent, slot, true))
			Fail("could not parent " + name + " to " + parent.GetName());

		Changed(SetSlotObject(slot, prefab), string.Format("new slot %1 (%2) at %3 under %4", name, prefab, pos, parent.GetName()));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetInt(IEntitySource gm, int c, string key, int want)
	{
		int cur;
		if (key.StartsWith("m_b"))
		{
			bool b;
			gm.GetComponent(c).Get(key, b);
			if (b)
				cur = 1;
		}
		else
		{
			gm.GetComponent(c).Get(key, cur);
		}
		if (cur == want && gm.GetComponent(c).IsVariableSetDirectly(key))
			return;
		Changed(m_Api.SetVariableValue(gm, {new ContainerIdPathEntry("components", c)}, key, want.ToString()), string.Format("time/weather %1 = %2 (was %3)", key, want, cur));
	}

	//------------------------------------------------------------------------------------------------
	//! Random start time between 06:00 and 18:00 (Kolguyev's vanilla setting, user choice 2026-10-11), random starting
	//! weather, weather changes during the game on. Set on the game mode's SCR_TimeAndWeatherHandlerComponent: the
	//! "random range" takes precedence over the other time settings and the mission header cannot express it.
	protected void SetupTimeAndWeather()
	{
		IEntitySource gm = FindByClass("SCR_BaseGameMode");
		int c = ComponentIndex(gm, "SCR_TimeAndWeatherHandlerComponent");
		if (c < 0)
		{
			Fail("no SCR_TimeAndWeatherHandlerComponent on the game mode");
			return;
		}

		SetInt(gm, c, "m_bRandomStartingDaytimeRange", 1);
		SetInt(gm, c, "m_iRangeHoursStart", 6);
		SetInt(gm, c, "m_iRangeMinutesStart", 0);
		SetInt(gm, c, "m_iRangeHoursEnd", 18);
		SetInt(gm, c, "m_iRangeMinutesEnd", 0);
		SetInt(gm, c, "m_bRandomStartingDaytime", 0);
		SetInt(gm, c, "m_bRandomStartingWeather", 1);
		SetInt(gm, c, "m_bRandomWeatherChanges", 1);
		SetInt(gm, c, "m_bAllowHeaderSettings", 1);
		SetInt(gm, c, "m_bUsePredefineStartingTimeAndWeather", 0);

		// drop the 09:00 "Clear" start state from the previous setting
		array<ref ContainerIdPathEntry> compPath = {new ContainerIdPathEntry("components", c)};
		BaseContainerList states = gm.GetComponent(c).GetObjectArray("m_aStartingWeatherAndTime");
		for (int i = states.Count() - 1; i >= 0; i--)
		{
			Changed(m_Api.RemoveObjectArrayVariableMember(gm, compPath, "m_aStartingWeatherAndTime", i), "removed predefined start state " + i);
		}
		// and clear the property itself (back to the prefab default instead of an explicit empty list)
		if (gm.GetComponent(c).IsVariableSetDirectly("m_aStartingWeatherAndTime"))
			Changed(m_Api.ClearVariableValue(gm, compPath, "m_aStartingWeatherAndTime"), "cleared m_aStartingWeatherAndTime");
	}

	//------------------------------------------------------------------------------------------------
	protected void EditArland()
	{
		SetupFactions();
		SetupTimeAndWeather();
		RemoveNonUSLoadouts();
		// insertion camps: the limited Combat Patrol cache becomes the full US arsenal (same model: the cache inherits it)
		ReplaceSlotObjects("AmmoBoxCache_CP.et", ARSENAL_BOX_US);
	}

	//------------------------------------------------------------------------------------------------
	protected void EditEveron()
	{
		SetupFactions();
		SetupTimeAndWeather();
		SetForcedFaction("US");

		IEntitySource lm = FindByClass("SCR_LoadoutManager");
		BaseContainerList loadouts = lm.GetObjectArray("m_aPlayerLoadouts");
		for (int i = loadouts.Count() - 1; i >= 2; i--)
		{
			Changed(m_Api.RemoveObjectArrayVariableMember(lm, {}, "m_aPlayerLoadouts", i), "removed FIA loadout " + i);
		}
		// [0] is a SCR_FactionPlayerLoadout, [1] the SCR_PlayerArsenalLoadout (same classes as Arland's)
		SetLoadout(lm, 0, "#AR-Role_Rifleman", "{8D89B17BCFBFAE44}Prefabs/Characters/Campaign/Final/BLUFOR/US_army/Campaign_US_Player.et", "{2B0877799B9B6C66}UI/Textures/EditorPreviews/Characters/BLUFOR/US_Army/Character_US_Rifleman.edds");
		SetLoadout(lm, 1, "#AR-Editor_AttributeCategory_Arsenal_Name", "{BE7CA93E188A5B58}Prefabs/Characters/Campaign/Final/BLUFOR/US_army/Campaign_US_Base.et", "{2B0877799B9B6C66}UI/Textures/EditorPreviews/Characters/BLUFOR/US_Army/Character_US_Rifleman.edds");

		// deployable respawn tents: their spawn point would be FIA-only
		ReplaceSlotObjects("Tent_Deployable_FIA.et", TENT_US);
		foreach (IEntitySource src : m_aEntities)
		{
			if (!PrefabOf(src).Contains("Tent_Deployable_FIA.et"))
				continue;
			int c = ComponentIndex(src, "SCR_RestrictedDeployableSpawnPointComponent");
			string tentFaction;
			if (c >= 0)
				src.GetComponent(c).Get("m_FactionKey", tentFaction);
			if (tentFaction == "US")
				continue;
			Changed(c >= 0 && m_Api.SetVariableValue(src, {new ContainerIdPathEntry("components", c)}, "m_FactionKey", "US"), "placed tent " + src.GetName() + " -> US");
		}

		// main hideouts + discoverable hideouts: US spawn point and a full US arsenal crate next to it
		ReplaceSlotObjects("E_SpawnPoint_FIA.et", SPAWNPOINT_US);
		foreach (IEntitySource sp : m_aEntities)
		{
			if (SlotObject(sp) == SPAWNPOINT_US)
				AddSlotNextTo(sp, ARSENAL_CRATE_US, 1.5, "BCO_Arsenal_" + sp.GetName());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void EditKolguyev()
	{
		// patrol bases already have full US arsenals and players are US: only the factions are missing
		SetupFactions();
		SetupTimeAndWeather();
		RemoveNonUSLoadouts();
	}

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		string mapName;
		rm.GetCmdLine("-bcoMap", mapName);
		string replace;
		rm.GetCmdLine("-bcoReplace", replace);
		m_bReplace = !replace.IsEmpty();
		string world;
		if (mapName == "Arland")
			world = "{EC7F6F4AD6E197A8}worlds/BCO/BCO_CombatOps_Arland.ent";
		else if (mapName == "Everon")
			world = "{8528CE80F44672E1}worlds/BCO/BCO_CombatOps_Everon.ent";
		else if (mapName == "Kolguyev")
			world = "{30E4EFA3ABBE2482}worlds/BCO/BCO_CombatOps_Kolguyev.ent";

		Log("map " + mapName + " world " + world);
		Workbench.OpenModule(WorldEditor);
		WorldEditor we = Workbench.GetModule(WorldEditor);
		if (world.IsEmpty() || !we.SetOpenedResource(world))
		{
			Fail("cannot open world");
			Log("edit finished: 0 changes, " + m_iErrors + " errors");
			Workbench.Exit(1);
			return;
		}
		Sleep(2000);
		m_Api = we.GetApi();
		CollectEntities();

		m_Api.BeginEntityAction("BCO edit " + mapName);
		if (mapName == "Arland")
			EditArland();
		else if (mapName == "Everon")
			EditEveron();
		else
			EditKolguyev();
		m_Api.EndEntityAction();

		// -bcoForceSave: save without changes, to turn the copied binary world into text layers
		string forceSave;
		rm.GetCmdLine("-bcoForceSave", forceSave);
		if (!forceSave.IsEmpty() && m_iChanges == 0)
		{
			// Save() writes nothing for an unmodified world: make US explicitly playable (already the effective value)
			IEntitySource fm = FindByClass("SCR_FactionManager");
			m_Api.BeginEntityAction("BCO force save");
			Changed(m_Api.SetVariableValue(fm, {new ContainerIdPathEntry("Factions", FactionIndex(fm, "US"))}, "m_bIsPlayable", "1"), "US explicitly playable (force save)");
			m_Api.EndEntityAction();
		}
		if ((m_iChanges > 0 || !forceSave.IsEmpty()) && m_iErrors == 0)
		{
			if (we.Save())
				Log("saved " + world);
			else
				Fail("save failed");
		}
		else if (m_iErrors > 0)
		{
			Log("not saved because of errors");
		}

		Log("edit finished: " + m_iChanges + " changes, " + m_iErrors + " errors");
		Workbench.Exit(0);
	}
}
#endif
