[ComponentEditorProps(category: "GameScripted/NHFR", description: "Scales its entity after it has been attached to a slot (slots reset the scale).")]
class NHFR_RopeScaleComponentClass : ScriptComponentClass
{
}

//! Fastroping's rope is 2.5 cm thick - about half a pixel at 30 m, so it flickers in and out of view.
//! The NH-90 carries a second, thicker copy of the rope mesh; entity slots reset the scale when they
//! attach an entity, so the scale is applied here once the slot has placed it.
class NHFR_RopeScaleComponent : ScriptComponent
{
	[Attribute("2.5", desc: "Uniform scale applied after the slot has attached the entity.", params: "0.1 10")]
	protected float m_fScale;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (SCR_Global.IsEditMode())
			return;

		GetGame().GetCallqueue().CallLater(ApplyScale, 100, false, owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyScale(IEntity owner)
	{
		if (!owner)
			return;

		float before = owner.GetScale();
		// children of a hierarchy are placed by their local transform: scale its axes
		vector m[4];
		owner.GetLocalTransform(m);
		for (int i = 0; i < 3; i++)
		{
			vector axis = m[i];
			axis.Normalize();
			m[i] = axis * m_fScale;
		}

		owner.SetLocalTransform(m);
		owner.Update();
		PrintFormat("[NHFR] rope scale %1 -> %2", before, owner.GetScale());
	}
}
