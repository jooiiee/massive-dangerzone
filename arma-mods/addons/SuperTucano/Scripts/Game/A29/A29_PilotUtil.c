//! Framework-free helpers about who flies an A-29.
class A29_PilotUtil
{
	//------------------------------------------------------------------------------------------------
	//! True when the local player's character sits in the vehicle's piloting seat.
	static bool IsLocalPilot(IEntity vehicle)
	{
		if (!vehicle)
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character)
			return false;

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return false;

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot || slot.GetOwner().GetRootParent() != vehicle)
			return false;

		return IsPilotSlot(slot);
	}

	//------------------------------------------------------------------------------------------------
	//! The front seat flies. Aviation Toolkit identifies it by the unique name "pilot" (the rear seat is "copilot");
	//! without a vehicle controller BaseCompartmentSlot.IsPiloting() is not reliable.
	static bool IsPilotSlot(BaseCompartmentSlot slot)
	{
		return slot && slot.GetType() == ECompartmentType.PILOT && slot.GetCompartmentUniqueName() == "pilot";
	}

	//------------------------------------------------------------------------------------------------
	//! Height of the origin above the terrain or the sea, whichever is higher (m).
	static float GetAltitudeAGL(IEntity vehicle)
	{
		if (!vehicle || !vehicle.GetWorld())
			return 0;

		vector pos = vehicle.GetOrigin();
		float ground = vehicle.GetWorld().GetSurfaceY(pos[0], pos[2]);
		return pos[1] - Math.Max(ground, 0);
	}
}
