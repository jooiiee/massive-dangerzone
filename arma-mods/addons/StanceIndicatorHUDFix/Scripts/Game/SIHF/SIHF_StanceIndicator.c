//! Stance Indicator HUD Fix: keeps the Stance Indicator HUD (596CF2E9A8058DBD) on screen all the time.
//! The original fades the panel out 2 s after the last stance/speed change; here the opacity stays at 1.
//! Position and look come unchanged from the original layout (right edge of the screen, above the weapon info).
modded class SCR_StanceIndicator
{
	//! last started indicator, read by the test harness
	static SCR_StanceIndicator s_SIHF_Instance;

	//------------------------------------------------------------------------------------------------
	override void DisplayStartDraw(IEntity owner)
	{
		super.DisplayStartDraw(owner);

		// no fade: Lerp with speed 0 keeps the opacity where it is (1.0)
		m_fFadeOutSpeed = 0;
		s_SIHF_Instance = this;
	}

	//------------------------------------------------------------------------------------------------
	override void DisplayStopDraw(IEntity owner)
	{
		if (s_SIHF_Instance == this)
			s_SIHF_Instance = null;

		super.DisplayStopDraw(owner);
	}

	//------------------------------------------------------------------------------------------------
	override void DisplayUpdate(IEntity owner, float timeSlice)
	{
		super.DisplayUpdate(owner, timeSlice);

		m_fTargetOpacity = 1.0;
		m_fOpacity = 1.0;

		Widget root = GetRootWidget();
		if (root)
			root.SetOpacity(1.0);
	}

	//------------------------------------------------------------------------------------------------
	//! current opacity of the panel (-1 = no widget)
	float SIHF_GetOpacity()
	{
		Widget root = GetRootWidget();
		if (!root)
			return -1;

		return root.GetOpacity();
	}

	//------------------------------------------------------------------------------------------------
	//! true if the panel's root widget exists and is not hidden
	bool SIHF_IsWidgetVisible()
	{
		Widget root = GetRootWidget();
		return root && root.IsVisible();
	}
}
