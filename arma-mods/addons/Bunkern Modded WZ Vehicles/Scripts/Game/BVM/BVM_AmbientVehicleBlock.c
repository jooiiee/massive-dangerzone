//! Keeps the WCS S105 rally cars with M134 / M134+M261 out of ambient vehicle spawns.
//! The catalog override (Configs/EntityCatalog/CIV) disables their entries, but a spawn point remembers the
//! prefab it picked once (and persistence restores it), so it would keep spawning an old pick.
//! Here a spawn point holding a blocked prefab picks again from the allowed catalog entries.
modded class SCR_AmbientVehicleSpawnPointComponent
{
	//------------------------------------------------------------------------------------------------
	//! Matches S105_rally_WCS_M134.et and S105_rally_WCS_M134_M261.et (case-insensitive).
	static bool BVM_IsBlockedPrefab(ResourceName prefab)
	{
		string path = prefab;
		path.ToLower();
		return path.Contains("s105_rally_wcs_m134");
	}

	//------------------------------------------------------------------------------------------------
	//! Random allowed vehicle from the same catalog and label filter the spawn point uses.
	protected ResourceName BVM_PickAllowedPrefab(SCR_Faction faction)
	{
		SCR_EntityCatalog entityCatalog;
		if (faction)
		{
			entityCatalog = faction.GetFactionEntityCatalogOfType(EEntityCatalogType.VEHICLE);
		}
		else
		{
			SCR_EntityCatalogManagerComponent comp = SCR_EntityCatalogManagerComponent.GetInstance();
			if (comp)
				entityCatalog = comp.GetEntityCatalogOfType(EEntityCatalogType.VEHICLE);
		}

		if (!entityCatalog)
			return ResourceName.Empty;

		array<SCR_EntityCatalogEntry> data = {};
		entityCatalog.GetFullFilteredEntityListWithLabels(data, m_aIncludedEditableEntityLabels, m_aExcludedEditableEntityLabels, m_bRequireAllIncludedLabels);
		for (int i = data.Count() - 1; i >= 0; i--)
		{
			if (BVM_IsBlockedPrefab(data[i].GetPrefab()))
				data.Remove(i);
		}

		if (data.IsEmpty())
			return ResourceName.Empty;

		return data.GetRandomElement().GetPrefab();
	}

	//------------------------------------------------------------------------------------------------
	override protected void Update(SCR_Faction faction)
	{
		super.Update(faction);
		if (!BVM_IsBlockedPrefab(m_sPrefab))
			return;

		Print("[BVM] ambient spawn point picked blocked prefab " + m_sPrefab + " - picking again", LogLevel.WARNING);
		m_sPrefab = BVM_PickAllowedPrefab(faction);
	}

	//------------------------------------------------------------------------------------------------
	override void SpawnVehicle()
	{
		if (BVM_IsBlockedPrefab(m_sPrefab))
		{
			// remembered from an earlier pick or a saved session: forget it, super.SpawnVehicle() picks again
			Print("[BVM] ambient spawn point remembered blocked prefab " + m_sPrefab + " - resetting", LogLevel.WARNING);
			m_sPrefab = ResourceName.Empty;
			m_sVehicleDataId = UUID.NULL_UUID;
			m_SavedFaction = null;
		}

		super.SpawnVehicle();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnVehicleLoaded(EPersistenceStatusCode statusCode, Managed result, bool isLast)
	{
		Vehicle loaded = Vehicle.Cast(result);
		if (loaded && BVM_IsBlockedPrefab(SCR_ResourceNameUtils.GetPrefabName(loaded)))
		{
			Print("[BVM] persistence restored blocked vehicle " + SCR_ResourceNameUtils.GetPrefabName(loaded) + " - replacing", LogLevel.WARNING);
			RplComponent.DeleteRplEntity(loaded, false);
			m_sVehicleDataId = UUID.NULL_UUID;
			m_sPrefab = BVM_PickAllowedPrefab(SCR_Faction.Cast(m_SavedFaction));
			if (m_sPrefab.IsEmpty())
				return;

			result = null;
		}

		super.OnVehicleLoaded(statusCode, result, isLast);
	}
}
