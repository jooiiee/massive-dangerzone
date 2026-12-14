//! Bunkern Auto Join: joins one server right after start-up when a desktop shortcut asked for it.
//! The shortcut writes $profile:BunkernAutoJoin/request.txt (target=prod|dev, time=<unix seconds>).
//! Without a fresh request the mod does nothing. The request is deleted when read, so it works once.
//! Server addresses and the password are in $profile:BunkernAutoJoin/servers.txt (key=value lines).
class BAJ_AutoJoin
{
	static const string REQUEST_FILE = "$profile:BunkernAutoJoin/request.txt";
	static const string SERVERS_FILE = "$profile:BunkernAutoJoin/servers.txt";
	//! Older requests are ignored (seconds): a game that never started must not join on a later normal launch
	static const int MAX_REQUEST_AGE = 900;

	protected static bool s_bChecked;
	protected static bool s_bActive;
	protected static string s_sTarget;
	protected static string s_sAddress;
	protected static string s_sPassword;
	protected static bool s_bBrowserOpened;
	protected static bool s_bJoinStarted;
	protected static bool s_bPasswordUsed;

	//------------------------------------------------------------------------------------------------
	static void Log(string text)
	{
		Print("[BAJ] " + text);
	}

	//------------------------------------------------------------------------------------------------
	//! True while an auto join is running; reads the request file on the first call
	static bool IsActive()
	{
		if (!s_bChecked)
		{
			s_bChecked = true;
			s_bActive = ReadRequest();
		}

		return s_bActive;
	}

	//------------------------------------------------------------------------------------------------
	//! Hand control back to the player (errors stay on screen as normal game dialogs)
	static void Stop(string reason)
	{
		if (s_bActive)
			Log("stopped: " + reason);

		s_bActive = false;
	}

	//------------------------------------------------------------------------------------------------
	static string GetTarget()
	{
		return s_sTarget;
	}

	//------------------------------------------------------------------------------------------------
	static string GetAddress()
	{
		return s_sAddress;
	}

	//------------------------------------------------------------------------------------------------
	//! True only the first time: the server browser is opened once
	static bool TakeBrowserOpen()
	{
		if (s_bBrowserOpened)
			return false;

		s_bBrowserOpened = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! True only the first time: the direct join is started once
	static bool TakeJoinStart()
	{
		if (s_bJoinStarted)
			return false;

		s_bJoinStarted = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The password is typed in once; a rejected password leaves the dialog to the player
	static bool TakePassword(out string password)
	{
		if (s_bPasswordUsed || s_sPassword.IsEmpty())
			return false;

		s_bPasswordUsed = true;
		password = s_sPassword;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool ReadRequest()
	{
		if (!FileIO.FileExists(REQUEST_FILE))
			return false;

		map<string, string> request = ReadKeyValues(REQUEST_FILE);
		FileIO.DeleteFile(REQUEST_FILE);

		int age = System.GetUnixTime() - request.Get("time").ToInt();
		if (age < -120 || age > MAX_REQUEST_AGE)
		{
			Log(string.Format("request is %1 s old - ignored", age));
			return false;
		}

		s_sTarget = request.Get("target");
		map<string, string> servers = ReadKeyValues(SERVERS_FILE);
		s_sAddress = servers.Get(s_sTarget);
		if (s_sAddress.IsEmpty())
		{
			Log(string.Format("no address for '%1' in %2 - nothing to do", s_sTarget, SERVERS_FILE));
			return false;
		}

		// A server-specific password (prod.password=...) wins over the shared one (password=...)
		s_sPassword = servers.Get(s_sTarget + ".password");
		if (s_sPassword.IsEmpty())
			s_sPassword = servers.Get("password");

		Log(string.Format("auto join requested: %1 = %2 (request %3 s old)", s_sTarget, s_sAddress, age));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Reads "key=value" lines; '#' starts a comment line
	protected static map<string, string> ReadKeyValues(string path)
	{
		map<string, string> values = new map<string, string>();
		FileHandle file = FileIO.OpenFile(path, FileMode.READ);
		if (!file)
			return values;

		string line;
		while (file.ReadLine(line) > -1)
		{
			line = line.Trim();
			if (line.IsEmpty() || line.StartsWith("#"))
				continue;

			int split = line.IndexOf("=");
			if (split < 1)
				continue;

			string key = line.Substring(0, split).Trim();
			string value = line.Substring(split + 1, line.Length() - split - 1).Trim();
			values.Set(key, value);
		}

		file.Close();
		return values;
	}
}
