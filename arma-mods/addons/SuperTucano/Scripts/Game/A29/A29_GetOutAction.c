//! Get-out for both A-29 seats: an engine teleport exit straight onto the wing (GetOutVehicle_NoDoor to a point on
//! the solid inner wing, facing outboard) instead of the animated one. The UH-1H get-out animation ends at ground level
//! under the low wing; lifting the character onto the wing afterwards (A29_SystemsComponent.UpdateWingExits) fought
//! the animation and the network position in multiplayer - feet in the wing, bouncing up and down (DEV server 0.0.5,
//! FIXLIST #39). The door teleport exit (EGetOutType.TELEPORT) ignored the doors' ExitPositionInfo and put the pilot at
//! the wing leading edge (x -1.1, z 0.6), where the character falls through a gap in the collider (tests 2026-10-13).
class A29_GetOutAction : SCR_GetOutAction
{
	[Attribute("-1.4 1.6 0.35", UIWidgets.EditBox, "Exit point on the wing (aircraft model space); the character faces outboard (left). Pilot -1.4 1.6 0.35, rear seat -1.45 1.6 -0.4: both on the solid inner wing.")]
	protected vector m_vWingExit;

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity)
			return;

		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller && controller.IsUnconscious())
			return;

		if (!GetCompartmentSlot())
			return;

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (!compartmentAccess)
			return;

		// facing left out of the cockpit: the character's right points to the aircraft's nose
		vector target[4];
		target[0] = pOwnerEntity.VectorToParent(vector.Forward);
		target[1] = pOwnerEntity.VectorToParent(vector.Up);
		target[2] = pOwnerEntity.VectorToParent(vector.Right) * -1;
		target[3] = pOwnerEntity.CoordToParent(m_vWingExit);

		// no super call: SCR_GetOutAction.PerformAction would start the animated get-out
		compartmentAccess.GetOutVehicle_NoDoor(target, false, false);
	}
}
