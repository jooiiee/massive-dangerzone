//! Connects the A-29 to Aviation Toolkit (JSBSim, FGFDMExec): pilot input (simple A-29 keys) -> flight controls,
//! A29_SystemsComponent state (gear, flaps, airbrake, engine, parking brake) -> flight model on every machine, flight
//! model state -> animation signals. Replaces the toolkit's AircraftInputComponent (its F2-F7 lever keys), so it also
//! hands the vehicle to the pilot's client (GiveExt) like that component does.
[ComponentEditorProps(category: "GameScripted/A29", description: "A-29 flight: pilot input and systems state into the Aviation Toolkit flight model.")]
class A29_FlightComponentClass : ScriptGameComponentClass
{
}

class A29_FlightComponent : ScriptGameComponent
{
	[Attribute("A29FlightContext", desc: "Input context activated for the local pilot.", category: "Input")]
	protected string m_sContext;

	[Attribute("0.5", desc: "Throttle lever rate while Shift/Ctrl is held (per second).", category: "Input")]
	protected float m_fThrottleRate;

	[Attribute("4", desc: "Keyboard stick/rudder slew rate (full travel per second = this value).", category: "Input")]
	protected float m_fKeySlewRate;

	[Attribute("0.6", desc: "Expo of analog stick inputs (pitch, roll): 0 = linear, 1 = cubic. Small stick movements get finer, full stick stays full (gamepad thumbsticks have a short throw).", category: "Input")]
	protected float m_fStickExpo;

	[Attribute("0.6", desc: "Expo of analog rudder input (pedals, gamepad).", category: "Input")]
	protected float m_fRudderExpo;

	[Attribute("0.05", desc: "Deadzone of analog inputs (fraction of full travel) - a resting thumbstick does not move the controls.", category: "Input")]
	protected float m_fDeadzone;

	[Attribute("3", desc: "Ground speed (m/s) up to which nose-wheel steering has full authority.", category: "Steering")]
	protected float m_fSteerFadeStart;

	[Attribute("17", desc: "Speed range (m/s) over which nose-wheel steering fades to the minimum.", category: "Steering")]
	protected float m_fSteerFadeRange;

	[Attribute("0.08", desc: "Nose-wheel steering authority left at high speed (0..1).", category: "Steering")]
	protected float m_fSteerMinFactor;

	[Attribute("0.3", desc: "Engine RPM signal (0..1, A29_EngineRPM) at which the flight model's engine catches during a start.", category: "Engine")]
	protected float m_fEngineCatchRPM;

	[Attribute("25", desc: "Control surface angle (deg) shown for full stick/rudder on machines that do not simulate the aircraft.", category: "Signals")]
	protected float m_fProxySurfaceDeg;

	[Attribute("4.3", desc: "Flap travel rate (deg/s) of the flap animation (JSBSim: 15 deg in 4 s, then 15 deg in 3 s).", category: "Signals")]
	protected float m_fFlapRateDeg;

	protected IEntity m_Owner;
	protected FGFDMExec m_FDM;
	protected FDMRpl m_FdmRpl;
	protected RplComponent m_Rpl;
	protected A29_SystemsComponent m_Systems;
	protected SignalsManagerComponent m_SignalsMgr;
	protected InputManager m_InputMgr;

	protected int m_iSigAileron = -1;
	protected int m_iSigElevator = -1;
	protected int m_iSigRudder = -1;
	protected int m_iSigFlap = -1;

	// local pilot input
	protected float m_fPitch;
	protected float m_fRoll;
	protected float m_fYaw;
	protected float m_fThrottle;
	protected bool m_bThrottleAxisEngaged;
	protected float m_fThrottleAxisRef = -999;
	protected float m_fSentPitch = -9;
	protected float m_fSentRoll = -9;
	protected float m_fSentYaw = -9;
	protected float m_fSentThrottle = -9;
	protected float m_fSentBrake = -9;

	// test override (scripted flight)
	protected bool m_bInputOverride;
	protected float m_fOverridePitch;
	protected float m_fOverrideRoll;
	protected float m_fOverrideYaw;
	protected float m_fOverrideBrake;

	// engine
	protected bool m_bEngineStartIssued;

	protected float m_fFlapAngle;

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
		m_FDM = FGFDMExec.Cast(owner.FindComponent(FGFDMExec));
		m_FdmRpl = FDMRpl.Cast(owner.FindComponent(FDMRpl));
		m_Rpl = RplComponent.Cast(owner.FindComponent(RplComponent));
		m_Systems = A29_SystemsComponent.Cast(owner.FindComponent(A29_SystemsComponent));
		m_SignalsMgr = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		if (!System.IsConsoleApp())
			m_InputMgr = GetGame().GetInputManager();

		if (m_SignalsMgr)
		{
			m_iSigAileron = m_SignalsMgr.AddOrFindSignal("AileronAngle");
			m_iSigElevator = m_SignalsMgr.AddOrFindSignal("ElevatorAngle");
			m_iSigRudder = m_SignalsMgr.AddOrFindSignal("RudderAngle");
			m_iSigFlap = m_SignalsMgr.AddOrFindSignal("FlapAngle");
		}

		EventHandlerManagerComponent events = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
		BaseCompartmentManagerComponent crew = BaseCompartmentManagerComponent.Cast(owner.FindComponent(BaseCompartmentManagerComponent));
		if (events && crew)
		{
			events.RegisterScriptHandler("OnCompartmentEntered", crew, OnCompartmentEntered);
			events.RegisterScriptHandler("OnCompartmentLeft", crew, OnCompartmentLeft);
		}

		if (!m_FDM)
			Print("[A29] A29_FlightComponent: no FGFDMExec on the aircraft - flight disabled", LogLevel.ERROR);
	}

	//------------------------------------------------------------------------------------------------
	FGFDMExec GetFDM() { return m_FDM; }

	//------------------------------------------------------------------------------------------------
	//! Scripted flight (tests): replaces the pilot's stick, rudder and toe brakes. Throttle via SetThrottle.
	void SetInputOverride(bool enable, float pitch = 0, float roll = 0, float yaw = 0, float brake = 0)
	{
		m_bInputOverride = enable;
		m_fOverridePitch = Math.Clamp(pitch, -1, 1);
		m_fOverrideRoll = Math.Clamp(roll, -1, 1);
		m_fOverrideYaw = Math.Clamp(yaw, -1, 1);
		m_fOverrideBrake = Math.Clamp(brake, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Throttle lever 0..1. Call on the pilot's machine or the server.
	void SetThrottle(float throttle)
	{
		m_fThrottle = Math.Clamp(throttle, 0, 1);
		ApplyThrottle();
	}

	//------------------------------------------------------------------------------------------------
	float GetThrottle() { return m_fThrottle; }

	//------------------------------------------------------------------------------------------------
	//! Any landing gear leg in contact with the ground (flight model gear).
	bool HasWeightOnWheels()
	{
		if (!m_FDM)
			return false;

		FGGroundReaction ground = m_FDM.GetGroundReactions();
		if (!ground)
			return false;

		for (int i = 0, n = ground.GetGearCount(); i < n; i++)
		{
			FGGear gear = ground.GetGear(i);
			if (gear && gear.GetWOW())
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The flight model's engine runs (it can stop on its own: no fuel, damage).
	bool IsFlightEngineRunning()
	{
		FGEngine engine = GetEngine();
		return engine && engine.GetRunning();
	}

	//------------------------------------------------------------------------------------------------
	//! Engine RPM of the flight model (crankshaft).
	float GetFlightEngineRPM()
	{
		FGPistonEngine piston = FGPistonEngine.Cast(GetEngine());
		if (!piston)
			return 0;

		return piston.getRPM();
	}

	//------------------------------------------------------------------------------------------------
	protected FGEngine GetEngine()
	{
		if (!m_FDM || !m_FDM.GetPropulsion() || m_FDM.GetPropulsion().GetEngineCount() == 0)
			return null;

		return m_FDM.GetPropulsion().GetEngine(0);
	}

	//------------------------------------------------------------------------------------------------
	//! The flight model runs here (server, or the client the pilot owns the aircraft on).
	protected bool IsSimulatingHere()
	{
		return Replication.IsServer() || (m_Rpl && m_Rpl.IsOwner());
	}

	//------------------------------------------------------------------------------------------------
	// Ownership: the pilot's client predicts the aircraft (the toolkit's FGFDMExec simulates on the server and on
	// the owner) and may send its input RPCs. Same hand-off as the toolkit's AircraftInputComponent.
	//------------------------------------------------------------------------------------------------
	protected void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if (!Replication.IsServer() || !m_Rpl)
			return;

		BaseCompartmentSlot slot = mgr.FindCompartment(slotID, managerId);
		if (!A29_PilotUtil.IsPilotSlot(slot))
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(occupant);
		PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (pc)
			m_Rpl.GiveExt(pc.GetRplIdentity(), false);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		if (!Replication.IsServer() || !m_Rpl)
			return;

		BaseCompartmentSlot slot = mgr.FindCompartment(slotID, managerId);
		if (!A29_PilotUtil.IsPilotSlot(slot))
			return;

		m_Rpl.GiveExt(RplIdentity.Local(), false);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_FDM || !m_FDM.GetFCS())
			return;

		bool localPilot = A29_PilotUtil.IsLocalPilot(owner);
		if (localPilot || m_bInputOverride)
			UpdatePilotInput(timeSlice, localPilot);

		ApplySystemsState();
		UpdateEngine();
		UpdateBrakes(localPilot);
		UpdateSteering();
		UpdateSignals(timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	//! Nose-wheel steering follows the rudder command, faded with ground speed (full below ~18 km/h, 15 % from
	//! ~110 km/h) so the rudder pedals do not swerve the aircraft at take-off speed. The toolkit's rudder RPC sets
	//! the unfaded value; this runs every frame where the flight model simulates and replaces it.
	protected void UpdateSteering()
	{
		if (!IsSimulatingHere())
			return;

		float speed = 0;
		Physics physics = m_Owner.GetPhysics();
		if (physics)
			speed = physics.GetVelocity().Length();

		float fade = Math.Clamp(1 - (speed - m_fSteerFadeStart) / Math.Max(m_fSteerFadeRange, 1), m_fSteerMinFactor, 1);
		m_FDM.GetFCS().SetDsCmd(m_FDM.GetFCS().GetDrCmd() * fade);
	}

	//------------------------------------------------------------------------------------------------
	protected static float MoveTowards(float current, float target, float maxDelta)
	{
		if (current < target)
			return Math.Min(current + maxDelta, target);

		return Math.Max(current - maxDelta, target);
	}

	//------------------------------------------------------------------------------------------------
	//! Keys give 0 / +-1 and are slewed; fractional values (joystick, gamepad) are followed directly through a
	//! deadzone and an expo curve.
	protected float Slew(float current, float raw, float timeSlice, float expo)
	{
		raw = Math.Clamp(raw, -1, 1);
		float magnitude = Math.AbsFloat(raw);
		if (magnitude > 0.001 && magnitude < 0.999)
			return ShapeAnalogInput(raw, expo);

		return MoveTowards(current, raw, m_fKeySlewRate * timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	//! Deadzone, then expo: y = x * (1 - e + e * x^2) (sign kept, full travel stays full).
	protected float ShapeAnalogInput(float value, float expo)
	{
		float magnitude = Math.AbsFloat(value);
		if (magnitude <= m_fDeadzone)
			return 0;

		float x = (magnitude - m_fDeadzone) / Math.Max(1 - m_fDeadzone, 0.01);
		float e = Math.Clamp(expo, 0, 1);
		float y = x * (1 - e + e * x * x);
		if (value < 0)
			return -y;

		return y;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetAction(string action)
	{
		if (!m_InputMgr)
			return 0;

		return m_InputMgr.GetActionValue(action);
	}

	//------------------------------------------------------------------------------------------------
	// Sign conventions (same as the toolkit / JSBSim): elevator command +1 = nose DOWN (W, stick forward),
	// aileron command +1 = roll RIGHT (D), rudder command +1 = yaw LEFT (Q).
	//------------------------------------------------------------------------------------------------
	protected void UpdatePilotInput(float timeSlice, bool localPilot)
	{
		float pitch;
		float roll;
		float yaw;
		if (m_bInputOverride)
		{
			pitch = m_fOverridePitch;
			roll = m_fOverrideRoll;
			yaw = m_fOverrideYaw;
			m_fPitch = pitch;
			m_fRoll = roll;
			m_fYaw = yaw;
		}
		else
		{
			if (m_InputMgr && !m_InputMgr.IsContextActive(m_sContext))
				m_InputMgr.ActivateContext(m_sContext);

			m_fPitch = Slew(m_fPitch, GetAction("A29_Pitch"), timeSlice, m_fStickExpo);
			m_fRoll = Slew(m_fRoll, GetAction("A29_Roll"), timeSlice, m_fStickExpo);
			m_fYaw = Slew(m_fYaw, GetAction("A29_Yaw"), timeSlice, m_fRudderExpo);
			UpdateThrottleInput(timeSlice);
		}

		FGFCS fcs = m_FDM.GetFCS();
		fcs.SetDeCmd(m_fPitch);
		fcs.SetDaCmd(m_fRoll);
		fcs.SetDrCmd(m_fYaw);

		if (!m_FdmRpl || Replication.IsServer())
			return;

		// replicate (unreliable): only on change, the toolkit's Request* also set the local command
		if (Math.AbsFloat(m_fPitch - m_fSentPitch) > 0.002)
		{
			m_fSentPitch = m_fPitch;
			m_FdmRpl.RequestDeInput(m_fPitch);
		}

		if (Math.AbsFloat(m_fRoll - m_fSentRoll) > 0.002)
		{
			m_fSentRoll = m_fRoll;
			m_FdmRpl.RequestDaInput(m_fRoll);
		}

		if (Math.AbsFloat(m_fYaw - m_fSentYaw) > 0.002)
		{
			m_fSentYaw = m_fYaw;
			m_FdmRpl.RequestDrInput(m_fYaw);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Shift/Ctrl move the lever; a joystick throttle axis takes over once it is moved (PFC-style: axis -1 = full).
	protected void UpdateThrottleInput(float timeSlice)
	{
		float up = GetAction("A29_ThrottleUp");
		float down = GetAction("A29_ThrottleDown");
		float axis = GetAction("A29_ThrottleAxis");

		if (m_bThrottleAxisEngaged && (up > 0.5 || down > 0.5))
		{
			m_bThrottleAxisEngaged = false;
			m_fThrottleAxisRef = axis;
		}

		if (!m_bThrottleAxisEngaged)
		{
			if (m_fThrottleAxisRef < -900)
				m_fThrottleAxisRef = axis;
			else if (Math.AbsFloat(axis - m_fThrottleAxisRef) > 0.05)
				m_bThrottleAxisEngaged = true;
		}

		float throttle = m_fThrottle;
		if (m_bThrottleAxisEngaged)
			throttle = 0.5 - axis * 0.5;
		else
			throttle += (up - down) * m_fThrottleRate * timeSlice;

		throttle = Math.Clamp(throttle, 0, 1);
		if (throttle != m_fThrottle)
		{
			m_fThrottle = throttle;
			ApplyThrottle();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyThrottle()
	{
		if (!m_FDM || !m_FDM.GetFCS())
			return;

		m_FDM.GetFCS().SetThrottleCmd(0, m_fThrottle);
		if (m_FdmRpl && !Replication.IsServer() && Math.AbsFloat(m_fThrottle - m_fSentThrottle) > 0.002)
		{
			m_fSentThrottle = m_fThrottle;
			m_FdmRpl.RequestNewThrottle(0, m_fThrottle);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Gear, flaps and airbrake come from A29_SystemsComponent (replicated to everybody), so every machine sets
	//! the same flight-control commands. Flaps: JSBSim detents 0 / 0.5 / 1 = 0 / 15 / 30 deg.
	protected void ApplySystemsState()
	{
		if (!m_Systems)
			return;

		FGFCS fcs = m_FDM.GetFCS();
		float gear = 0;
		if (m_Systems.IsGearDown())
			gear = 1;

		fcs.SetGearCmd(gear);
		fcs.SetDfCmd(m_Systems.GetFlapsSetting() * 0.5);
		fcs.SetDsbCmd(m_Systems.GetAirbrakePosition());
	}

	//------------------------------------------------------------------------------------------------
	//! A29_SystemsComponent owns the engine switch and the turbine spool (A29_EngineRPM). The flight model's piston
	//! engine (PT6 stand-in) is warm-started once the spool passes m_fEngineCatchRPM and stopped (magnetos off)
	//! with the switch. Runs where the flight model simulates.
	protected void UpdateEngine()
	{
		if (!m_Systems || !IsSimulatingHere())
			return;

		FGEngine engine = GetEngine();
		FGPistonEngine piston = FGPistonEngine.Cast(engine);
		if (!piston)
			return;

		if (!m_Systems.IsEngineOn())
		{
			m_bEngineStartIssued = false;
			if (piston.GetMagnetos() != 0)
				piston.SetMagnetos(0);

			return;
		}

		if (m_bEngineStartIssued || m_Systems.GetEngineRPM() < m_fEngineCatchRPM)
			return;

		m_bEngineStartIssued = true;
		FGPropertyTree tree = m_FDM.GetPropertyTRee();
		if (tree)
		{
			// AL_PistonEngine sparks only with the master ignition on; the fuel selector defaults to OFF (-1).
			SetProperty(tree, "propulsion/ignition-master", 1);
			SetProperty(tree, "propulsion/engine0/engine-fuel-tank-id", 0);
		}

		FGFCS fcs = m_FDM.GetFCS();
		fcs.SetMixtureCmd(0, 1);
		fcs.SetPropAdvanceCmd(0, 1);
		engine.InitRunning();
		PrintFormat("[A29] flight model engine started (server %1)", Replication.IsServer());
	}

	//------------------------------------------------------------------------------------------------
	//! FGPropertyTree.Insert ignores existing keys and SetProperty ignores missing ones.
	protected static void SetProperty(FGPropertyTree tree, string path, float value)
	{
		tree.Insert(path, value, true);
		tree.SetProperty(path, value);
	}

	//------------------------------------------------------------------------------------------------
	//! Toe brakes (Space) plus the parking brake (set, or engine off) on the ground. The pilot's client predicts and
	//! sends its brake to the server; with no remote pilot the server applies the parking brake itself.
	protected void UpdateBrakes(bool localPilot)
	{
		if (!IsSimulatingHere())
			return;

		float brake = 0;
		if (m_bInputOverride)
			brake = m_fOverrideBrake;
		else if (localPilot)
			brake = Math.Clamp(GetAction("A29_Brake"), 0, 1);

		if (m_Systems && (m_Systems.IsParkBrakeSet() || !m_Systems.IsEngineOn()) && HasWeightOnWheels())
			brake = 1;

		bool remotePilotOwns = Replication.IsServer() && m_Rpl && !m_Rpl.IsOwner();
		if (remotePilotOwns)
			return;     // the pilot's client sends its brake (FDMRpl.RequestBrake)

		FGFCS fcs = m_FDM.GetFCS();
		fcs.SetLBrake(brake);
		fcs.SetRBrake(brake);
		if (m_FdmRpl && !Replication.IsServer() && Math.AbsFloat(brake - m_fSentBrake) > 0.01)
		{
			m_fSentBrake = brake;
			m_FdmRpl.RequestBrake(BrakeGroup.bgLeft, brake);
			m_FdmRpl.RequestBrake(BrakeGroup.bgRight, brake);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static float ReadDeg(FGPropertyTree tree, string path)
	{
		if (!tree.HasProperty(path))
			return 0;

		return tree.GetProperty(path) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	//! Control surface angles (deg) for A29_VisualsComponent's hinges and the stick. Where the flight model runs,
	//! the real surface positions; elsewhere the replicated commands. Same signs as the PFC era: ElevatorAngle < 0 =
	//! nose up, AileronAngle > 0 = roll right, RudderAngle < 0 = yaw right, FlapAngle > 0 = down.
	protected void UpdateSignals(float timeSlice)
	{
		if (!m_SignalsMgr)
			return;

		FGFCS fcs = m_FDM.GetFCS();
		float elevator;
		float aileron;
		float rudder;
		FGPropertyTree tree = m_FDM.GetPropertyTRee();
		if (IsSimulatingHere() && tree)
		{
			// the toolkit's FGFCS only copies the flap position back (GetDePos/GetDaLPos/GetDrPos stay 0): read the
			// channel outputs from the property tree
			elevator = ReadDeg(tree, "fcs/elevator-pos-rad");
			aileron = ReadDeg(tree, "fcs/left-aileron-pos-rad");
			rudder = ReadDeg(tree, "fcs/rudder-pos-rad");
		}
		else
		{
			elevator = fcs.GetDeCmd() * m_fProxySurfaceDeg;
			aileron = fcs.GetDaCmd() * m_fProxySurfaceDeg;
			rudder = fcs.GetDrCmd() * m_fProxySurfaceDeg;
		}

		float flapTarget = 0;
		if (m_Systems)
			flapTarget = m_Systems.GetFlapsTargetDeg();

		m_fFlapAngle = MoveTowards(m_fFlapAngle, flapTarget, m_fFlapRateDeg * timeSlice);

		m_SignalsMgr.SetSignalValue(m_iSigElevator, elevator);
		m_SignalsMgr.SetSignalValue(m_iSigAileron, aileron);
		m_SignalsMgr.SetSignalValue(m_iSigRudder, rudder);
		m_SignalsMgr.SetSignalValue(m_iSigFlap, m_fFlapAngle);
	}
}
