//! Automated in-game test for the Stance Indicator HUD Fix. Runs only with -sihftest (inactive otherwise).
//! Spawns and possesses a rifleman on Arland, then stands still in each stance well past the original 2 s
//! fade-out and checks that the indicator panel is still fully opaque. Screenshots for each stance.
//! Logs "[SIHF]" lines with PASS/FAIL, ends with "TEST COMPLETE failures=N".
class SIHF_AutoTest
{
	static const ResourceName US_SOLDIER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";

	protected static ref SIHF_AutoTest s_Instance;

	protected IEntity m_Soldier;
	protected int m_iShot;
	protected int m_iFails;

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		s_Instance = new SIHF_AutoTest();
		Print("[SIHF] scheduled");
		GetGame().GetCallqueue().CallLater(s_Instance.Setup, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		Print("[SIHF] " + msg);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(bool ok, string what)
	{
		if (ok)
		{
			Log("PASS " + what);
			return;
		}

		m_iFails++;
		Log("FAIL " + what);
	}

	//------------------------------------------------------------------------------------------------
	protected void Shot(string tag)
	{
		m_iShot++;
		string path = string.Format("$profile:SIHF_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	//------------------------------------------------------------------------------------------------
	protected vector Ground(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float ground = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], ground + 30, pos[2]);
		tp.End = Vector(pos[0], ground - 5, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		float frac = world.TraceMove(tp, null);
		return Vector(pos[0], tp.Start[1] - frac * 35 + 0.05, pos[2]);
	}

	//------------------------------------------------------------------------------------------------
	//! Clear weather at 12:00 with the clock stopped (screenshots double as Workshop pictures)
	protected void SetClearNoon()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		TimeAndWeatherManagerEntity tw;
		if (world)
			tw = world.GetTimeAndWeatherManager();
		if (!tw)
		{
			Log("no time and weather manager - shots keep the world's weather");
			return;
		}

		tw.SetIsDayAutoAdvanced(false);
		tw.SetTimeOfTheDay(12, true);
		tw.ForceWeatherTo(true, "Clear");
		tw.UpdateWeather(0.01);
	}

	//------------------------------------------------------------------------------------------------
	protected void Setup()
	{
		SetClearNoon();

		// fixed spot on Arland (the GM start camera varies)
		vector pos = Ground(Vector(2581, 0, 2198)) + Vector(0, 0.2, 0);
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(vector.Forward, vector.Up, params.Transform);
		params.Transform[3] = pos;
		m_Soldier = GetGame().SpawnEntityPrefab(Resource.Load(US_SOLDIER), GetGame().GetWorld(), params);
		Check(m_Soldier != null, "soldier spawned");
		if (!m_Soldier)
		{
			EndTest();
			return;
		}

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
		{
			pc.SetPossessedEntity(m_Soldier);
			SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
			if (core)
			{
				SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
				if (editor)
					editor.Close();
			}
		}

		GetGame().GetCallqueue().CallLater(LogState, 2000, false, "stand t+2s");
		GetGame().GetCallqueue().CallLater(CheckStill, 9000, false, "stand");
		GetGame().GetCallqueue().CallLater(ChangeStance, 10000, false, ECharacterStanceChange.STANCECHANGE_TOCROUCH);
		GetGame().GetCallqueue().CallLater(CheckStill, 19000, false, "crouch");
		GetGame().GetCallqueue().CallLater(ChangeStance, 20000, false, ECharacterStanceChange.STANCECHANGE_TOPRONE);
		GetGame().GetCallqueue().CallLater(CheckStill, 30000, false, "prone");
		GetGame().GetCallqueue().CallLater(EndTest, 31000);
	}

	//------------------------------------------------------------------------------------------------
	protected float LogState(string when)
	{
		SCR_StanceIndicator ind = SCR_StanceIndicator.s_SIHF_Instance;
		bool controlled = SCR_PlayerController.GetLocalControlledEntity() == m_Soldier;
		float opacity = -2;
		bool shown;
		if (ind)
		{
			opacity = ind.SIHF_GetOpacity();
			shown = ind.SIHF_IsWidgetVisible();
		}

		float stance = -1;
		ChimeraCharacter character = ChimeraCharacter.Cast(m_Soldier);
		if (character && character.GetCharacterController())
			stance = character.GetCharacterController().GetDynamicStance();

		Log(string.Format("%1: indicator=%2 opacity=%3 visible=%4 dynamicStance=%5 controlledByPlayer=%6", when, ind != null, opacity, shown, stance, controlled));
		return opacity;
	}

	//------------------------------------------------------------------------------------------------
	//! called after the character has been still for ~8 s (original mod: faded out after 2 s + fade)
	protected void CheckStill(string stance)
	{
		float opacity = LogState(stance + " still 8s");
		Check(opacity >= 0.99, "indicator still fully visible after 8 s " + stance + " without input (opacity " + opacity + ")");
		Shot(stance + "_still8s");
	}

	//------------------------------------------------------------------------------------------------
	protected void ChangeStance(ECharacterStanceChange change)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(m_Soldier);
		if (!character || !character.GetCharacterController())
		{
			Check(false, "character controller for stance change");
			return;
		}

		character.GetCharacterController().SetStanceChange(change);
		Log("stance change " + typename.EnumToString(ECharacterStanceChange, change));
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		Log(string.Format("TEST COMPLETE failures=%1", m_iFails));
		if (!System.IsCLIParam("sihftestkeep"))
			GetGame().GetCallqueue().CallLater(Quit, 3000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Quit()
	{
		GetGame().RequestClose();
	}
}

modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override protected void OnGameStart()
	{
		super.OnGameStart();
		if (System.IsCLIParam("sihftest") && !System.IsConsoleApp())
			SIHF_AutoTest.Start();
	}
}
