//------------------------------------------------------------------------------------------------
// All Items To Arsenal - Client Sync Patch: loadout saving at every arsenal
// With all items in every arsenal, the arsenal save types that restrict items (faction items only,
// friendly and faction items only, in-arsenal items only) block saving a loadout that mixes factions,
// and "faction items only" also hides the save action at another faction's arsenal. Every arsenal whose
// saving is not switched off now reports "no restrictions" - on the server (item check) and on the
// players' machines (save action), so both agree. A server's loadout save blacklist still applies.
//------------------------------------------------------------------------------------------------
modded class SCR_ArsenalComponent
{
	//------------------------------------------------------------------------------------------------
	override SCR_EArsenalSaveType GetArsenalSaveType()
	{
		SCR_EArsenalSaveType saveType = super.GetArsenalSaveType();
		if (saveType == SCR_EArsenalSaveType.SAVING_DISABLED)
			return saveType;

		return SCR_EArsenalSaveType.NO_RESTRICTIONS;
	}
}

//------------------------------------------------------------------------------------------------
//! Save actions also inherit a hostile-faction rule (only the same or a friendly faction may use them).
//! Lift it for loadout-save actions only: the vanilla SCR_SaveArsenalLoadout and other mods' save actions
//! built the same way (e.g. Integrity Loadout System's IG_SaveArsenalLoadoutAny) - matched by class name
//! so this patch does not depend on those mods. Every other faction-checked action keeps its rule.
modded class SCR_BaseFactionCheckUserAction
{
	//------------------------------------------------------------------------------------------------
	override protected bool CanBePerformedScript(IEntity user)
	{
		string className = ClassName();
		if (className.Contains("SaveArsenalLoadout"))
		{
			m_sCannotPerformReason = string.Empty;
			return true;
		}

		return super.CanBePerformedScript(user);
	}
}
