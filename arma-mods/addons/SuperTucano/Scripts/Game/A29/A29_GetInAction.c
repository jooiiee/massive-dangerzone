//! Get-in for both A-29 seats: straight into the seat (engine teleport get-in) instead of the animated one. The UH-1H
//! get-in animation does not fit the A-29's low canopy: half way through, the player sat on top of the cockpit / nose
//! before dropping into the seat (user, DEV server 0.0.6, FIXLIST #44). Matches A29_GetOutAction (teleport exit).
class A29_GetInAction : SCR_GetInUserAction
{
	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
			return;

		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (controller && controller.IsLoitering())
			return;

		BaseCompartmentSlot targetCompartment = GetCompartmentSlot();
		if (!targetCompartment)
			return;

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess)
			return;

		// no super call: SCR_GetInUserAction.PerformAction would start the animated get-in
		compartmentAccess.GetInVehicle(pOwnerEntity, targetCompartment, true, GetRelevantDoorIndex(pUserEntity), ECloseDoorAfterActions.RETURN_TO_PREVIOUS_STATE, false);
	}
}
