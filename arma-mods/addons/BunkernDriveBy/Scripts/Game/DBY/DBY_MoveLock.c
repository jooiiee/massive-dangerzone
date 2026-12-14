//! No walking in the firing position (user 2026-10-18: "Moving/walking while being in drive by mode causes issues").
//! He kneels at his seat: walking, jumping and stance changes are dropped on the owner before the controls are
//! applied (the owner's input is what the server receives), and he is kept crouched. Aim, fire, reload, lean, U and
//! the get-out key are untouched.
modded class SCR_CharacterControllerComponent
{
	protected float m_fDBY_NextCrouchFix;

	//------------------------------------------------------------------------------------------------
	protected void DBY_LockMovement()
	{
		if (!m_bDBY_LocalFiring)
			return;

		CharacterInputContext ctx = GetInputContext();
		if (!ctx)
			return;

		ctx.SetMovement(0, vector.Zero);
		ctx.SetJump(0);

		// keep the kneeling pose (stance keys would stand him up on the seat or lay him down across it)
		float now = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (GetStance() != ECharacterStance.CROUCH && now >= m_fDBY_NextCrouchFix)
		{
			m_fDBY_NextCrouchFix = now + 0.75;
			SetStanceChange(ECharacterStanceChange.STANCECHANGE_TOCROUCH);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
		super.OnPrepareControls(owner, am, dt, player);
		DBY_LockMovement();
	}

	//------------------------------------------------------------------------------------------------
	protected override void OnApplyControls(IEntity owner, float timeSlice)
	{
		DBY_LockMovement();
		super.OnApplyControls(owner, timeSlice);
	}
}
