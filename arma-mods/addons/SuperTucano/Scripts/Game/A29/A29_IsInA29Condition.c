//! Control-hint condition: the player is in an A-29 Super Tucano (used by the A-29 entries in
//! Configs/ControlHints/AvailableActions.conf).
[BaseContainerProps()]
class A29_IsInA29Condition : SCR_AvailableActionCondition
{
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		IEntity vehicle = data.GetCurrentVehicle();
		return GetReturnResult(vehicle && vehicle.FindComponent(A29_SystemsComponent));
	}
}

//! Control-hint condition: the A-29's engine switch is on. Replaces the vanilla SCR_VehicleEngineOnCondition, which
//! asks a car/helicopter controller - the Aviation Toolkit aircraft has none, so it always read "off".
[BaseContainerProps()]
class A29_EngineOnCondition : SCR_AvailableActionCondition
{
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		IEntity vehicle = data.GetCurrentVehicle();
		if (!vehicle)
			return GetReturnResult(false);

		A29_SystemsComponent systems = A29_SystemsComponent.Cast(vehicle.FindComponent(A29_SystemsComponent));
		return GetReturnResult(systems && systems.IsEngineOn());
	}
}

//! Control-hint condition: the A-29 has weight on its wheels (flight model gear). Replaces the vanilla
//! SCR_VehicleHasAnyGroundContactCondition, which reads the wheel simulation the aircraft no longer has.
[BaseContainerProps()]
class A29_OnGroundCondition : SCR_AvailableActionCondition
{
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		IEntity vehicle = data.GetCurrentVehicle();
		if (!vehicle)
			return GetReturnResult(false);

		A29_SystemsComponent systems = A29_SystemsComponent.Cast(vehicle.FindComponent(A29_SystemsComponent));
		return GetReturnResult(systems && systems.HasWeightOnWheels());
	}
}
