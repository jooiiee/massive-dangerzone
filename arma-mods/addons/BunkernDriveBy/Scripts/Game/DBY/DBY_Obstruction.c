//! Weapon obstruction off for passengers kneeling inside a roofed vehicle (cabin mode, DBY_Cabin.c).
//! The engine's obstruction test pulled the rifle back against the car interior and kept GetCanFireWeapon() false
//! (sedan run 27) even with the muzzle in the open window. Everyone else keeps the vanilla test.
modded class SCR_CharacterCommandHandlerComponent
{
	//------------------------------------------------------------------------------------------------
	override bool HandleWeaponObstruction(CharacterInputContext pInputCtx, float pDt, int pCurrentCommandID)
	{
		SCR_CharacterControllerComponent ctrl = SCR_CharacterControllerComponent.Cast(GetControllerComponent());
		if (ctrl && ctrl.DBY_SkipsObstruction())
			return false;

		return HandleWeaponObstructionDefault(pInputCtx, pDt, pCurrentCommandID);
	}

	//------------------------------------------------------------------------------------------------
	//! Grenade inside a roofed vehicle with the way out blocked (DBY_Sway.c): no throw handling at all on this machine
	//! (second guard behind the swallowed throw button).
	override bool HandleThrowing(CharacterInputContext pInputCtx, float pDt, int pCurrentCommandID)
	{
		SCR_CharacterControllerComponent ctrl = SCR_CharacterControllerComponent.Cast(GetControllerComponent());
		if (ctrl && ctrl.DBY_IsThrowBlocked())
			return false;

		return HandleThrowingDefault(pInputCtx, pDt, pCurrentCommandID);
	}

	//------------------------------------------------------------------------------------------------
	//! Requirement 26: no bipod / weapon rest in a vehicle, ever - deployment is skipped while in drive-by.
	override bool HandleWeaponDeployment(CharacterInputContext pInputCtx, float pDt, int pCurrentCommandID)
	{
		SCR_CharacterControllerComponent ctrl = SCR_CharacterControllerComponent.Cast(GetControllerComponent());
		if (ctrl && ctrl.DBY_GetVehicle())
			return false;

		return HandleWeaponDeploymentDefault(pInputCtx, pDt, pCurrentCommandID);
	}
}
