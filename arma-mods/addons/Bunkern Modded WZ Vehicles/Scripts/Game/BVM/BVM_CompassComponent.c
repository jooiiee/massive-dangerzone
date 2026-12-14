[ComponentEditorProps(category: "BunkernVehicleMods", description: "Turns the dash compass card with the vehicle heading.")]
class BVM_CompassComponentClass : ScriptComponentClass
{
}

//! Dash compass of the S1203 Rally Rebels (copy of the Jackal's JMK_CompassComponent, Bunkern Assault Vehicle Pack):
//! turns the card entity in the card slot so the vehicle's heading stands under the lubber mark. Heading from the root
//! vehicle (0 = north = world +Z, clockwise), so a compass turned towards the driver still reads the vehicle heading.
//! Purely visual, local.
class BVM_CompassComponent : ScriptComponent
{
	[Attribute("1", desc: "Rotation direction of the card (1 or -1).")]
	protected float m_fSign;

	[Attribute("Card", desc: "Slot (SlotManagerComponent) holding the card entity.")]
	protected string m_sCardSlot;

	protected IEntity m_Card;
	protected float m_fDebugHeading = -1;

	//------------------------------------------------------------------------------------------------
	//! Test hook: show a fixed heading (deg), negative = real heading.
	void SetDebugHeading(float deg)
	{
		m_fDebugHeading = deg;
	}

	//------------------------------------------------------------------------------------------------
	//! Heading shown on the card (deg).
	float GetShownHeading()
	{
		if (m_fDebugHeading >= 0)
			return m_fDebugHeading;

		IEntity root = GetOwner().GetRootParent();
		vector fwd = root.VectorToParent(vector.Forward);
		return Math.Repeat(Math.Atan2(fwd[0], fwd[2]) * Math.RAD2DEG, 360);
	}

	//------------------------------------------------------------------------------------------------
	//! The card entity (null until the slot has built it).
	IEntity GetCard()
	{
		return m_Card;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_Card)
		{
			SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
			if (!slots)
				return;

			EntitySlotInfo info = slots.GetSlotByName(m_sCardSlot);
			if (!info)
				return;

			m_Card = info.GetAttachedEntity();
			if (!m_Card)
				return;
		}

		vector mat[4];
		AxisAngleMatrix(vector.Forward, m_fSign * GetShownHeading(), mat);
		m_Card.SetLocalTransform(mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Rotation matrix about a unit axis (same as A29_VisualsComponent.AxisAngleMatrix).
	static void AxisAngleMatrix(vector axis, float deg, out vector mat[4])
	{
		float rad = deg * Math.DEG2RAD;
		float c = Math.Cos(rad);
		float s = Math.Sin(rad);
		float t = 1 - c;
		float x = axis[0], y = axis[1], z = axis[2];
		mat[0] = Vector(t * x * x + c,     t * x * y + s * z, t * x * z - s * y);
		mat[1] = Vector(t * x * y - s * z, t * y * y + c,     t * y * z + s * x);
		mat[2] = Vector(t * x * z + s * y, t * y * z - s * x, t * z * z + c);
		mat[3] = vector.Zero;
	}
}
