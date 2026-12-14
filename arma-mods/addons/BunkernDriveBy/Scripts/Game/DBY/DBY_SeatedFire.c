//! Drive-by prototype, step 1: the passenger stays in the vanilla seat and the normal character weapon path is fed
//! every frame (raise, ADS, trigger, throw, optional aim). No input bindings and no replication yet - this only
//! answers whether a seated character can raise, aim and fire a handheld weapon at all. Driven by DBY_AutoTest.
modded class SCR_CharacterControllerComponent
{
	protected bool m_bDBY_Active;
	protected bool m_bDBY_Fire;
	protected bool m_bDBY_ADS;
	protected bool m_bDBY_Throw;
	protected bool m_bDBY_AimOverride;
	protected vector m_vDBY_Aim;		//!< aiming angles in radians (heading, pitch, 0), as CharacterInputContext uses

	//------------------------------------------------------------------------------------------------
	void DBY_SetActive(bool active)
	{
		m_bDBY_Active = active;
		if (active)
			return;

		m_bDBY_Fire = false;
		m_bDBY_ADS = false;
		m_bDBY_Throw = false;
		m_bDBY_AimOverride = false;
		SetFireWeaponWanted(false);
		SetWeaponADS(false);
		SetWeaponRaised(false);
		CharacterInputContext ctx = GetInputContext();
		if (ctx)
		{
			ctx.SetWeaponPullTrigger(false);
			ctx.SetWeaponADS(false);
			ctx.SetRaiseWeapon(false);
			ctx.SetThrow(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	bool DBY_IsActive()
	{
		return m_bDBY_Active;
	}

	//------------------------------------------------------------------------------------------------
	void DBY_SetFire(bool fire)
	{
		m_bDBY_Fire = fire;
		if (fire)
		{
			SetSafety(false, false);	// as vanilla scripted firing does (CharacterCinematicTrack)
			return;
		}

		SetFireWeaponWanted(false);
		if (GetInputContext())
			GetInputContext().SetWeaponPullTrigger(false);
	}

	//------------------------------------------------------------------------------------------------
	void DBY_SetADS(bool ads)
	{
		m_bDBY_ADS = ads;
		if (ads)
			return;

		SetWeaponADS(false);
		if (GetInputContext())
			GetInputContext().SetWeaponADS(false);
	}

	//------------------------------------------------------------------------------------------------
	void DBY_SetThrow(bool throwing)
	{
		m_bDBY_Throw = throwing;
		if (!throwing && GetInputContext())
			GetInputContext().SetThrow(false);
	}

	//------------------------------------------------------------------------------------------------
	void DBY_SetAim(bool enabled, vector anglesRad)
	{
		m_bDBY_AimOverride = enabled;
		m_vDBY_Aim = anglesRad;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		super.OnPrepareControls(owner, am, dt, player);
		if (m_bDBY_Active)
			DBY_Apply();
	}

	//------------------------------------------------------------------------------------------------
	protected override void OnApplyControls(IEntity owner, float timeSlice)
	{
		super.OnApplyControls(owner, timeSlice);
		if (m_bDBY_Active)
			DBY_Apply();
	}

	//------------------------------------------------------------------------------------------------
	//! Both layers on purpose (prototype): the controller setters and the input context the native code reads.
	//! Only pushes what is wanted (never a forced "false"), so the player's own fire/ADS input still works.
	protected void DBY_Apply()
	{
		SetDisableWeaponControls(false);
		SetWeaponRaised(true);
		if (m_bDBY_ADS)
			SetWeaponADS(true);
		if (m_bDBY_Fire)
			SetFireWeaponWanted(true);

		CharacterInputContext ctx = GetInputContext();
		if (ctx)
		{
			ctx.SetRaiseWeapon(true);
			if (m_bDBY_ADS)
				ctx.SetWeaponADS(true);
			if (m_bDBY_Fire)
				ctx.SetWeaponPullTrigger(true);
			if (m_bDBY_Throw)
				ctx.SetThrow(true);
			if (m_bDBY_AimOverride)
				ctx.SetAimingAngles(m_vDBY_Aim);
		}

		BaseWeaponManagerComponent weapons = GetWeaponManagerComponent();
		if (weapons)
			weapons.SetVisibleCurrentWeapon(true);
	}
}
