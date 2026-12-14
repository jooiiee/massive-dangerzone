//! Owner side while in the firing position:
//!  - accuracy from vehicle movement (requirement 25): instability from the vehicle's measured acceleration in its own
//!    frame (sideways x1.0, fore/aft x0.5, vertical x1.5, in g), rotation rate and a small speed term; rises fast
//!    (~0.1 s), settles slowly (~0.5 s); applied as extra aim wander through the player's aim input (he can fight it),
//!    scaled by the server's AccuracyPenalty (0 = off).
//!  - weapon categories (requirement 21): a weapon of a category the server does not allow is holstered.
modded class SCR_CharacterControllerComponent
{
	protected const float DBY_SWAY_DEG = 1.2;		//!< wander amplitude at instability 1 (about 1 g sideways)
	protected const float DBY_RISE_TIME = 0.1;
	protected const float DBY_SETTLE_TIME = 0.5;
	protected const float DBY_THROW_CLEARANCE = 2.0;	//!< free path needed for a grenade throw inside a roofed vehicle

	protected vector m_vDBY_PrevVel;
	protected bool m_bDBY_HaveVel;
	protected float m_fDBY_Instability;
	protected float m_fDBY_SwayTime;
	protected vector m_vDBY_SwayPrev;
	protected float m_fDBY_NextWeaponCheck;
	protected float m_fDBY_LastThrowBlock = -10;	//!< world time (s) of the last grenade block try
	protected float m_fDBY_LastThrowHint = -10;
	protected bool m_bDBY_ThrowBlocked;		//!< owner: grenade in hand, own vehicle in the way of a throw
	protected string m_sDBY_ThrowHit;		//!< owner: collider that blocked the last throw check (log)

	//------------------------------------------------------------------------------------------------
	//! Owner: throwing is blocked right now (input context DBY_NoThrowContext + HandleThrowing skip).
	bool DBY_IsThrowBlocked()
	{
		return m_bDBY_ThrowBlocked;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: current instability (0 = steady, 1 = about 1 g sideways) - tests and tuning.
	float DBY_GetInstability()
	{
		return m_fDBY_Instability;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		super.OnPrepareControls(owner, am, dt, player);
		if (!m_bDBY_LocalFiring || !m_DBY_Vehicle || dt <= 0)
		{
			m_bDBY_ThrowBlocked = false;
			m_bDBY_HaveVel = false;
			m_fDBY_Instability = 0;
			m_vDBY_SwayPrev = vector.Zero;
			return;
		}

		DBY_UpdateInstability(dt);
		DBY_ApplySway(dt);
		DBY_BlockCabinThrow();

		m_fDBY_NextWeaponCheck -= dt;
		if (m_fDBY_NextWeaponCheck <= 0)
		{
			m_fDBY_NextWeaponCheck = 0.25;
			DBY_CheckWeaponCategory();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DBY_UpdateInstability(float dt)
	{
		Physics phys = m_DBY_Vehicle.GetPhysics();
		if (!phys)
			return;

		vector vel = phys.GetVelocity();
		if (!m_bDBY_HaveVel)
		{
			m_vDBY_PrevVel = vel;
			m_bDBY_HaveVel = true;
			return;
		}

		vector accel = m_DBY_Vehicle.VectorToLocal((vel - m_vDBY_PrevVel) / dt);
		m_vDBY_PrevVel = vel;
		vector omega = m_DBY_Vehicle.VectorToLocal(phys.GetAngularVelocity());

		float raw = Math.AbsFloat(accel[0]) / 9.81 * 1.0 + Math.AbsFloat(accel[2]) / 9.81 * 0.5 + Math.AbsFloat(accel[1]) / 9.81 * 1.5;
		raw += omega.Length() * 0.35 + vel.Length() * 0.004;
		// run 48 (M151): straight 40 km/h ~0.1, accelerating ~0.5, hard slalom (1.2 g, 70 deg/s) up to 2.0, hard brake
		// ~1.4 - capped at 1.5 = 1.8 deg wander (requirement 25: full = ~1.5-2 deg)
		raw = Math.Clamp(raw, 0, 1.5);

		float tau = DBY_SETTLE_TIME;
		if (raw > m_fDBY_Instability)
			tau = DBY_RISE_TIME;
		m_fDBY_Instability += (raw - m_fDBY_Instability) * Math.Min(1, dt / tau);
	}

	//------------------------------------------------------------------------------------------------
	//! Smooth wander (two sines per axis, x = yaw, y = pitch, degrees) fed in as the per-frame change.
	protected void DBY_ApplySway(float dt)
	{
		m_fDBY_SwayTime += dt;
		float amp = m_fDBY_Instability * DBY_SWAY_DEG * m_fDBY_AccuracyPenalty;
		float t = m_fDBY_SwayTime;
		vector sway = Vector(amp * (Math.Sin(t * 1.3) * 0.6 + Math.Sin(t * 3.1 + 1.7) * 0.4),
			amp * (Math.Sin(t * 1.7 + 0.5) * 0.6 + Math.Sin(t * 4.3 + 2.3) * 0.4), 0);

		CharacterInputContext ctx = GetInputContext();
		if (ctx)
			ctx.SetAimChange(ctx.GetAimChange() + sway - m_vDBY_SwayPrev);
		m_vDBY_SwayPrev = sway;
	}

	//------------------------------------------------------------------------------------------------
	//! Grenades inside a roofed vehicle (user 2026-10-17: "block it for now"; then "players can open the doors" of the
	//! UH-1H): a closed car's body/doors/glass are solid for a grenade (released inside it drops on the floor and kills
	//! the thrower, rpgsedan runs). So a throw only happens when the way out is clear: from his eye along his aim, nothing
	//! of his own vehicle within DBY_THROW_CLEARANCE (open door, open side). Otherwise the throw is cancelled (not
	//! released) every frame and a hint tells him to aim out of an opening. He may keep the grenade in his hand.
	protected void DBY_BlockCabinThrow()
	{
		m_bDBY_ThrowBlocked = false;
		if (!DBY_SkipsObstruction())
			return;

		BaseWeaponManagerComponent wm = GetWeaponManagerComponent();
		if (!wm)
			return;

		BaseWeaponComponent weapon = wm.GetCurrentWeapon();
		if (!weapon || DBY_Settings.WeaponBit(weapon.GetWeaponType()) != 8)
			return;

		if (DBY_ThrowPathClear(weapon.GetOwner()))
			return;

		// heli run 6: cancelling an already pressed throw left the pin pulled - the grenade went off in his hand. So the
		// press itself must never arrive: DBY_NoThrowContext swallows the throw button (owner input, never reaches the
		// server) and HandleThrowing is skipped (DBY_Obstruction.c)
		m_bDBY_ThrowBlocked = true;

		float now = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (now - m_fDBY_LastThrowHint >= 3)
		{
			m_fDBY_LastThrowHint = now;
			PrintFormat("[DBY] %1 throw held back: own vehicle in the way (%2)", GetOwner(), m_sDBY_ThrowHit);
			DBY_RpcDo_Hint("No room to throw here - aim out of an open door or window.");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: is the first DBY_THROW_CLEARANCE m from his eye along his aim free of his own vehicle?
	protected bool DBY_ThrowPathClear(IEntity grenade)
	{
		CharacterAimingComponent aiming = GetAimingComponent();
		CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
		if (!aiming || !cam || !m_DBY_Vehicle)
			return false;

		vector cm[4];
		cam.GetWorldTransform(cm);
		vector dir = aiming.GetAimingDirectionWorld();
		array<IEntity> excluded = {GetOwner(), grenade};	// ExcludeArray is a weak ref - keep the array alive here
		TraceParam tp = new TraceParam();
		tp.Start = cm[3];
		tp.End = cm[3] + dir * DBY_THROW_CLEARANCE;
		tp.Flags = TraceFlags.ENTS;
		tp.LayerMask = -1;
		tp.ExcludeArray = excluded;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		if (!tp.TraceEnt)
			return true;

		m_sDBY_ThrowHit = string.Format("'%1' at %2 m from %3 dir %4", tp.ColliderName, (frac * DBY_THROW_CLEARANCE).ToString(4, 2),
			m_DBY_Vehicle.CoordToLocal(cm[3]), m_DBY_Vehicle.VectorToLocal(dir));
		return tp.TraceEnt != m_DBY_Vehicle && tp.TraceEnt.GetRootParent() != m_DBY_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	protected bool DBY_SelectNonThrowable(BaseWeaponManagerComponent wm)
	{
		array<WeaponSlotComponent> slots = {};
		wm.GetWeaponsSlots(slots);
		foreach (WeaponSlotComponent slot : slots)
		{
			IEntity e = slot.GetWeaponEntity();
			if (!e)
				continue;

			BaseWeaponComponent w = BaseWeaponComponent.Cast(e.FindComponent(BaseWeaponComponent));
			if (w && DBY_Settings.WeaponBit(w.GetWeaponType()) != 8 && (DBY_Settings.WeaponBit(w.GetWeaponType()) & m_iDBY_WeaponMask))
				return SelectWeapon(w);
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void DBY_CheckWeaponCategory()
	{
		if (m_iDBY_WeaponMask == 15)
			return;

		BaseWeaponManagerComponent wm = GetWeaponManagerComponent();
		if (!wm)
			return;

		BaseWeaponComponent weapon = wm.GetCurrentWeapon();
		if (!weapon || (DBY_Settings.WeaponBit(weapon.GetWeaponType()) & m_iDBY_WeaponMask))
			return;

		SelectWeapon(null);
		DBY_RpcDo_Hint("This weapon type is not allowed for drive-by on this server.");
	}
}
