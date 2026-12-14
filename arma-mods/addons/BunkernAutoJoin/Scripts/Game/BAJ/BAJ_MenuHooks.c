//! Bunkern Auto Join hooks into the vanilla start-up and join flow. All of them do nothing unless
//! BAJ_AutoJoin.IsActive() (a fresh request from the desktop shortcut).
//! Flow: splash screen closed -> main menu opens the server browser -> direct join to IP:port (quick join)
//! -> password typed in once -> required mods download (vanilla continues by itself) -> join.

//------------------------------------------------------------------------------------------------
modded class SCR_IntroSplashScreen2Component
{
	protected bool m_bBAJ_Closed;

	//------------------------------------------------------------------------------------------------
	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);

		if (BAJ_AutoJoin.IsActive())
		{
			BAJ_AutoJoin.Log("closing the splash screen");
			GetGame().GetCallqueue().CallLater(OnInput, 500);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The splash screen closes once, whether the player or the auto join pressed first
	override void OnInput()
	{
		if (m_bBAJ_Closed)
			return;

		m_bBAJ_Closed = true;
		super.OnInput();
	}
}

//------------------------------------------------------------------------------------------------
modded class MainMenuUI
{
	//------------------------------------------------------------------------------------------------
	override protected void OnMenuOpened()
	{
		super.OnMenuOpened();

		if (BAJ_AutoJoin.IsActive() && BAJ_AutoJoin.TakeBrowserOpen())
			GetGame().GetCallqueue().CallLater(BAJ_OpenServerBrowser, 1000);
	}

	//------------------------------------------------------------------------------------------------
	protected void BAJ_OpenServerBrowser()
	{
		if (!BAJ_AutoJoin.IsActive())
			return;

		BAJ_AutoJoin.Log("opening the server browser");
		GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.ServerBrowserMenu);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ConfigurableDialogUi
{
	//------------------------------------------------------------------------------------------------
	//! Same as pressing the dialog's confirm button
	void BAJ_Confirm()
	{
		OnConfirm();
	}
}

//------------------------------------------------------------------------------------------------
modded class ServerBrowserMenuUI
{
	protected const int BAJ_BACKEND_WAIT_SEC = 90;
	protected int m_iBAJ_BackendWait;

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpened()
	{
		super.OnMenuOpened();

		if (BAJ_AutoJoin.IsActive() && BAJ_AutoJoin.TakeJoinStart())
		{
			m_iBAJ_BackendWait = 0;
			GetGame().GetCallqueue().CallLater(BAJ_DirectJoin, 1500);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BAJ_DirectJoin()
	{
		if (!BAJ_AutoJoin.IsActive())
			return;

		if (!SCR_ServicesStatusHelper.IsBackendReady())
		{
			m_iBAJ_BackendWait++;
			if (m_iBAJ_BackendWait > BAJ_BACKEND_WAIT_SEC)
			{
				BAJ_AutoJoin.Stop(string.Format("online services not ready after %1 s", BAJ_BACKEND_WAIT_SEC));
				return;
			}

			GetGame().GetCallqueue().CallLater(BAJ_DirectJoin, 1000);
			return;
		}

		BAJ_AutoJoin.Log(string.Format("direct join %1 (%2)", BAJ_AutoJoin.GetAddress(), BAJ_AutoJoin.GetTarget()));
		m_bQuickJoin = true;
		JoinActions_DirectJoin(BAJ_AutoJoin.GetAddress(), EDirectJoinFormats.IP_PORT, true);
	}

	//------------------------------------------------------------------------------------------------
	override protected void JoinProcess_OnFindRoomFail()
	{
		if (BAJ_AutoJoin.IsActive())
			BAJ_AutoJoin.Stop("server " + BAJ_AutoJoin.GetAddress() + " not found");

		super.JoinProcess_OnFindRoomFail();
	}

	//------------------------------------------------------------------------------------------------
	//! Our own servers: no high-ping question
	override protected void JoinProcess_CheckHighPing()
	{
		if (BAJ_AutoJoin.IsActive())
		{
			JoinProcess_CheckRoomPasswordProtected();
			return;
		}

		super.JoinProcess_CheckHighPing();
	}

	//------------------------------------------------------------------------------------------------
	override protected void JoinProcess_PasswordDialogOpen()
	{
		super.JoinProcess_PasswordDialogOpen();

		string password;
		if (!BAJ_AutoJoin.IsActive() || !BAJ_AutoJoin.TakePassword(password))
			return;

		SCR_EditboxDialogUi dialog = SCR_EditboxDialogUi.Cast(m_Dialogs.GetCurrentDialog());
		if (!dialog || !dialog.GetEditbox())
		{
			BAJ_AutoJoin.Stop("password dialog not found");
			return;
		}

		BAJ_AutoJoin.Log("entering the password from servers.txt");
		dialog.GetEditbox().SetValue(password);
		GetGame().GetCallqueue().CallLater(BAJ_ConfirmPassword, 500);
	}

	//------------------------------------------------------------------------------------------------
	protected void BAJ_ConfirmPassword()
	{
		SCR_EditboxDialogUi dialog = SCR_EditboxDialogUi.Cast(m_Dialogs.GetCurrentDialog());
		if (!BAJ_AutoJoin.IsActive() || !dialog)
			return;

		dialog.BAJ_Confirm();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnPasswordFailVerification(string message)
	{
		if (BAJ_AutoJoin.IsActive())
			BAJ_AutoJoin.Stop("password rejected - check servers.txt");

		super.OnPasswordFailVerification(message);
	}

	//------------------------------------------------------------------------------------------------
	//! Downloads of other mods would stop the join: cancel them like the vanilla "confirm" does
	override protected void JoinProcess_DisplayUnrelatedDownloadsWarning()
	{
		if (BAJ_AutoJoin.IsActive())
		{
			BAJ_AutoJoin.Log("stopping unrelated mod downloads");
			JoinProcess_StopDownloadingUnrelatedMods();
			return;
		}

		super.JoinProcess_DisplayUnrelatedDownloadsWarning();
	}

	//------------------------------------------------------------------------------------------------
	override protected void JoinProcess_DownloadRequiredMods()
	{
		if (BAJ_AutoJoin.IsActive())
			BAJ_AutoJoin.Log(string.Format("downloading %1 required mod(s)", m_aRequiredMods.Count()));

		super.JoinProcess_DownloadRequiredMods();
	}

	//------------------------------------------------------------------------------------------------
	override protected void JoinProcess_Join()
	{
		if (BAJ_AutoJoin.IsActive())
			BAJ_AutoJoin.Log("joining");

		super.JoinProcess_Join();
	}

	//------------------------------------------------------------------------------------------------
	override protected void JoinProcess_OnJoinSuccess(BackendCallback callback)
	{
		if (BAJ_AutoJoin.IsActive())
			BAJ_AutoJoin.Stop("join accepted - loading the server");

		super.JoinProcess_OnJoinSuccess(callback);
	}

	//------------------------------------------------------------------------------------------------
	override protected void JoinProcess_OnJoinFail(BackendCallback callback)
	{
		// apiCode 0 = vanilla's double callback while queued, not a failure
		if (BAJ_AutoJoin.IsActive() && callback && callback.GetApiCode())
			BAJ_AutoJoin.Stop(string.Format("join failed (api code %1)", callback.GetApiCode()));

		super.JoinProcess_OnJoinFail(callback);
	}
}
