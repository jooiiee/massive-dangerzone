//! Sd.Kfz. 222 turret: start on the iron sight (user 2026-10-13: iron sight first, "change sights" -> 4x20 scope).
//! The engine opens a turret on its 2D scope even when the plain SightsComponent comes first, so once the turret's
//! sights exist this steps to the first non-2D sight. Runs on every machine (sight choice is local).
[ComponentEditorProps(category: "SdKfz222", description: "Selects the iron sight as the turret's default sight")]
class SKZ_TurretIronSightDefaultComponentClass : ScriptComponentClass
{
}

class SKZ_TurretIronSightDefaultComponent : ScriptComponent
{
	protected int m_iTries;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		GetGame().GetCallqueue().CallLater(SelectIronSight, 500, true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(SelectIronSight);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void SelectIronSight()
	{
		m_iTries++;
		IEntity owner = GetOwner();
		TurretControllerComponent tc;
		if (owner)
			tc = TurretControllerComponent.Cast(owner.FindComponent(TurretControllerComponent));

		if (!tc || !tc.GetTurretComponent() || m_iTries > 60)
		{
			if (m_iTries > 60 || !owner)
				GetGame().GetCallqueue().Remove(SelectIronSight);

			return;
		}

		BaseSightsComponent sights = tc.GetCurrentSights();
		if (!sights)
			return;

		// at most one full cycle through the sights
		for (int i = 0; i < 4; i++)
		{
			if (!SCR_2DSightsComponent.Cast(tc.GetCurrentSights()))
				break;

			tc.GetTurretComponent().SwitchNextSights();
		}

		GetGame().GetCallqueue().Remove(SelectIronSight);
	}
}
