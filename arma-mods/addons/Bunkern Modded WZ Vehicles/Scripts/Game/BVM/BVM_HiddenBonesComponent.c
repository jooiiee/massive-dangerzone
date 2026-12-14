//! Hides parts of a vehicle model by shrinking their bones to (almost) nothing, together with everything skinned
//! to them and their child bones. Visual only (every frame, not on dedicated servers): collision is not changed.
//! S1203 Rally Rebel No-Tail: the rear liftgate (v_door_rear) and its gas struts - the model has no separate door part.
[ComponentEditorProps(category: "GameScripted/BVM", description: "Hides model parts by scaling their bones to zero (visual only).")]
class BVM_HiddenBonesComponentClass : ScriptComponentClass
{
}

class BVM_HiddenBonesComponent : ScriptComponent
{
	[Attribute("", desc: "Bones to hide (with their child bones and everything skinned to them).")]
	protected ref array<string> m_aBones;

	protected ref array<int> m_aBoneIds = {};
	protected VObject m_ResolvedFor;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (System.IsConsoleApp())
			return;

		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	//! Bone ids belong to the current model; the wreck model has other bones (re-resolved when the model changes).
	protected void ResolveBones(IEntity owner, Animation anim)
	{
		m_ResolvedFor = owner.GetVObject();
		m_aBoneIds.Clear();
		if (!m_aBones)
			return;

		array<string> names = {};
		anim.GetBoneNames(names);
		foreach (string bone : m_aBones)
		{
			if (names.Contains(bone))
				m_aBoneIds.Insert(anim.GetBoneIndex(bone));
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		Animation anim = owner.GetAnimation();
		if (!anim)
			return;

		if (owner.GetVObject() != m_ResolvedFor)
			ResolveBones(owner, anim);

		foreach (int id : m_aBoneIds)
			anim.SetBone(owner, id, vector.Zero, vector.Zero, 0.001);
	}

	//------------------------------------------------------------------------------------------------
	//! Number of bones found in the current model (test aid).
	int GetHiddenBoneCount()
	{
		return m_aBoneIds.Count();
	}
}
