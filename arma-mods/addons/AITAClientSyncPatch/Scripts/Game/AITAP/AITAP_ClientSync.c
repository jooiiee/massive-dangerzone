//------------------------------------------------------------------------------------------------
// All Items To Arsenal - Client Sync Patch
// All Items To Arsenal (69AAE2C23EA0B699) merges every faction's ITEM catalog in OnGameStart, but only on
// the server. On a dedicated server each player's machine keeps the unmerged catalogs, while the arsenal
// list is built on the player's machine and a take is checked on the server against the arsenal
// faction's catalog - the two disagree. This patch runs AITA's own merge on every machine, once per
// mission, before any arsenal is read. It copies no AITA code; it only calls AITA_MergeAllCatalogs().
//------------------------------------------------------------------------------------------------
modded class SCR_BaseGameMode
{
	//! Set once the catalogs of this mission are merged on this machine
	protected bool m_bAITAP_Merged;

	//------------------------------------------------------------------------------------------------
	override protected void OnGameStart()
	{
		super.OnGameStart(); // AITA merges here, on the server only

		if (Replication.IsServer())
			m_bAITAP_Merged = true;
		else
			AITAP_EnsureMerged();
	}

	//------------------------------------------------------------------------------------------------
	//! Runs AITA's merge on this machine if it has not run yet in this mission. Cheap to call often.
	void AITAP_EnsureMerged()
	{
		if (m_bAITAP_Merged || !AITAP_CatalogsReady())
			return;

		m_bAITAP_Merged = true;
		Print("[AITAP] merging catalogs on this machine (server=" + Replication.IsServer() + ")", LogLevel.NORMAL);
		AITA_MergeAllCatalogs();
	}

	//------------------------------------------------------------------------------------------------
	//! Merging before every faction has built its catalogs would union nothing and never retry
	protected bool AITAP_CatalogsReady()
	{
		SCR_FactionManager factionManager = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!factionManager)
			return false;

		array<Faction> factions = {};
		factionManager.GetFactionsList(factions);
		if (factions.IsEmpty())
			return false;

		foreach (Faction faction : factions)
		{
			SCR_Faction scrFaction = SCR_Faction.Cast(faction);
			if (scrFaction && !scrFaction.AITAP_IsCatalogInitDone())
				return false;
		}

		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_Faction
{
	//------------------------------------------------------------------------------------------------
	bool AITAP_IsCatalogInitDone()
	{
		return m_bCatalogInitDone;
	}
}

//------------------------------------------------------------------------------------------------
//! Every arsenal list (inventory screen, arsenal storage, AI) goes through here: merge first on this machine
modded class SCR_ArsenalComponent
{
	//------------------------------------------------------------------------------------------------
	override bool GetFilteredArsenalItems(out notnull array<SCR_ArsenalItem> filteredArsenalItems, EArsenalItemDisplayType requiresDisplayType = -1)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.AITAP_EnsureMerged();

		return super.GetFilteredArsenalItems(filteredArsenalItems, requiresDisplayType);
	}
}
