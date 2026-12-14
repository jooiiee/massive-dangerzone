//! DCL-120 range dial. The sight has four SightsRanges (25 / 400 / 800 / 1200 m, chosen with the normal zeroing keys).
//! For the selected range this component
//!  - turns the dial bone so the matching spoke (or, at 25 m, the empty gap) faces the shooter, and
//!  - lowers the collimator reticle by the angle the CURRENT weapon and ammo need at that range
//!    (vanilla ballistic table + the sight's height above the bore), so the dot is right on every gun.
//! Visual and local only (not replicated): every machine shows its own dial; only the shooter's reticle matters.
[ComponentEditorProps(category: "GameScripted/Weapon/Sights", description: "DCL-120: dial animation and per-weapon reticle drop for the selected sight range.")]
class DCL_RangeDialComponentClass : ScriptComponentClass
{
}

class DCL_RangeDialComponent : ScriptComponent
{
	[Attribute("sk_dial", desc: "Bone of the rotating dial (axis = model X)")]
	protected string m_sDialBone;

	[Attribute(desc: "Distances of the SightsRanges entries, same order (default 25 400 800 1200)")]
	protected ref array<float> m_aRanges;

	[Attribute(desc: "Dial angle per range (deg, Blender sense: the spoke/gap at this model angle faces the shooter; default -67.5 0 135 225)")]
	protected ref array<float> m_aDialAngles;

	[Attribute("-1", desc: "Dial angle sign in game (Blender -> Enfusion axes swap reverses rotations)")]
	protected float m_fDialSign;

	[Attribute("360", desc: "Dial turn speed, deg/s")]
	protected float m_fDialSpeed;

	[Attribute("-1", desc: "Reticle correction sign: SetVerticalAngularCorrection(+) moves the reticle UP (game test 1), the drop needs it down")]
	protected float m_fCorrectionSign;

	[Attribute("90", desc: "Largest correction in mils (keeps the dot inside the window; guns that cannot reach the range stop here)")]
	protected float m_fMaxCorrectionMils;

	[Attribute("1018.592", desc: "Correction units per radian. SetVerticalAngularCorrection works in NATO mils (6400 per circle): calibration 2026-10-14, 90 units = 88.1 mrad at vFOV 51 deg")]
	protected float m_fMilsPerRadian;

	[Attribute("0.08", desc: "Sight height above the bore when the weapon has no muzzle bone (m)")]
	protected float m_fFallbackSightHeight;

	[Attribute("0.25", desc: "Seconds between ballistic updates while nothing changes")]
	protected float m_fUpdateInterval;

	protected BaseCollimatorSightsComponent m_Sights;
	protected int m_iDialBone = -1;
	protected bool m_bDialResolved;
	protected float m_fDialCurrent;
	protected int m_iRangeIndex = -1;
	protected float m_fTimer;
	protected float m_fCorrectionMils;
	protected float m_fLastHeight;
	protected float m_fLastSightHeight;
	protected IEntity m_LastWeapon;
	protected bool m_bTestOverride;
	protected float m_fTestOverrideMils;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Sights = BaseCollimatorSightsComponent.Cast(owner.FindComponent(BaseCollimatorSightsComponent));
		if (!m_aRanges || m_aRanges.IsEmpty())
			m_aRanges = {25, 400, 800, 1200};

		if (!m_aDialAngles || m_aDialAngles.IsEmpty())
			m_aDialAngles = {-67.5, 0, 135, 225};

		if (System.IsConsoleApp())
			return;

		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	//! \return index into m_aRanges of the selected sight range (0 = 25 m when nothing is selected)
	int GetRangeIndex()
	{
		if (!m_Sights || !m_aRanges)
			return 0;

		float dist = GetSelectedDistance();
		int best = 0;
		float bestDiff = float.MAX;
		foreach (int i, float r : m_aRanges)
		{
			float d = Math.AbsFloat(r - dist);
			if (d < bestDiff)
			{
				bestDiff = d;
				best = i;
			}
		}

		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! \return selected distance (m). The weapon's zeroing (what the HUD shows) while this sight is the weapon's
	//! active sight: the zeroing keys change it, but the sight's own GetCurrentSightsRange did not follow them
	//! (DEV server 2026-10-14: HUD 25 > 1200, dial and dot unchanged). Falls back to the sight's range.
	float GetSelectedDistance()
	{
		IEntity weapon = GetOwner().GetParent();
		if (weapon)
		{
			BaseWeaponComponent wc = BaseWeaponComponent.Cast(weapon.FindComponent(BaseWeaponComponent));
			if (wc && wc.GetSights() == m_Sights)
			{
				float zeroing = wc.GetCurrentSightsZeroing();
				if (zeroing > 0)
					return zeroing;
			}
		}

		return m_Sights.GetCurrentSightsRange()[1];
	}

	//------------------------------------------------------------------------------------------------
	//! test aids
	float GetCorrectionMils()
	{
		return m_fCorrectionMils;
	}

	float GetLastAimHeight()
	{
		return m_fLastHeight;
	}

	float GetLastSightHeight()
	{
		return m_fLastSightHeight;
	}

	float GetDialAngle()
	{
		return m_fDialCurrent;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		int idx = GetRangeIndex();
		IEntity weapon = owner.GetParent();
		bool changed = idx != m_iRangeIndex || weapon != m_LastWeapon;
		if (idx != m_iRangeIndex && m_iRangeIndex != -1 && m_Sights)
			PrintFormat("[DCL] range %1 m -> index %2 (sight range %3 m)", GetSelectedDistance(), idx, m_Sights.GetCurrentSightsRange()[1]);

		m_iRangeIndex = idx;
		m_LastWeapon = weapon;

		UpdateDial(owner, idx, timeSlice);

		m_fTimer -= timeSlice;
		if (changed || m_fTimer <= 0)
		{
			m_fTimer = m_fUpdateInterval;
			UpdateCorrection(owner, weapon, idx);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateDial(IEntity owner, int idx, float timeSlice)
	{
		Animation anim = owner.GetAnimation();
		if (!anim)
			return;

		if (!m_bDialResolved)
		{
			m_bDialResolved = true;
			array<string> names = {};
			anim.GetBoneNames(names);
			if (names.Contains(m_sDialBone))
				m_iDialBone = anim.GetBoneIndex(m_sDialBone);
		}

		if (m_iDialBone == -1 || !m_aDialAngles || !m_aDialAngles.IsIndexValid(idx))
			return;

		float target = m_aDialAngles[idx];
		float step = m_fDialSpeed * timeSlice;
		if (Math.AbsFloat(target - m_fDialCurrent) <= step)
			m_fDialCurrent = target;
		else if (target > m_fDialCurrent)
			m_fDialCurrent += step;
		else
			m_fDialCurrent -= step;

		vector mat[4];
		AxisAngleMatrix(vector.Right, m_fDialSign * m_fDialCurrent, mat);
		anim.SetBoneMatrix(owner, m_iDialBone, mat);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateCorrection(IEntity owner, IEntity weapon, int idx)
	{
		if (!m_Sights)
			return;

		float mils;
		if (weapon && m_aRanges && m_aRanges.IsIndexValid(idx))
		{
			BaseWeaponComponent wc = BaseWeaponComponent.Cast(weapon.FindComponent(BaseWeaponComponent));
			BaseMuzzleComponent muzzle;
			if (wc)
				muzzle = wc.GetCurrentMuzzle();

			if (muzzle)
			{
				float range = m_aRanges[idx];
				float time;
				float height = BallisticTable.GetAimHeightOfNextProjectile(range, time, muzzle, true);
				float sightHeight = SightHeightAboveBore(owner, weapon);
				m_fLastHeight = height;
				m_fLastSightHeight = sightHeight;
				mils = Math.Min(Math.Atan2(height + sightHeight, range) * m_fMilsPerRadian, m_fMaxCorrectionMils);
			}
		}

		if (m_bTestOverride)
			mils = m_fTestOverrideMils;

		m_fCorrectionMils = mils;
		m_Sights.SetVerticalAngularCorrection(m_fCorrectionSign * mils);
	}

	//------------------------------------------------------------------------------------------------
	//! Test aid (calibration of the correction unit): apply a fixed correction instead of the ballistic one.
	void SetTestCorrectionOverride(bool enabled, float mils)
	{
		m_bTestOverride = enabled;
		m_fTestOverrideMils = mils;
		m_fTimer = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Vertical distance (weapon space) from the bore (muzzle bone) up to the sight line.
	protected float SightHeightAboveBore(IEntity owner, IEntity weapon)
	{
		vector sightMat[4];
		if (!m_Sights.GetSightsTransform(sightMat, false))
			return m_fFallbackSightHeight;

		vector sightLocal = weapon.CoordToLocal(sightMat[3]);
		Animation anim = weapon.GetAnimation();
		if (!anim)
			return m_fFallbackSightHeight;

		array<string> names = {};
		anim.GetBoneNames(names);
		array<string> muzzleBones = {"barrel_muzzle", "w_barrel_muzzle", "muzzle", "barrel_chamber"};
		foreach (string bone : muzzleBones)
		{
			if (!names.Contains(bone))
				continue;

			vector boneMat[4];
			if (anim.GetBoneMatrix(anim.GetBoneIndex(bone), boneMat))
				return sightLocal[1] - boneMat[3][1];
		}

		return m_fFallbackSightHeight;
	}

	//------------------------------------------------------------------------------------------------
	static void AxisAngleMatrix(vector axis, float deg, out vector mat[4])
	{
		float rad = deg * Math.DEG2RAD;
		float c = Math.Cos(rad);
		float s = Math.Sin(rad);
		float t = 1 - c;
		float x = axis[0];
		float y = axis[1];
		float z = axis[2];
		mat[0] = Vector(t * x * x + c, t * x * y + s * z, t * x * z - s * y);
		mat[1] = Vector(t * x * y - s * z, t * y * y + c, t * y * z + s * x);
		mat[2] = Vector(t * x * z + s * y, t * y * z - s * x, t * z * z + c);
		mat[3] = vector.Zero;
	}
}
