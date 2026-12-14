[ComponentEditorProps(category: "GameScripted/TDPFR", description: "Lifts a standing helicopter whose landing-gear wheels are below the ground (Game Master and spawners place the Dauphin too low).")]
class TDPFR_GroundFixComponentClass : ScriptComponentClass
{
}

//! The Dauphin's landing gear is ray-cast from only 0.5 m above each wheel, so when the helicopter is placed with
//! its wheels in the ground (Game Master placement, vehicle spawners) it cannot climb out and sits sunk in.
//! While the helicopter stands still, this checks how far each wheel is buried and lifts it out. Server only.
class TDPFR_GroundFixComponent : ScriptComponent
{
	[Attribute("v_wheel_l v_wheel_r v_ctr_wheel", desc: "Landing-gear wheel bones (space separated).")]
	protected string m_sWheelBones;

	[Attribute("0.175", desc: "Wheel radius (m).")]
	protected float m_fWheelRadius;

	[Attribute("0.3", desc: "Lift when a wheel bottom is this far below the ground (m) - more than the suspension travel.")]
	protected float m_fMaxPenetration;

	[Attribute("0.1", desc: "Wheel compression left after lifting (m), so the helicopter drops onto its wheels gently.")]
	protected float m_fRestPenetration;

	[Attribute("2", desc: "Check interval (s).")]
	protected float m_fInterval;

	protected ref array<TNodeId> m_aBones = {};
	protected int m_iLifts;
	protected float m_fLiftWindowStart;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (SCR_Global.IsEditMode())
			return;

		GetGame().GetCallqueue().CallLater(Check, m_fInterval * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(Check);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected bool InitBones(IEntity owner)
	{
		if (!m_aBones.IsEmpty())
			return true;

		Animation anim = owner.GetAnimation();
		if (!anim)
			return false;

		array<string> boneNames = {};
		anim.GetBoneNames(boneNames);
		array<string> wanted = {};
		m_sWheelBones.Split(" ", wanted, true);
		foreach (string name : wanted)
		{
			if (boneNames.Contains(name))
				m_aBones.Insert(anim.GetBoneIndex(name));
		}

		return !m_aBones.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! How far the lowest wheel bottom is below the ground under it (m), negative if all wheels are clear.
	float GetWheelPenetration()
	{
		IEntity owner = GetOwner();
		if (!owner || !InitBones(owner))
			return -1;

		array<IEntity> exclude = {owner};
		IEntity child = owner.GetChildren();
		while (child)
		{
			exclude.Insert(child);
			child = child.GetSibling();
		}

		Animation anim = owner.GetAnimation();
		BaseWorld world = owner.GetWorld();
		float worst = -100;
		foreach (TNodeId bone : m_aBones)
		{
			vector m[4];
			anim.GetBoneMatrix(bone, m);
			vector wheel = owner.CoordToParent(m[3]);
			float bottom = wheel[1] - m_fWheelRadius;

			TraceParam tp = new TraceParam();
			tp.Start = wheel + vector.Up * 3;
			tp.End = wheel - vector.Up * 5;
			tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			tp.ExcludeArray = exclude;
			float frac = world.TraceMove(tp, null);
			if (frac >= 1)
				continue;

			float ground = tp.Start[1] + frac * (tp.End[1] - tp.Start[1]);
			worst = Math.Max(worst, ground - bottom);
		}

		return worst;
	}

	//------------------------------------------------------------------------------------------------
	protected void Check()
	{
		IEntity owner = GetOwner();
		if (!owner || !Replication.IsServer())
			return;

		Physics physics = owner.GetPhysics();
		if (!physics || physics.GetVelocity().LengthSq() > 0.25)
			return;

		float penetration = GetWheelPenetration();
		if (penetration < m_fMaxPenetration)
			return;

		// never fight something that keeps pushing it down: at most 3 lifts per minute
		float now = owner.GetWorld().GetWorldTime() * 0.001;
		if (now - m_fLiftWindowStart > 60)
		{
			m_fLiftWindowStart = now;
			m_iLifts = 0;
		}

		if (m_iLifts >= 3)
			return;

		m_iLifts++;
		vector tm[4];
		owner.GetWorldTransform(tm);
		tm[3] = tm[3] + vector.Up * (penetration - m_fRestPenetration);
		owner.SetWorldTransform(tm);
		physics.SetVelocity(vector.Zero);
		physics.SetAngularVelocity(vector.Zero);
		PrintFormat("[TDPFR] %1 was %2 m below the ground, lifted onto its wheels", owner, penetration.ToString(4, 2));
	}
}
