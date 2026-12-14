//! Aircraft systems of the A-29 Super Tucano: engine start/stop, landing gear, flaps, airbrake, parking brake, crash
//! detection. Framework-free: the flight model reads the state from here. The owner of the vehicle (the piloting client
//! or the server) applies changes locally and forwards them to the server, which broadcasts them to everybody. State is
//! also streamed to join-in-progress clients via RplSave/RplLoad.
[ComponentEditorProps(category: "GameScripted/A29", description: "A-29 systems: engine, landing gear, flaps, airbrake, wheel brakes.")]
class A29_SystemsComponentClass : ScriptGameComponentClass
{
}

class A29_SystemsComponent : ScriptGameComponent
{
	[Attribute("A29_GearToggle", desc: "Input action toggling the landing gear.", category: "Input")]
	protected string m_sGearAction;

	[Attribute("A29_Flaps", desc: "Input action cycling the flaps (UP -> TO -> LDG -> UP).", category: "Input")]
	protected string m_sFlapsAction;

	[Attribute("A29_Airbrake", desc: "Input action toggling the airbrake.", category: "Input")]
	protected string m_sAirbrakeAction;

	[Attribute("A29_EngineStart", desc: "Input action starting the engine.", category: "Input")]
	protected string m_sEngineStartAction;

	[Attribute("A29_EngineStop", desc: "Input action stopping the engine.", category: "Input")]
	protected string m_sEngineStopAction;

	[Attribute("A29_ParkBrake", desc: "Input action toggling the parking brake.", category: "Input")]
	protected string m_sParkBrakeAction;

	[Attribute("5", desc: "Landing gear transit time (s). Keep equal to the flight model's gear kinematic (5 s).", category: "Gear")]
	protected float m_fGearTransitTime;

	[Attribute("8", desc: "Minimum radar altitude (m) for gear retraction. Retraction is refused below this or with weight on wheels.", category: "Gear")]
	protected float m_fGearRetractMinAGL;

	[Attribute("25", desc: "Ground speed (m/s) above which touching the ground with the gear not fully down damages the airframe.", category: "Gear")]
	protected float m_fBellyLandingSpeed;

	[Attribute("15", desc: "Take-off flap setting (deg).", category: "Flaps")]
	protected float m_fFlapsTakeOffDeg;

	[Attribute("30", desc: "Landing flap setting (deg). The flight model's flap detents are 0 / 15 / 30 deg.", category: "Flaps")]
	protected float m_fFlapsLandingDeg;

	[Attribute("100", desc: "Flaps blow up (retract to take-off setting) above this indicated airspeed (m/s).", category: "Flaps")]
	protected float m_fFlapsMaxSpeed;

	[Attribute("2", desc: "Airbrake transit time (s).", category: "Airbrake")]
	protected float m_fAirbrakeTransitTime;


	[Attribute("10", desc: "Velocity change (m/s) within 0.25 s that counts as an impact and damages the airframe.", category: "Crash")]
	protected float m_fCrashDamageSpeed;

	[Attribute("18", desc: "Velocity change (m/s) within 0.25 s that destroys the aircraft (fuel tanks explode). Hard landings change it by ~5-8 m/s.", category: "Crash")]
	protected float m_fCrashDestroySpeed;

	[Attribute("22", desc: "Velocity change (m/s) within 0.25 s that kills the crew.", category: "Crash")]
	protected float m_fCrashKillSpeed;

	[Attribute("10", desc: "Speed loss (m/s) within 1.5 s that damages the airframe (ploughing through trees or obstacles).", category: "Crash")]
	protected float m_fSustainedDamageLoss;

	[Attribute("20", desc: "Speed loss (m/s) within 1.5 s that destroys the aircraft. Braking (~2.5 m/s2), belly slides and the airbrake stay far below.", category: "Crash")]
	protected float m_fSustainedDestroyLoss;

	[Attribute("1", desc: "Show short hints to the pilot when systems change state.")]
	protected bool m_bShowHints;

	[Attribute("8", desc: "Turbine spool-up time (s) from engine start to full RPM (A29_EngineRPM signal).", category: "Engine")]
	protected float m_fSpoolUpTime;

	[Attribute("15", desc: "Turbine spool-down time (s) after engine stop.", category: "Engine")]
	protected float m_fSpoolDownTime;

	protected IEntity m_Owner;
	protected RplComponent m_RplComponent;
	protected InputManager m_InputMgr;
	protected SignalsManagerComponent m_SignalsMgr;
	protected A29_FlightComponent m_Flight;
	protected SCR_DamageManagerComponent m_DamageMgr;

	// replicated state
	protected bool m_bEngineOn;
	protected bool m_bGearDown = true;
	protected int m_iFlaps;
	protected bool m_bAirbrake;

	// animated positions (0..1), evaluated locally on every machine
	protected float m_fGearPos = 1;
	protected float m_fAirbrakePos;

	protected bool m_bListeners;
	protected int m_iSigEngineRPM = -1;
	protected float m_fEngineRPM;           // normalised 0..1, evaluated locally on every machine
	protected int m_iSigGear = -1;
	protected int m_iSigFlaps = -1;
	protected int m_iSigAirbrake = -1;
	protected bool m_bBellyDamageApplied;
	protected bool m_bParkingBrake;

	// impact detection (runs where the aircraft is simulated: the pilot's machine or the server)
	protected ref array<vector> m_aVelHistory = {};
	protected ref array<float> m_aSpeedHistory = {};
	protected ref array<float> m_aSpeedTime = {};
	protected bool m_bImpactLogged;
	protected ref array<float> m_aVelTime = {};
	protected float m_fClock;
	protected float m_fCrashSuppress = 3;
	protected bool m_bCrashDestroyed;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Owner = owner;
		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override event bool OnTicksOnRemoteProxy()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		m_RplComponent = RplComponent.Cast(owner.FindComponent(RplComponent));
		m_SignalsMgr = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		m_Flight = A29_FlightComponent.Cast(owner.FindComponent(A29_FlightComponent));
		m_DamageMgr = SCR_DamageManagerComponent.Cast(owner.FindComponent(SCR_DamageManagerComponent));

		if (m_SignalsMgr)
		{
			m_iSigEngineRPM = m_SignalsMgr.AddOrFindSignal("A29_EngineRPM");
			m_iSigGear = m_SignalsMgr.AddOrFindSignal("A29_Gear");
			m_iSigFlaps = m_SignalsMgr.AddOrFindSignal("A29_Flaps");
			m_iSigAirbrake = m_SignalsMgr.AddOrFindSignal("A29_Airbrake");
		}

		m_fGearPos = m_bGearDown;
		m_fAirbrakePos = m_bAirbrake;

		if (!System.IsConsoleApp())
		{
			m_InputMgr = GetGame().GetInputManager();
			if (m_InputMgr)
			{
				m_InputMgr.AddActionListener(m_sGearAction, EActionTrigger.DOWN, OnGearAction);
				m_InputMgr.AddActionListener(m_sFlapsAction, EActionTrigger.DOWN, OnFlapsAction);
				m_InputMgr.AddActionListener(m_sAirbrakeAction, EActionTrigger.DOWN, OnAirbrakeAction);
				m_InputMgr.AddActionListener(m_sEngineStartAction, EActionTrigger.DOWN, OnEngineStartAction);
				m_InputMgr.AddActionListener(m_sEngineStopAction, EActionTrigger.DOWN, OnEngineStopAction);
				m_InputMgr.AddActionListener(m_sParkBrakeAction, EActionTrigger.DOWN, OnParkBrakeAction);
				m_bListeners = true;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_InputMgr && m_bListeners)
		{
			m_InputMgr.RemoveActionListener(m_sGearAction, EActionTrigger.DOWN, OnGearAction);
			m_InputMgr.RemoveActionListener(m_sFlapsAction, EActionTrigger.DOWN, OnFlapsAction);
			m_InputMgr.RemoveActionListener(m_sAirbrakeAction, EActionTrigger.DOWN, OnAirbrakeAction);
			m_InputMgr.RemoveActionListener(m_sEngineStartAction, EActionTrigger.DOWN, OnEngineStartAction);
			m_InputMgr.RemoveActionListener(m_sEngineStopAction, EActionTrigger.DOWN, OnEngineStopAction);
			m_InputMgr.RemoveActionListener(m_sParkBrakeAction, EActionTrigger.DOWN, OnParkBrakeAction);
		}

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	// Queries used by the flight model, the instruments and the tests
	//------------------------------------------------------------------------------------------------
	bool IsGearDown() { return m_bGearDown; }
	float GetGearPosition() { return m_fGearPos; }
	int GetFlapsSetting() { return m_iFlaps; }
	bool IsAirbrakeOut() { return m_bAirbrake; }
	float GetAirbrakePosition() { return m_fAirbrakePos; }
	float GetEngineRPM() { return m_fEngineRPM; }

	//------------------------------------------------------------------------------------------------
	float GetFlapsTargetDeg()
	{
		if (m_iFlaps == 1)
			return m_fFlapsTakeOffDeg;

		if (m_iFlaps == 2)
			return m_fFlapsLandingDeg;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Engine switch (replicated). The turbine spool follows it (A29_EngineRPM); A29_FlightComponent starts and
	//! stops the flight model's engine from it.
	bool IsEngineOn()
	{
		return m_bEngineOn;
	}

	//------------------------------------------------------------------------------------------------
	bool HasWeightOnWheels()
	{
		if (!m_Flight)
			return false;

		return m_Flight.HasWeightOnWheels();
	}

	//------------------------------------------------------------------------------------------------
	//! Speed through the air (m/s; no wind model here).
	protected float GetSpeed()
	{
		Physics physics = m_Owner.GetPhysics();
		if (!physics)
			return 0;

		return physics.GetVelocity().Length();
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanLocalPilotCommand()
	{
		if (!A29_PilotUtil.IsLocalPilot(m_Owner))
			return false;

		return !m_RplComponent || m_RplComponent.IsOwner();
	}

	//------------------------------------------------------------------------------------------------
	protected void Hint(string text)
	{
		if (m_bShowHints && A29_PilotUtil.IsLocalPilot(m_Owner))
			SCR_HintManagerComponent.ShowCustomHint(text, "A-29 Super Tucano", 2.5, true);
	}

	//------------------------------------------------------------------------------------------------
	// Input handlers (local pilot only)
	//------------------------------------------------------------------------------------------------
	protected void OnGearAction(float value, EActionTrigger reason, string actionName)
	{
		if (!CanLocalPilotCommand())
			return;

		bool wantDown = !m_bGearDown;
		if (!wantDown && (HasWeightOnWheels() || A29_PilotUtil.GetAltitudeAGL(m_Owner) < m_fGearRetractMinAGL))
		{
			Hint("Gear: weight on wheels - retraction inhibited");
			return;
		}

		RequestState(wantDown, m_iFlaps, m_bAirbrake);
		if (wantDown)
			Hint("Gear DOWN");
		else
			Hint("Gear UP");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnFlapsAction(float value, EActionTrigger reason, string actionName)
	{
		if (!CanLocalPilotCommand())
			return;

		int flaps = (m_iFlaps + 1) % 3;
		RequestState(m_bGearDown, flaps, m_bAirbrake);
		switch (flaps)
		{
			case 0: Hint("Flaps UP"); break;
			case 1: Hint(string.Format("Flaps TAKE-OFF (%1 deg)", m_fFlapsTakeOffDeg)); break;
			case 2: Hint(string.Format("Flaps LANDING (%1 deg)", m_fFlapsLandingDeg)); break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnAirbrakeAction(float value, EActionTrigger reason, string actionName)
	{
		if (!CanLocalPilotCommand())
			return;

		RequestState(m_bGearDown, m_iFlaps, !m_bAirbrake);
		if (m_bAirbrake)
			Hint("Airbrake OUT");
		else
			Hint("Airbrake IN");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEngineStartAction(float value, EActionTrigger reason, string actionName)
	{
		if (!CanLocalPilotCommand() || m_bEngineOn)
			return;

		SetEngineOn(true);
		Hint("Engine START");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEngineStopAction(float value, EActionTrigger reason, string actionName)
	{
		if (!CanLocalPilotCommand() || !m_bEngineOn)
			return;

		SetEngineOn(false);
		Hint("Engine STOP");
	}

	//------------------------------------------------------------------------------------------------
	//! Engine switch. Call on the pilot's machine or the server (tests, missions).
	void SetEngineOn(bool on)
	{
		m_bEngineOn = on;
		if (Replication.IsServer())
			Rpc(RpcAll_SetEngineOn, on);
		else
			Rpc(RpcSrv_SetEngineOn, on);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcSrv_SetEngineOn(bool on)
	{
		m_bEngineOn = on;
		Rpc(RpcAll_SetEngineOn, on);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcAll_SetEngineOn(bool on)
	{
		m_bEngineOn = on;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnParkBrakeAction(float value, EActionTrigger reason, string actionName)
	{
		if (!CanLocalPilotCommand())
			return;

		SetParkBrake(!m_bParkBrakeSet);
		if (m_bParkBrakeSet)
			Hint("Parking brake SET");
		else
			Hint("Parking brake RELEASED");
	}

	//------------------------------------------------------------------------------------------------
	// Parking brake: set on a freshly spawned aircraft, toggled by the pilot (double-tap Space), replicated
	// so the next pilot finds the aircraft the way the last one left it.
	//------------------------------------------------------------------------------------------------
	protected bool m_bParkBrakeSet = true;

	bool IsParkBrakeSet() { return m_bParkBrakeSet; }

	//------------------------------------------------------------------------------------------------
	//! Call on the pilot's machine or the server.
	void SetParkBrake(bool engaged)
	{
		m_bParkBrakeSet = engaged;
		if (Replication.IsServer())
			Rpc(RpcAll_SetParkBrake, engaged);
		else
			Rpc(RpcSrv_SetParkBrake, engaged);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcSrv_SetParkBrake(bool engaged)
	{
		m_bParkBrakeSet = engaged;
		Rpc(RpcAll_SetParkBrake, engaged);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcAll_SetParkBrake(bool engaged)
	{
		m_bParkBrakeSet = engaged;
	}

	//------------------------------------------------------------------------------------------------
	//! Direct state change for scripted use (tests, missions). Call on the owner or the server.
	void SetSystemsState(bool gearDown, int flaps, bool airbrake)
	{
		RequestState(gearDown, flaps, airbrake);
	}

	//------------------------------------------------------------------------------------------------
	// Replication
	//------------------------------------------------------------------------------------------------
	protected void RequestState(bool gearDown, int flaps, bool airbrake)
	{
		ApplyState(gearDown, flaps, airbrake);
		if (Replication.IsServer())
			Rpc(RpcAll_SetState, gearDown, flaps, airbrake);
		else
			Rpc(RpcSrv_SetState, gearDown, flaps, airbrake);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyState(bool gearDown, int flaps, bool airbrake)
	{
		m_bGearDown = gearDown;
		m_iFlaps = Math.ClampInt(flaps, 0, 2);
		m_bAirbrake = airbrake;
		if (gearDown)
			m_bBellyDamageApplied = false;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcSrv_SetState(bool gearDown, int flaps, bool airbrake)
	{
		ApplyState(gearDown, flaps, airbrake);
		Rpc(RpcAll_SetState, gearDown, flaps, airbrake);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcAll_SetState(bool gearDown, int flaps, bool airbrake)
	{
		ApplyState(gearDown, flaps, airbrake);
	}

	//------------------------------------------------------------------------------------------------
	override bool RplSave(ScriptBitWriter writer)
	{
		int packed = m_iFlaps;
		if (m_bGearDown)
			packed |= 4;

		if (m_bAirbrake)
			packed |= 8;

		if (m_bParkBrakeSet)
			packed |= 16;

		if (m_bEngineOn)
			packed |= 32;

		writer.WriteInt(packed);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool RplLoad(ScriptBitReader reader)
	{
		int packed;
		if (!reader.ReadInt(packed))
			return false;

		bool gear = (packed & 4) != 0;
		bool airbrake = (packed & 8) != 0;
		m_bParkBrakeSet = (packed & 16) != 0;
		m_bEngineOn = (packed & 32) != 0;
		ApplyState(gear, packed & 3, airbrake);
		m_fGearPos = gear;
		m_fAirbrakePos = airbrake;
		if (m_bEngineOn)
			m_fEngineRPM = 1;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static float MoveTowards(float current, float target, float maxDelta)
	{
		if (current < target)
			return Math.Min(current + maxDelta, target);

		return Math.Max(current - maxDelta, target);
	}

	//------------------------------------------------------------------------------------------------
	//! The flying seat (unique name "pilot", see A29_PilotUtil.IsPilotSlot).
	PilotCompartmentSlot GetActivePilotSlot()
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Owner.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!mgr)
			return null;

		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (A29_PilotUtil.IsPilotSlot(slot))
				return PilotCompartmentSlot.Cast(slot);
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Exits onto the wing. The get-out animation (UH-1H set) ends at ground level, which under the A-29's low
	// wing put the character inside the wing. Characters that just got out and stand under the inner wing are
	// lifted onto its top (where the animation visually ends). Runs where the character is owned.
	//------------------------------------------------------------------------------------------------
	protected ref array<IEntity> m_aLastOccupants = {};
	protected ref array<IEntity> m_aExitWatch = {};
	protected ref array<float> m_aExitWatchT = {};
	protected float m_fExitClock;
	protected float m_fExitPoll;

	protected void UpdateWingExits(IEntity owner, float timeSlice)
	{
		m_fExitClock += timeSlice;
		m_fExitPoll += timeSlice;
		if (m_fExitPoll < 0.2)
			return;

		m_fExitPoll = 0;
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(owner.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!mgr)
			return;

		array<IEntity> current = {};
		mgr.GetOccupants(current);
		foreach (IEntity prev : m_aLastOccupants)
		{
			if (prev && !current.Contains(prev) && !m_aExitWatch.Contains(prev))
			{
				m_aExitWatch.Insert(prev);
				m_aExitWatchT.Insert(m_fExitClock);
			}
		}

		m_aLastOccupants.Clear();
		m_aLastOccupants.InsertAll(current);
		for (int i = m_aExitWatch.Count() - 1; i >= 0; i--)
		{
			ChimeraCharacter ch = ChimeraCharacter.Cast(m_aExitWatch[i]);
			if (!ch || m_fExitClock - m_aExitWatchT[i] > 8)
			{
				m_aExitWatch.Remove(i);
				m_aExitWatchT.Remove(i);
				continue;
			}

			CompartmentAccessComponent access = ch.GetCompartmentAccessComponent();
			if (access && access.IsGettingOut())
				continue;

			if (!access || access.IsInCompartment())
			{
				m_aExitWatch.Remove(i);
				m_aExitWatchT.Remove(i);
				continue;
			}

			// keep watching for the rest of the 8 s: the end of the get-out animation can pull the character
			// back down after the first lift (seen with the pilot), so lift again whenever found under the wing.
			// Only at ground level (local height < 1.0): players now get out by teleport onto the wing
			// (A29_GetOutAction), and lifting anyone standing on the low wing root (settles ~1.4) every 0.2 s made
			// them bounce with their feet in the wing (FIXLIST #39). This is left for animated exits (AI).

			RplComponent rpl = RplComponent.Cast(ch.FindComponent(RplComponent));
			if (rpl && !rpl.IsOwner())
				continue;

			vector local = owner.CoordToLocal(ch.GetOrigin());
			float side = Math.AbsFloat(local[0]);
			if (side < 0.62 || side > 2.6 || local[2] < -1.25 || local[2] > 1.1 || local[1] > 1.0)     // on the ground under the wing + flap
				continue;

			// on the walkable part of the inner wing, just above its collider (top 1.56)
			vector target = Vector(Math.Clamp(local[0], -1.6, 1.6), 1.6, Math.Clamp(local[2], -0.4, 0.6));
			if (Math.AbsFloat(target[0]) < 0.9)
			{
				if (local[0] < 0)
					target[0] = -0.9;
				else
					target[0] = 0.9;
			}

			vector m[4];
			ch.GetWorldTransform(m);
			m[3] = owner.CoordToParent(target);
			ch.Teleport(m);
			Physics phys = ch.GetPhysics();
			if (phys)
				phys.SetVelocity(vector.Zero);

			PrintFormat("[A29] exit: moved %1 from under the wing onto it (local %2)", ch, target);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		UpdateWingExits(owner, timeSlice);

		if (m_fGearTransitTime > 0)
			m_fGearPos = MoveTowards(m_fGearPos, m_bGearDown, timeSlice / m_fGearTransitTime);
		else
			m_fGearPos = m_bGearDown;

		if (m_fAirbrakeTransitTime > 0)
			m_fAirbrakePos = MoveTowards(m_fAirbrakePos, m_bAirbrake, timeSlice / m_fAirbrakeTransitTime);
		else
			m_fAirbrakePos = m_bAirbrake;

		// turbine spool: framework-free stand-in, published as A29_EngineRPM (propeller, gauges, sound); a flight
		// framework with its own engine model can publish its RPM into the same signal instead
		if (IsEngineOn())
			m_fEngineRPM = MoveTowards(m_fEngineRPM, 1, timeSlice / Math.Max(m_fSpoolUpTime, 0.1));
		else
			m_fEngineRPM = MoveTowards(m_fEngineRPM, 0, timeSlice / Math.Max(m_fSpoolDownTime, 0.1));

		if (m_SignalsMgr)
		{
			m_SignalsMgr.SetSignalValue(m_iSigEngineRPM, m_fEngineRPM);
			m_SignalsMgr.SetSignalValue(m_iSigGear, m_fGearPos);
			m_SignalsMgr.SetSignalValue(m_iSigFlaps, m_iFlaps);
			m_SignalsMgr.SetSignalValue(m_iSigAirbrake, m_fAirbrakePos);
		}

		// Flap overspeed protection - owner only, so the change replicates once.
		if (m_iFlaps == 2 && GetSpeed() > m_fFlapsMaxSpeed && CanLocalPilotCommand())
		{
			RequestState(m_bGearDown, 1, m_bAirbrake);
			Hint("Flaps overspeed - retracted to TAKE-OFF");
		}

		if (IsSimulatingHere())
		{
			CheckBellyLanding(owner);
			DetectImpact(owner, timeSlice);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Physics of a client-flown aircraft runs on the pilot's machine; the server only receives its transform, so
	//! vanilla collision damage (server-side contacts) and wheel contact never happen there. Impacts are detected
	//! where the aircraft is simulated (the owner) and applied on the server.
	protected bool IsSimulatingHere()
	{
		return !m_RplComponent || m_RplComponent.IsOwner();
	}

	//------------------------------------------------------------------------------------------------
	//! Ignore velocity jumps for a while (teleports, scripted resets, spawning).
	void SuppressImpactDetection(float seconds)
	{
		m_fCrashSuppress = Math.Max(m_fCrashSuppress, seconds);
		m_aVelHistory.Clear();
		m_aVelTime.Clear();
		m_aSpeedHistory.Clear();
		m_aSpeedTime.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void DetectImpact(IEntity owner, float timeSlice)
	{
		Physics physics = owner.GetPhysics();
		if (!physics || m_bCrashDestroyed)
			return;

		m_fClock += timeSlice;
		vector vel = physics.GetVelocity();
		if (!m_bImpactLogged && GetOccupantCount() > 0)
		{
			m_bImpactLogged = true;
			PrintFormat("[A29] impact detection runs on this machine (server %1, owner %2)", Replication.IsServer(), m_RplComponent && m_RplComponent.IsOwner());
		}

		if (m_fCrashSuppress > 0)
		{
			m_fCrashSuppress -= timeSlice;
			m_aVelHistory.Clear();
			m_aVelTime.Clear();
			m_aSpeedHistory.Clear();
			m_aSpeedTime.Clear();
			return;
		}

		// sustained slow-down (trees, fences, buildings): speed lost within the last 1.5 s. Speed, not the
		// velocity vector, so hard turns do not count.
		float speed = vel.Length();
		float loss = 0;
		for (int k = m_aSpeedHistory.Count() - 1; k >= 0; k--)
		{
			if (m_fClock - m_aSpeedTime[k] > 1.5)
			{
				m_aSpeedHistory.Remove(k);
				m_aSpeedTime.Remove(k);
				continue;
			}

			loss = Math.Max(loss, m_aSpeedHistory[k] - speed);
		}

		m_aSpeedHistory.Insert(speed);
		m_aSpeedTime.Insert(m_fClock);
		// rolling on the wheels (touchdown, landing roll, braking) sheds speed fast: require more there
		float lossThreshold = m_fSustainedDamageLoss;
		if (m_bGearDown && HasWeightOnWheels())
			lossThreshold = Math.Max(lossThreshold, 12);

		if (loss >= lossThreshold)
		{
			// map onto the impact scale: damage threshold .. destroy threshold
			float scaled = m_fCrashDamageSpeed + (m_fCrashDestroySpeed - m_fCrashDamageSpeed) * Math.Clamp((loss - m_fSustainedDamageLoss) / (m_fSustainedDestroyLoss - m_fSustainedDamageLoss), 0, 1);
			PrintFormat("[A29] impact: speed loss %1 m/s within 1.5 s (obstacles)", loss.ToString(5, 1));
			ReportImpact(scaled);
			return;
		}

		// largest velocity change against the samples of the last 0.25 s
		float dv = 0;
		for (int i = m_aVelHistory.Count() - 1; i >= 0; i--)
		{
			if (m_fClock - m_aVelTime[i] > 0.25)
			{
				m_aVelHistory.Remove(i);
				m_aVelTime.Remove(i);
				continue;
			}

			vector d = vel - m_aVelHistory[i];
			float change = d.Length();
			// gear down: the landing gear absorbs touchdowns - allow 6 m/s of vertical arrest/bounce,
			// horizontal changes (obstacles, trees) still count in full
			if (m_bGearDown)
			{
				float horizontal = Vector(d[0], 0, d[2]).Length();
				change = Math.Max(horizontal, Math.AbsFloat(d[1]) - 6);
			}

			dv = Math.Max(dv, change);
		}

		m_aVelHistory.Insert(vel);
		m_aVelTime.Insert(m_fClock);
		if (dv < m_fCrashDamageSpeed)
			return;

		PrintFormat("[A29] impact: velocity change %1 m/s within 0.25 s", dv.ToString(5, 1));
		ReportImpact(dv);
	}

	//------------------------------------------------------------------------------------------------
	protected int GetOccupantCount()
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Owner.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!mgr)
			return 0;

		array<IEntity> occupants = {};
		mgr.GetOccupants(occupants);
		return occupants.Count();
	}

	//------------------------------------------------------------------------------------------------
	// Damage account kept where the aircraft is simulated: repeated hits (ploughing through trees) add up,
	// and the destroy decision is made here, so it does not depend on server-side contacts (which never
	// happen for a client-flown aircraft).
	protected float m_fImpactWear;
	protected bool m_bImpactDestroyDecided;
	protected int m_iImpactEvents;

	bool WasImpactDestroyDecided() { return m_bImpactDestroyDecided; }
	int GetImpactEvents() { return m_iImpactEvents; }

	//------------------------------------------------------------------------------------------------
	protected void ReportImpact(float dv)
	{
		SuppressImpactDetection(1);
		m_iImpactEvents++;
		float f = Math.Clamp((dv - m_fCrashDamageSpeed) / (m_fCrashDestroySpeed - m_fCrashDamageSpeed), 0, 1);
		m_fImpactWear += 0.15 + 0.6 * f;
		if (dv >= m_fCrashDestroySpeed || m_fImpactWear >= 0.8)
		{
			m_bImpactDestroyDecided = true;
			dv = Math.Max(dv, m_fCrashDestroySpeed);
		}

		PrintFormat("[A29] impact %1: dv %2 m/s, wear %3, destroy %4", m_iImpactEvents, dv.ToString(5, 1), m_fImpactWear.ToString(4, 2), m_bImpactDestroyDecided);
		if (Replication.IsServer())
			ApplyImpact(dv);
		else
			Rpc(RpcSrv_Impact, dv);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcSrv_Impact(float dv)
	{
		ApplyImpact(Math.Clamp(dv, 0, 200));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: damage from an impact with the given velocity change (m/s).
	protected void ApplyImpact(float dv)
	{
		if (!m_DamageMgr || m_bCrashDestroyed || m_DamageMgr.GetState() == EDamageState.DESTROYED)
			return;

		// the pilot is the instigator (a vehicle instigator is not supported by the kill feed)
		IEntity pilot;
		SCR_BaseCompartmentManagerComponent crew = SCR_BaseCompartmentManagerComponent.Cast(m_Owner.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (crew)
		{
			array<IEntity> occupants = {};
			crew.GetOccupants(occupants);
			if (!occupants.IsEmpty())
				pilot = occupants[0];
		}

		Instigator instigator = Instigator.CreateInstigator(pilot);
		if (dv >= m_fCrashKillSpeed)
			KillOccupants(instigator);

		if (dv >= m_fCrashDestroySpeed)
		{
			m_bCrashDestroyed = true;
			PrintFormat("[A29] crash: destroyed (velocity change %1 m/s)", dv.ToString(5, 1));
			// fuel tanks first (secondary explosions while there is fuel), then the airframe
			foreach (string zone : {"FuelTank_01", "Engine_01"})
			{
				HitZone hz = m_DamageMgr.GetHitZoneByName(zone);
				if (hz)
					hz.SetHealthScaled(0);
			}

			m_DamageMgr.Kill(instigator);
			return;
		}

		// partial damage, scaled between the damage and destroy thresholds
		float f = Math.Clamp((dv - m_fCrashDamageSpeed) / (m_fCrashDestroySpeed - m_fCrashDamageSpeed), 0, 1);
		HitZone hull = m_DamageMgr.GetDefaultHitZone();
		if (hull)
			hull.SetHealthScaled(Math.Max(hull.GetHealthScaled() - 0.15 - 0.6 * f, 0.05));

		HitZone engine = m_DamageMgr.GetHitZoneByName("Engine_01");
		if (engine && f > 0.4)
			engine.SetHealthScaled(Math.Max(engine.GetHealthScaled() - f, 0));

		PrintFormat("[A29] crash: damaged (velocity change %1 m/s, severity %2)", dv.ToString(5, 1), f.ToString(4, 2));
	}

	//------------------------------------------------------------------------------------------------
	protected void KillOccupants(Instigator instigator)
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Owner.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!mgr)
			return;

		array<IEntity> occupants = {};
		mgr.GetOccupants(occupants);
		foreach (IEntity occupant : occupants)
		{
			SCR_CharacterDamageManagerComponent dmg = SCR_CharacterDamageManagerComponent.Cast(occupant.FindComponent(SCR_CharacterDamageManagerComponent));
			if (dmg)
				dmg.Kill(instigator);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The wheel brakes (parking brake set or engine off, on the ground) are applied by A29_FlightComponent.
	//! Touching down with the gear not fully down is modelled as a belly landing: propeller strike destroys the engine and the hull takes damage.
	protected void CheckBellyLanding(IEntity owner)
	{
		if (m_bBellyDamageApplied || m_fGearPos > 0.95 || !HasWeightOnWheels())
			return;

		Physics physics = owner.GetPhysics();
		if (!physics || physics.GetVelocity().Length() < m_fBellyLandingSpeed)
			return;

		m_bBellyDamageApplied = true;
		if (Replication.IsServer())
			ApplyBellyLanding();
		else
			Rpc(RpcSrv_BellyLanding);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcSrv_BellyLanding()
	{
		ApplyBellyLanding();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: propeller strike destroys the engine, the hull is damaged.
	protected void ApplyBellyLanding()
	{
		if (!m_DamageMgr)
			return;

		HitZone engine = m_DamageMgr.GetHitZoneByName("Engine_01");
		if (engine)
			engine.SetHealthScaled(0);

		HitZone hull = m_DamageMgr.GetDefaultHitZone();
		if (hull)
			hull.SetHealthScaled(Math.Min(hull.GetHealthScaled(), 0.3));
	}
}
