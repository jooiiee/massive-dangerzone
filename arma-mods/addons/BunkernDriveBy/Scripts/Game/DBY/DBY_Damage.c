//! Server rules "Allow damaging own vehicle" / "Allow friendly fire in own vehicle" (requirement 21). Both default ON
//! (= vanilla, nothing is filtered). When an admin turns one off, damage instigated by a drive-by passenger is
//! discarded if it hits the vehicle he rides in (any part of it) or its crew (seated, or another drive-by passenger of
//! that vehicle). Evaluated on the server only - it owns damage; clients never read the settings file.
class DBY_DamageRules
{
	static bool s_bLogDamage;	//!< tests: log and count damage events
	static int s_iBlocked;		//!< tests: events discarded by the rules

	//------------------------------------------------------------------------------------------------
	//! true = discard this damage on victim
	static bool Blocks(IEntity victim, BaseDamageContext ctx)
	{
		if (!victim || !ctx.instigator || !Replication.IsServer())
			return false;

		bool blocked = Evaluate(victim, ctx);
		if (blocked)
			s_iBlocked++;
		if (s_bLogDamage)
			PrintFormat("[DBY] damage event on %1: type %2 value %3 by %4 -> blocked %5", victim, typename.EnumToString(EDamageType, ctx.damageType), ctx.damageValue, ctx.instigator.GetInstigatorEntity(), blocked);
		return blocked;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Evaluate(IEntity victim, BaseDamageContext ctx)
	{
		DBY_Settings settings = DBY_Settings.Get();
		if (settings.AllowOwnVehicleDamage && settings.AllowFriendlyFireInVehicle)
			return false;

		ChimeraCharacter shooter = ChimeraCharacter.Cast(ctx.instigator.GetInstigatorEntity());
		if (!shooter || shooter == victim)
			return false;

		SCR_CharacterControllerComponent ctrl = SCR_CharacterControllerComponent.Cast(shooter.GetCharacterController());
		if (!ctrl)
			return false;

		IEntity vehicle = ctrl.DBY_GetVehicle();
		if (!vehicle)
			return false;

		ChimeraCharacter victimChar = ChimeraCharacter.Cast(victim);
		if (victimChar)
		{
			if (settings.AllowFriendlyFireInVehicle)
				return false;

			if (victimChar.GetRootParent() == vehicle)
				return true;	// seated in this vehicle

			SCR_CharacterControllerComponent victimCtrl = SCR_CharacterControllerComponent.Cast(victimChar.GetCharacterController());
			return victimCtrl && victimCtrl.DBY_GetVehicle() == vehicle;	// another drive-by passenger of it
		}

		if (settings.AllowOwnVehicleDamage)
			return false;

		return victim == vehicle || victim.GetRootParent() == vehicle;
	}
}

//------------------------------------------------------------------------------------------------
//! Vehicles and their parts (SCR_VehicleDamageManagerComponent and others on SCR_DamageManagerComponent).
modded class SCR_DamageManagerComponent
{
	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (DBY_DamageRules.Blocks(GetOwner(), damageContext))
			return true;

		return super.HijackDamageHandling(damageContext);
	}
}

//------------------------------------------------------------------------------------------------
//! Characters (their own override does not call super; armour pieces pass their damage on to the character).
modded class SCR_CharacterDamageManagerComponent
{
	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (DBY_DamageRules.Blocks(GetOwner(), damageContext))
			return true;

		return super.HijackDamageHandling(damageContext);
	}
}
