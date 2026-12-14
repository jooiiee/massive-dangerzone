//! One rotating part of the A-29 model: a bone rotated about a model-space hinge axis by a signal.
[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sBone")]
class A29_BoneHinge
{
	[Attribute("", desc: "Bone (node) name in the model.")]
	string m_sBone;

	[Attribute("1 0 0", desc: "Hinge axis in model space (normalised internally).")]
	vector m_vAxis;

	[Attribute("", desc: "Signal driving the hinge (SignalsManagerComponent).")]
	string m_sSignal;

	[Attribute("1", desc: "Degrees of rotation per unit of signal.")]
	float m_fScale;

	[Attribute("0", desc: "Offset (deg) added after scaling.")]
	float m_fOffset;

	[Attribute("-180", desc: "Minimum angle (deg).")]
	float m_fMin;

	[Attribute("180", desc: "Maximum angle (deg).")]
	float m_fMax;

	[Attribute("0", desc: "Signal is 0..1 where 1 means 'rest pose' (e.g. gear down). Angle = (1 - signal) * scale.")]
	bool m_bInvertUnit;

	int m_iBone = -1;
	int m_iSignal = -1;
}

//! Wheel rolling with the ground speed while the aircraft is on the ground (gear down, low height).
[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sBone")]
class A29_WheelSpin
{
	[Attribute("", desc: "Bone (node) name of the wheel.")]
	string m_sBone;

	[Attribute("0.3", desc: "Tyre radius (m).")]
	float m_fRadius;

	[Attribute("1 0 0", desc: "Axle axis in model space.")]
	vector m_vAxis;

	int m_iBone = -1;
	bool m_bValid;
	float m_fAngle;
}

//! Client side visuals of the A-29: control surfaces, propeller and prop blur, landing gear,
//! airbrake, canopy, stick, wheels, and the pilot's gun pipper / bomb CCIP cue.
[ComponentEditorProps(category: "GameScripted/A29", description: "A-29 model animation (bones driven by signals) and pilot aiming cues.")]
class A29_VisualsComponentClass : ScriptGameComponentClass
{
}

class A29_VisualsComponent : ScriptGameComponent
{
	[Attribute(desc: "Hinged parts driven by signals.")]
	protected ref array<ref A29_BoneHinge> m_aHinges;

	[Attribute(desc: "Wheels spun from the wheel simulation.")]
	protected ref array<ref A29_WheelSpin> m_aWheels;

	[Attribute("prop", desc: "Propeller bone.", category: "Propeller")]
	protected string m_sPropBone;

	[Attribute("0 0 1", desc: "Propeller spin axis in model space.", category: "Propeller")]
	protected vector m_vPropAxis;

	[Attribute("A29_EngineRPM", desc: "Normalised engine RPM signal (0..1, published by A29_SystemsComponent).", category: "Propeller")]
	protected string m_sPropRPMSignal;

	[Attribute("2000", desc: "Propeller RPM at signal value 1.", category: "Propeller")]
	protected float m_fPropMaxRPM;

	[Attribute("28", desc: "Largest displayed blade rotation per frame (deg). The real rate (up to 200 deg per frame at 60 fps) aliases on a 4-blade propeller and looks frozen or reversed; capping it keeps a visible forward spin.", params: "1 44", category: "Propeller")]
	protected float m_fPropMaxStepDeg;

	[Attribute("", desc: "Named mesh of the solid propeller, if it is part of this model (the A-29 blades are a separate entity in the 'Prop' slot on the propeller bone).", category: "Propeller")]
	protected string m_sPropMesh;

	[Attribute("", desc: "Named mesh of the blur disc, if it is part of this model.", category: "Propeller")]
	protected string m_sPropBlurMesh;

	[Attribute("PropBlur", desc: "Name prefix of the blur disc layer slots (PropBlur1, PropBlur2, ...): faint stacked copies switched on one by one, so the disc fades in.", category: "Propeller")]
	protected string m_sPropBlurSlot;

	[Attribute("4", desc: "Number of blur disc layers.", category: "Propeller")]
	protected int m_iPropBlurLayers;

	[Attribute("1", desc: "Show the propeller blur disc at all.", category: "Propeller")]
	protected bool m_bShowPropBlur;

	[Attribute("0.15", desc: "RPM fraction at which the blur disc starts to fade in (first layer).", category: "Propeller")]
	protected float m_fBlurThreshold;

	[Attribute("0.45", desc: "RPM fraction at which the blur disc is fully faded in (all layers).", category: "Propeller")]
	protected float m_fBlurFullRPM;

	[Attribute("compass", desc: "Bone of the standby compass card (rotated by the aircraft heading).", category: "Compass")]
	protected string m_sCompassBone;

	[Attribute("compass_rear", desc: "Bone of the rear-seat compass card (same heading).", category: "Compass")]
	protected string m_sCompassRearBone;

	[Attribute("adi", desc: "Bone of the attitude indicator ball (centre display of the main panel), turned by pitch and bank.", category: "Compass")]
	protected string m_sAdiBone;

	[Attribute("asi", desc: "Bone of the airspeed indicator needle (right display).", category: "Instruments")]
	protected string m_sAsiBone;

	[Attribute("400", desc: "Airspeed (km/h) at the end of the dial scale.", category: "Instruments")]
	protected float m_fAsiMaxKmh;

	[Attribute("300", desc: "Dial sweep (deg) from 0 to the end of the scale, symmetric about 12 o'clock.", category: "Instruments")]
	protected float m_fAsiSweepDeg;

	[Attribute("Lamp", desc: "Name prefix of the annunciator lamp slots (Lamp1..Lamp10). Left column: 1 FLAPS T/O, 2 FLAPS LDG, 3 GEAR UP, 4 GEAR DOWN, 5 AIRBRAKE; right: 6 PARK BRAKE, 7 LOW FUEL, 8 ENGINE, 9 GEAR (warning, flashing), 10 STALL (flashing).", category: "Instruments")]
	protected string m_sLampSlot;

	[Attribute("Lcd", desc: "Slot of the up-front panel LCD model (selected weapon and ammo, drawn through a render target).", category: "Instruments")]
	protected string m_sLcdSlot;

	[Attribute("12,7 MM MG", desc: "LCD name of the gun weapon group.", category: "Instruments")]
	protected string m_sLcdGunName;

	[Attribute("70 MM RKT", desc: "LCD name of the rocket weapon group.", category: "Instruments")]
	protected string m_sLcdRocketName;

	[Attribute("MK 82 BOMB", desc: "LCD name of the bomb weapon group.", category: "Instruments")]
	protected string m_sLcdBombName;

	[Attribute("0.15", desc: "LOW FUEL lamp below this fuel fraction.", category: "Instruments")]
	protected float m_fLowFuelFraction;

	[Attribute("14", desc: "STALL lamp above this angle of attack (deg); the wing stalls at 17.5.", category: "Instruments")]
	protected float m_fStallWarnAoA;

	[Attribute("150", desc: "GEAR warning below this height above ground (m) ...", category: "Instruments")]
	protected float m_fGearWarnAgl;

	[Attribute("200", desc: "... and below this speed (km/h), with the gear not down.", category: "Instruments")]
	protected float m_fGearWarnKmh;

	[Attribute("1", desc: "Rotation direction of the compass card (1 or -1).", category: "Compass")]
	protected float m_fCompassSign;

	[Attribute("1", desc: "Show the gun pipper / bomb CCIP to the pilot.", category: "Aiming")]
	protected bool m_bShowAimCues;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Pipper texture.", params: "edds imageset", category: "Aiming")]
	protected ResourceName m_sPipperTexture;

	[Attribute("0 1.48 1.42", desc: "Gun line origin in model space (centreline at muzzle height).", category: "Aiming")]
	protected vector m_vGunOrigin;

	[Attribute("600", desc: "Gun pipper range (m).", category: "Aiming")]
	protected float m_fGunRange;

	[Attribute("890", desc: "Gun muzzle velocity (m/s).", category: "Aiming")]
	protected float m_fGunMuzzleVelocity;

	[Attribute("1000", desc: "Rocket pipper range (m).", category: "Aiming")]
	protected float m_fRocketRange;

	[Attribute("520", desc: "Average rocket velocity used for the rocket pipper (m/s).", category: "Aiming")]
	protected float m_fRocketVelocity;

	[Attribute("0 0.95 0.25", desc: "Bomb release point in model space (average of the inner stations).", category: "Aiming")]
	protected vector m_vBombOrigin;

	[Attribute("0", desc: "Weapon group index of the guns (see the hardpoint FireModeManager).", category: "Aiming")]
	protected int m_iGunGroup;

	[Attribute("1", desc: "Weapon group index of the rockets.", category: "Aiming")]
	protected int m_iRocketGroup;

	[Attribute("2", desc: "Weapon group index of the bombs.", category: "Aiming")]
	protected int m_iBombGroup;

	[Attribute("1", desc: "Feed the helicopter sound graph signals (engine RPM, airspeed, bank; MainRotorRPM=0 disables rotor blade slap).", category: "Sound")]
	protected bool m_bRelaySoundSignals;

	[Attribute("1", desc: "EngineRPM sound signal = normalised RPM * this.", category: "Sound")]
	protected float m_fEngineRPMSignalScale;

	[Attribute("SOUND_TURBINE_LP SOUND_MAINROTOR_LP SOUND_TAILROTOR_LP", desc: "Looping engine sound events (A29_Engine.acp) started with the engine switch and stopped when the turbine has spooled down. The signals above shape them.", category: "Sound")]
	protected string m_sEngineLoopEvents;

	[Attribute("0.02", desc: "Turbine RPM (0..1) below which the engine loops stop after a shut-down.", category: "Sound")]
	protected float m_fEngineLoopStopRPM;

	[Attribute("0", desc: "Print bone diagnostics to the log on init.")]
	protected bool m_bDebug;

	protected IEntity m_Owner;
	protected SignalsManagerComponent m_SignalsMgr;
	protected int m_iPropBone = -1;
	protected bool m_bPropValid;
	protected float m_fPropAngle;
	protected float m_fPropDebugAngle = -1;

	//------------------------------------------------------------------------------------------------
	//! Test hook: hold the propeller at a fixed angle (deg), negative = normal animation.
	void SetPropDebugAngle(float deg)
	{
		m_fPropDebugAngle = deg;
	}

	protected float m_fHingeDebugDeg;
	protected int m_iCompassBone = -1;
	protected bool m_bCompassValid;
	protected int m_iCompassRearBone = -1;
	protected bool m_bCompassRearValid;
	protected int m_iAdiBone = -1;
	protected bool m_bAdiValid;
	protected int m_iAsiBone = -1;
	protected bool m_bAsiValid;
	protected ref array<IEntity> m_aLamps = {};
	protected bool m_bLampsResolved;
	protected int m_iLampMask = -1;
	protected int m_iLampDebugMask = -1;
	protected float m_fLampClock;
	protected SCR_FuelManagerComponent m_LampFuel;
	protected SCR_DamageManagerComponent m_LampDamage;

	//------------------------------------------------------------------------------------------------
	//! Test hook: force the annunciator lamps (bit 0 = lamp 1); negative = real state.
	void SetLampDebugMask(int mask) { m_iLampDebugMask = mask; }
	protected bool m_bAdiDebug;
	protected float m_fAdiDebugPitch;
	protected float m_fAdiDebugBank;

	//------------------------------------------------------------------------------------------------
	//! Test hook: show a fixed attitude (deg) on the attitude indicator; enable = false for the real one.
	void SetAdiDebug(bool enable, float pitch = 0, float bank = 0)
	{
		m_bAdiDebug = enable;
		m_fAdiDebugPitch = pitch;
		m_fAdiDebugBank = bank;
	}
	protected float m_fCompassDebugHeading = -1;

	//------------------------------------------------------------------------------------------------
	//! Test hook: show a fixed heading (deg) on the compass, negative = real heading.
	void SetCompassDebugHeading(float deg)
	{
		m_fCompassDebugHeading = deg;
	}

	//------------------------------------------------------------------------------------------------
	//! Magnetic-free compass heading of the aircraft (deg, 0 = north = world +Z, clockwise).
	float GetHeading()
	{
		vector fwd = m_Owner.VectorToParent(vector.Forward);
		return Math.Repeat(Math.Atan2(fwd[0], fwd[2]) * Math.RAD2DEG, 360);
	}

	//------------------------------------------------------------------------------------------------
	//! Test hook: add a fixed angle (deg) to every control-surface hinge (not the gear), 0 = off.
	void SetHingeDebugAngle(float deg)
	{
		m_fHingeDebugDeg = deg;
	}
	protected int m_iSigPropRPM = -1;
	protected int m_iPropMesh = -1;
	protected int m_iPropBlurMesh = -1;
	protected bool m_bBlurred;
	protected bool m_bBlurInit;
	protected ref array<IEntity> m_aPropBlurLayers = {};
	protected int m_iBlurLayersShown = -1;
	protected bool m_bBlurEntityResolved;
	protected int m_iSigSndMainRotorRPM = -1;
	protected int m_iSigSndTailRotor = -1;
	protected int m_iSigSndRotorScaled = -1;
	protected int m_iSigSndAirSpeed = -1;
	protected int m_iSigSndRoll = -1;
	protected int m_iSigSndEngineRPM = -1;
	protected ref map<int, ref array<A29_BoneHinge>> m_mHingesPerBone = new map<int, ref array<A29_BoneHinge>>();

	protected Widget m_wAimRoot;
	protected ImageWidget m_wPipper;
	protected ImageWidget m_wCCIP;
	protected SCR_FireModeManagerComponent m_FireModeMgr;
	protected float m_fFireModeLookup;

	// up-front panel LCD (selected weapon and ammo): a render target the A29_Part_lcd material samples ("$rendertarget")
	protected IEntity m_LcdEntity;
	protected Widget m_wLcdRoot;
	protected RTTextureWidget m_wLcd;
	protected TextWidget m_wLcdLine1;
	protected TextWidget m_wLcdLine2;
	protected bool m_bLcdShown = true;
	protected string m_sLcdText;
	protected TextWidget m_wFlight;
	protected ref array<ImageWidget> m_aLadder = {};
	protected ref array<int> m_aLadderPitch = {};

	[Attribute("0", desc: "Show a speed / altitude / climb text line to the pilot (off: airspeed is on the instrument panel).", category: "Aiming")]
	protected bool m_bShowFlightHud;

	[Attribute("0", desc: "Also draw a horizon with a pitch ladder over the view (off: the attitude indicator is in the panel).", category: "Aiming")]
	protected bool m_bShowHudLadder;

	[Attribute("1", desc: "Show the throttle lever position as a text line to the pilot (temporary, user 2026-10-16 - moves to the instrument cluster later).", category: "Aiming")]
	protected bool m_bShowThrottle;

	protected TextWidget m_wThrottle;
	protected A29_FlightComponent m_Flight;
	protected int m_iLastGroup = -2;
	protected float m_fStatusTimer;
	protected A29_SystemsComponent m_Systems;

	static const ResourceName STATUS_FONT = "{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt";
	static const int LCD_W = 512;           // render target size (px), same aspect as the LCD quad (0.105 x 0.029 m)
	static const int LCD_H = 144;

	//------------------------------------------------------------------------------------------------
	//! Test hook: the two LCD lines as shown ("line 1|line 2"), empty while the LCD is off.
	string GetLcdText()
	{
		return m_sLcdText;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_Owner = owner;
		if (System.IsConsoleApp())
			return;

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
		m_SignalsMgr = SignalsManagerComponent.Cast(owner.FindComponent(SignalsManagerComponent));
		m_Systems = A29_SystemsComponent.Cast(owner.FindComponent(A29_SystemsComponent));
		Animation anim = owner.GetAnimation();
		if (!anim)
		{
			Print("[A29_Visuals] entity has no animation instance - model has no bones?", LogLevel.WARNING);
			return;
		}

		if (m_bDebug)
		{
			array<string> names = {};
			anim.GetBoneNames(names);
			foreach (string n : names)
			{
				vector m[4];
				anim.GetBoneMatrix(anim.GetBoneIndex(n), m);
				PrintFormat("[A29_Visuals] bone %1 pos %2 x %3 y %4 z %5", n, m[3], m[0], m[1], m[2]);
			}
		}

		array<string> boneNames = {};
		anim.GetBoneNames(boneNames);

		if (m_aHinges)
		{
			foreach (A29_BoneHinge h : m_aHinges)
			{
				h.m_iBone = anim.GetBoneIndex(h.m_sBone);
				h.m_vAxis = h.m_vAxis.Normalized();
				if (m_SignalsMgr && h.m_sSignal != string.Empty)
					h.m_iSignal = m_SignalsMgr.AddOrFindSignal(h.m_sSignal);

				if (m_bDebug)
					PrintFormat("[A29_Visuals] hinge %1 -> bone index %2 signal %3", h.m_sBone, h.m_iBone, h.m_iSignal);

				if (!boneNames.Contains(h.m_sBone))
				{
					PrintFormat("[A29_Visuals] missing bone %1", h.m_sBone, level: LogLevel.WARNING);
					continue;
				}

				array<A29_BoneHinge> list = m_mHingesPerBone.Get(h.m_iBone);
				if (!list)
				{
					list = {};
					m_mHingesPerBone.Insert(h.m_iBone, list);
				}

				list.Insert(h);
			}
		}

		if (m_aWheels)
		{
			foreach (A29_WheelSpin w : m_aWheels)
			{
				w.m_iBone = anim.GetBoneIndex(w.m_sBone);
				w.m_bValid = boneNames.Contains(w.m_sBone);
				w.m_vAxis = w.m_vAxis.Normalized();
			}
		}

		m_iCompassBone = anim.GetBoneIndex(m_sCompassBone);
		m_bCompassValid = boneNames.Contains(m_sCompassBone);
		m_iCompassRearBone = anim.GetBoneIndex(m_sCompassRearBone);
		m_bCompassRearValid = boneNames.Contains(m_sCompassRearBone);
		m_iAdiBone = anim.GetBoneIndex(m_sAdiBone);
		m_bAdiValid = boneNames.Contains(m_sAdiBone);
		m_iAsiBone = anim.GetBoneIndex(m_sAsiBone);
		m_bAsiValid = boneNames.Contains(m_sAsiBone);
		m_iPropBone = anim.GetBoneIndex(m_sPropBone);
		m_bPropValid = boneNames.Contains(m_sPropBone);
		m_iPropMesh = anim.GetNamedMeshIndex(m_sPropMesh);
		m_iPropBlurMesh = anim.GetNamedMeshIndex(m_sPropBlurMesh);
		m_vPropAxis = m_vPropAxis.Normalized();
		if (m_SignalsMgr)
		{
			m_iSigPropRPM = m_SignalsMgr.FindSignal(m_sPropRPMSignal);
			if (m_bRelaySoundSignals)
			{
				m_iSigSndMainRotorRPM = m_SignalsMgr.AddOrFindSignal("MainRotorRPM");
				m_iSigSndTailRotor = m_SignalsMgr.AddOrFindSignal("TailRotorRPMScaled");
				m_iSigSndRotorScaled = m_SignalsMgr.AddOrFindSignal("MainRotorRPMScaled");
				m_iSigSndAirSpeed = m_SignalsMgr.AddOrFindSignal("AirSpeed");
				m_iSigSndRoll = m_SignalsMgr.AddOrFindSignal("RollAngle");
				m_iSigSndEngineRPM = m_SignalsMgr.AddOrFindSignal("EngineRPM");
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		StopEngineLoops();
		DestroyAimCues();
		m_LcdEntity = null;
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void ResolvePropBlurEntity(IEntity owner)
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots)
		{
			m_bBlurEntityResolved = true;
			return;
		}

		m_aPropBlurLayers.Clear();
		for (int i = 1; i <= m_iPropBlurLayers; i++)
		{
			EntitySlotInfo slot = slots.GetSlotByName(m_sPropBlurSlot + i);
			if (!slot)
				continue;

			IEntity layer = slot.GetAttachedEntity();
			if (!layer)
				return;     // not spawned yet, retry next frame

			m_aPropBlurLayers.Insert(layer);
		}

		m_bBlurEntityResolved = true;
		m_iBlurLayersShown = -1;    // apply the current state to the layers
	}

	//------------------------------------------------------------------------------------------------
	// Right-hand display: airspeed needle and the annunciator lamps (lit overlays switched visible)
	//------------------------------------------------------------------------------------------------
	protected void ResolveLamps(IEntity owner)
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots)
		{
			m_bLampsResolved = true;
			return;
		}

		m_aLamps.Clear();
		m_Systems = A29_SystemsComponent.Cast(owner.FindComponent(A29_SystemsComponent));
		m_LampFuel = SCR_FuelManagerComponent.Cast(owner.FindComponent(SCR_FuelManagerComponent));
		m_LampDamage = SCR_DamageManagerComponent.Cast(owner.FindComponent(SCR_DamageManagerComponent));
		for (int i = 1; i <= 10; i++)
		{
			EntitySlotInfo slot = slots.GetSlotByName(m_sLampSlot + i);
			IEntity lamp;
			if (slot)
			{
				lamp = slot.GetAttachedEntity();
				if (!lamp)
					return;     // not spawned yet, retry next frame
			}

			m_aLamps.Insert(lamp);
		}

		EntitySlotInfo lcdSlot = slots.GetSlotByName(m_sLcdSlot);
		if (lcdSlot)
		{
			m_LcdEntity = lcdSlot.GetAttachedEntity();
			if (!m_LcdEntity)
				return;     // not spawned yet, retry next frame
		}

		// the LCD model only shows while it has a render target (local pilot); otherwise the printed nav screen shows
		ShowLcd(m_wLcd != null);
		m_bLampsResolved = true;
		m_iLampMask = -1;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateInstruments(IEntity owner, Animation anim, float timeSlice)
	{
		vector velocity;
		Physics physics = owner.GetPhysics();
		if (physics)
			velocity = physics.GetVelocity();

		float kmh = velocity.Length() * 3.6;
		if (m_bAsiValid)
		{

			// 12 o'clock (bind pose) = middle of the scale; clockwise = faster; positive bone angle = anticlockwise
			float clockwise = (Math.Clamp(kmh, 0, m_fAsiMaxKmh * 1.05) / m_fAsiMaxKmh - 0.5) * m_fAsiSweepDeg;
			vector needle[4];
			AxisAngleMatrix(vector.Forward, -clockwise, needle);
			anim.SetBoneMatrix(owner, m_iAsiBone, needle);
		}

		if (!m_bLampsResolved)
			ResolveLamps(owner);

		if (!m_Systems || m_aLamps.IsEmpty())
			return;

		// flashing warnings (2 Hz)
		m_fLampClock += timeSlice;
		bool flashOn = Math.Repeat(m_fLampClock, 0.5) < 0.25;

		int mask = 0;
		int flaps = m_Systems.GetFlapsSetting();
		float gear = m_Systems.GetGearPosition();
		bool airborne = !m_Systems.HasWeightOnWheels();
		if (flaps == 1)
			mask |= 1 << 0;
		if (flaps == 2)
			mask |= 1 << 1;
		if (gear < 0.01)
			mask |= 1 << 2;
		// GEAR DOWN: steady when locked down, flashing while the gear is in transit (not locked up or down)
		if (gear > 0.99 || (gear >= 0.01 && flashOn))
			mask |= 1 << 3;
		if (m_Systems.GetAirbrakePosition() > 0.05)
			mask |= 1 << 4;
		if (m_Systems.IsParkBrakeSet())
			mask |= 1 << 5;
		if (m_LampFuel && m_LampFuel.GetTotalMaxFuel() > 0 && m_LampFuel.GetTotalFuel() / m_LampFuel.GetTotalMaxFuel() < m_fLowFuelFraction)
			mask |= 1 << 6;

		// ENGINE: badly damaged, or stopped while the aircraft moves
		bool engineBad = !m_Systems.IsEngineOn() && kmh > 36;
		if (m_LampDamage)
		{
			HitZone engineZone = m_LampDamage.GetHitZoneByName("Engine_01");
			if (engineZone && engineZone.GetHealthScaled() < 0.5)
				engineBad = true;
		}
		if (engineBad)
			mask |= 1 << 7;

		float agl = owner.GetOrigin()[1] - owner.GetWorld().GetSurfaceY(owner.GetOrigin()[0], owner.GetOrigin()[2]);
		if (flashOn && airborne && gear < 0.99 && agl < m_fGearWarnAgl && kmh < m_fGearWarnKmh)
			mask |= 1 << 8;

		vector localVel = owner.VectorToLocal(velocity);
		float aoa = Math.Atan2(-localVel[1], Math.Max(localVel[2], 0.1)) * Math.RAD2DEG;
		if (flashOn && airborne && kmh > 30 && aoa > m_fStallWarnAoA)
			mask |= 1 << 9;

		if (m_iLampDebugMask >= 0)
			mask = m_iLampDebugMask;

		if (mask == m_iLampMask)
			return;

		m_iLampMask = mask;
		foreach (int i, IEntity lamp : m_aLamps)
		{
			if (!lamp)
				continue;

			if (mask & (1 << i))
				lamp.SetFlags(EntityFlags.VISIBLE, true);
			else
				lamp.ClearFlags(EntityFlags.VISIBLE, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Rotation matrix about a unit axis (Rodrigues), rows are the rotated basis vectors.
	static void AxisAngleMatrix(vector axis, float deg, out vector mat[4])
	{
		float rad = deg * Math.DEG2RAD;
		float c = Math.Cos(rad);
		float s = Math.Sin(rad);
		float t = 1 - c;
		float x = axis[0], y = axis[1], z = axis[2];
		mat[0] = Vector(t * x * x + c,     t * x * y + s * z, t * x * z - s * y);
		mat[1] = Vector(t * x * y - s * z, t * y * y + c,     t * y * z + s * x);
		mat[2] = Vector(t * x * z + s * y, t * y * z - s * x, t * z * z + c);
		mat[3] = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Multiply(vector a[4], vector b[4], out vector res[4])
	{
		vector a3[3] = {a[0], a[1], a[2]};
		vector b3[3] = {b[0], b[1], b[2]};
		vector r3[3];
		Math3D.MatrixMultiply3(a3, b3, r3);
		res[0] = r3[0];
		res[1] = r3[1];
		res[2] = r3[2];
		res[3] = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	protected float SignalValue(int id)
	{
		if (!m_SignalsMgr || id == -1)
			return 0;

		return m_SignalsMgr.GetSignalValue(id);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		Animation anim = owner.GetAnimation();
		if (!anim)
			return;

		// hinged parts (several hinges may drive one bone, e.g. the stick)
		vector mat[4];
		vector part[4];
		vector tmp[4];
		foreach (int bone, array<A29_BoneHinge> list : m_mHingesPerBone)
		{
			Math3D.MatrixIdentity4(mat);
			foreach (A29_BoneHinge h : list)
			{
				float v = SignalValue(h.m_iSignal);
				if (h.m_bInvertUnit)
					v = 1 - v;

				float deg = Math.Clamp(v * h.m_fScale + h.m_fOffset, h.m_fMin, h.m_fMax);
				if (m_fHingeDebugDeg != 0 && h.m_sSignal != "A29_Gear")
					deg += m_fHingeDebugDeg;
				AxisAngleMatrix(h.m_vAxis, deg, part);
				Multiply(mat, part, tmp);
				mat[0] = tmp[0];
				mat[1] = tmp[1];
				mat[2] = tmp[2];
			}

			anim.SetBoneMatrix(owner, bone, mat);
		}

		// propeller: the blades always turn (display rate capped per frame), the blur disc is an overlay
		float rpm = SignalValue(m_iSigPropRPM);
		if (m_bPropValid)
		{
			float step = Math.Min(rpm * m_fPropMaxRPM * 6.0 * timeSlice, m_fPropMaxStepDeg);
			m_fPropAngle = Math.Repeat(m_fPropAngle + step, 360);
			if (m_fPropDebugAngle >= 0)
				m_fPropAngle = m_fPropDebugAngle;

			AxisAngleMatrix(m_vPropAxis, m_fPropAngle, mat);
			anim.SetBoneMatrix(owner, m_iPropBone, mat);
		}

		if (!m_bBlurEntityResolved)
			ResolvePropBlurEntity(owner);

		bool blur = m_bShowPropBlur && rpm >= m_fBlurThreshold;
		if (blur != m_bBlurred || !m_bBlurInit)
		{
			m_bBlurred = blur;
			m_bBlurInit = true;
			if (m_iPropMesh >= 0)
				anim.ShowMesh(m_iPropMesh, true);

			if (m_iPropBlurMesh >= 0)
				anim.ShowMesh(m_iPropBlurMesh, blur);
		}

		// fade-in: one more layer per step between the start and full RPM
		int layers = 0;
		int count = m_aPropBlurLayers.Count();
		if (m_bShowPropBlur && count > 0 && rpm >= m_fBlurThreshold)
		{
			float span = Math.Max(m_fBlurFullRPM - m_fBlurThreshold, 0.01);
			int step = Math.Floor((rpm - m_fBlurThreshold) / span * (count - 1) + 0.0001);
			layers = Math.ClampInt(1 + step, 1, count);
		}

		if (layers != m_iBlurLayersShown)
		{
			m_iBlurLayersShown = layers;
			foreach (int i, IEntity layer : m_aPropBlurLayers)
			{
				if (!layer)
					continue;

				if (i < layers)
					layer.SetFlags(EntityFlags.VISIBLE, true);
				else
					layer.ClearFlags(EntityFlags.VISIBLE, true);
			}
		}

		// standby compass: the card turns so the heading is under the lubber mark
		if (m_bCompassValid || m_bCompassRearValid)
		{
			float heading = GetHeading();
			if (m_fCompassDebugHeading >= 0)
				heading = m_fCompassDebugHeading;

			AxisAngleMatrix(vector.Forward, m_fCompassSign * heading, mat);
			if (m_bCompassValid)
				anim.SetBoneMatrix(owner, m_iCompassBone, mat);

			if (m_bCompassRearValid)
				anim.SetBoneMatrix(owner, m_iCompassRearBone, mat);
		}

		// attitude indicator: the ball stays level with the world - nose up turns it down (more sky), a right
		// bank turns it anticlockwise as the pilot sees it (pitch first, then bank about the viewing axis)
		if (m_bAdiValid)
		{
			vector up = owner.VectorToParent(vector.Up);
			vector fwd = owner.VectorToParent(vector.Forward);
			vector rgt = owner.VectorToParent(vector.Right);
			float pitchDeg = Math.Asin(Math.Clamp(fwd[1], -1, 1)) * Math.RAD2DEG;
			float bankDeg = Math.Atan2(-rgt[1], up[1]) * Math.RAD2DEG;
			if (m_bAdiDebug)
			{
				pitchDeg = m_fAdiDebugPitch;
				bankDeg = m_fAdiDebugBank;
			}

			vector pitchMat[4];
			vector bankMat[4];
			vector adiMat[4];
			AxisAngleMatrix(vector.Right, -pitchDeg, pitchMat);
			AxisAngleMatrix(vector.Forward, bankDeg, bankMat);
			Multiply(pitchMat, bankMat, adiMat);
			anim.SetBoneMatrix(owner, m_iAdiBone, adiMat);
		}

		UpdateInstruments(owner, anim, timeSlice);

		// wheels
		if (m_aWheels)
		{
			// rolling: forward ground speed / radius, only with the gear down near the ground (works on proxies too,
			// where the flight model's weight-on-wheels is not computed)
			float rollSpeed = 0;
			Physics wheelPhys = owner.GetPhysics();
			if (wheelPhys && m_Systems && m_Systems.GetGearPosition() > 0.99 && A29_PilotUtil.GetAltitudeAGL(owner) < 2.5)
				rollSpeed = owner.VectorToLocal(wheelPhys.GetVelocity())[2];

			foreach (A29_WheelSpin w : m_aWheels)
			{
				if (!w.m_bValid)
					continue;

				w.m_fAngle += rollSpeed / Math.Max(w.m_fRadius, 0.05) * Math.RAD2DEG * timeSlice;
				w.m_fAngle = Math.Repeat(w.m_fAngle, 360);
				AxisAngleMatrix(w.m_vAxis, w.m_fAngle, mat);
				anim.SetBoneMatrix(owner, w.m_iBone, mat);
			}
		}

		if (m_bRelaySoundSignals && m_SignalsMgr)
			RelaySoundSignals(owner, rpm);

		UpdateEngineSound(owner, rpm);
		UpdateAimCues(owner, timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	// Engine sound. Vanilla VehicleSoundComponent starts the engine sound from a car/helicopter controller's engine
	// state; the Aviation Toolkit aircraft has none, so the events are played here (as the AeroLabs C-47 does):
	// switch on -> start sounds + loops, switch off -> shut-down sound, loops end once the turbine has spooled down.
	// Runs on every machine from the replicated engine switch.
	//------------------------------------------------------------------------------------------------
	protected SoundComponent m_EngineSound;
	protected ref array<AudioHandle> m_aEngineLoops = {};
	protected bool m_bEngineSoundOn;
	protected bool m_bEngineSoundResolved;

	//------------------------------------------------------------------------------------------------
	protected void UpdateEngineSound(IEntity owner, float rpmNorm)
	{
		if (!m_bEngineSoundResolved)
		{
			m_bEngineSoundResolved = true;
			m_EngineSound = SoundComponent.Cast(owner.FindComponent(SoundComponent));
		}

		if (!m_EngineSound || !m_Systems)
			return;

		bool on = m_Systems.IsEngineOn();
		if (on && !m_bEngineSoundOn)
		{
			m_bEngineSoundOn = true;
			m_EngineSound.SoundEvent("SOUND_SWITCH_ENGINE_ON");
			m_EngineSound.SoundEvent("SOUND_ENGINE_ON");
			if (m_aEngineLoops.IsEmpty())
			{
				array<string> events = {};
				m_sEngineLoopEvents.Split(" ", events, true);
				foreach (string ev : events)
				{
					m_aEngineLoops.Insert(m_EngineSound.SoundEvent(ev));
				}
			}
		}
		else if (!on && m_bEngineSoundOn)
		{
			m_bEngineSoundOn = false;
			m_EngineSound.SoundEvent("SOUND_SWITCH_ENGINE_OFF");
			m_EngineSound.SoundEvent("SOUND_ENGINE_OFF");
		}

		if (!m_bEngineSoundOn && !m_aEngineLoops.IsEmpty() && rpmNorm < m_fEngineLoopStopRPM)
			StopEngineLoops();
	}

	//------------------------------------------------------------------------------------------------
	protected void StopEngineLoops()
	{
		if (m_EngineSound)
		{
			foreach (AudioHandle handle : m_aEngineLoops)
			{
				m_EngineSound.Terminate(handle);
			}
		}

		m_aEngineLoops.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void RelaySoundSignals(IEntity owner, float rpmNorm)
	{
		float kmh = 0;
		Physics physics = owner.GetPhysics();
		if (physics)
			kmh = physics.GetVelocity().Length() * 3.6;

		vector up = owner.VectorToParent(vector.Up);
		vector right = owner.VectorToParent(vector.Right);
		float bankDeg = Math.Atan2(-right[1], up[1]) * Math.RAD2DEG;

		m_SignalsMgr.SetSignalValue(m_iSigSndMainRotorRPM, 0);
		m_SignalsMgr.SetSignalValue(m_iSigSndTailRotor, SignalValue(m_iSigSndRotorScaled));
		m_SignalsMgr.SetSignalValue(m_iSigSndAirSpeed, kmh);
		m_SignalsMgr.SetSignalValue(m_iSigSndRoll, bankDeg);
		m_SignalsMgr.SetSignalValue(m_iSigSndEngineRPM, rpmNorm * m_fEngineRPMSignalScale);
	}

	//------------------------------------------------------------------------------------------------
	// Aiming cues
	//------------------------------------------------------------------------------------------------
	protected void CreateAimCues()
	{
		if (m_wAimRoot)
			return;

		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return;

		m_wAimRoot = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 5);
		FrameSlot.SetAnchorMin(m_wAimRoot, 0, 0);
		FrameSlot.SetAnchorMax(m_wAimRoot, 1, 1);
		FrameSlot.SetOffsets(m_wAimRoot, 0, 0, 0, 0);

		m_wPipper = CreateCue(ws, Color.FromRGBA(90, 255, 120, 230), 72);
		m_wCCIP = CreateCue(ws, Color.FromRGBA(255, 210, 60, 230), 56);
		m_wFlight = CreateStatusLine(ws, -184, 24);
		m_wThrottle = CreateStatusLine(ws, -150, 24);

		// horizon (0) and pitch ladder rungs every 10 deg up to 30: two segments each, gap in the middle
		m_aLadder.Clear();
		m_aLadderPitch.Clear();
		if (!m_bShowHudLadder)
			return;

		foreach (int pitchDeg : {0, 10, -10, 20, -20, 30, -30})
		{
			int alpha = 200;
			if (pitchDeg < 0)
				alpha = 120;

			for (int side = 0; side < 2; side++)
			{
				ImageWidget seg = ImageWidget.Cast(ws.CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.STRETCH | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOWRAP, Color.FromRGBA(90, 255, 120, alpha), 6, m_wAimRoot));
				if (!seg)
					continue;

				FrameSlot.SetAnchorMin(seg, 0, 0);
				FrameSlot.SetAnchorMax(seg, 0, 0);
				FrameSlot.SetAlignment(seg, 0.5, 0.5);
				seg.SetPivot(0.5, 0.5);
				seg.SetVisible(false);
				m_aLadder.Insert(seg);
				m_aLadderPitch.Insert(pitchDeg);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Speed / altitude / climb line and the horizon + pitch ladder, projected into the world like a HUD:
	//! each rung is a direction at that pitch along the aircraft heading, so bank and head movement show.
	protected void UpdateFlightHud(IEntity owner, vector velocity, BaseWorld world)
	{
		if (!m_wFlight)
			return;

		bool show = m_bShowFlightHud;
		m_wFlight.SetVisible(show);
		if (!show)
		{
			foreach (ImageWidget hide : m_aLadder)
				hide.SetVisible(false);

			return;
		}

		float agl = A29_PilotUtil.GetAltitudeAGL(owner);

		int speedKmh = Math.Round(velocity.Length() * 3.6);
		int altitude = Math.Round(owner.GetOrigin()[1]);
		string line = string.Format("SPD %1 km/h   ALT %2 m", speedKmh, altitude);
		if (agl >= 0)
		{
			int aglM = Math.Round(agl);
			line += string.Format("   AGL %1 m", aglM);
		}

		float vs = velocity[1];
		string vsText = vs.ToString(1, 1);
		if (vs >= 0)
			vsText = "+" + vsText;

		m_wFlight.SetText(line + "   VS " + vsText + " m/s");

		CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
		if (!cam)
			return;

		vector camMat[4];
		cam.GetWorldTransform(camMat);
		vector heading = owner.VectorToParent(vector.Forward);
		heading[1] = 0;
		if (heading.LengthSq() < 0.001)
			return;

		heading.Normalize();
		vector right = Vector(heading[2], 0, -heading[0]);
		for (int i = 0; i < m_aLadder.Count(); i++)
		{
			ImageWidget seg = m_aLadder[i];
			int pitchDeg = m_aLadderPitch[i];
			float rad = pitchDeg * Math.DEG2RAD;
			vector dir = heading * Math.Cos(rad) + vector.Up * Math.Sin(rad);
			vector p0 = camMat[3] + dir * 2000;
			vector c = GetGame().GetWorkspace().ProjWorldToScreen(p0, world);
			vector c2 = GetGame().GetWorkspace().ProjWorldToScreen(p0 + right * 100, world);
			if (c[2] <= 0 || c2[2] <= 0)
			{
				seg.SetVisible(false);
				continue;
			}

			float ang = Math.Atan2(c2[1] - c[1], c2[0] - c[0]);
			float len = 70;
			float gap = 70;
			if (pitchDeg == 0)
			{
				len = 170;
				gap = 60;
			}

			float offset = gap + len * 0.5;
			if (i % 2 == 0)
				offset = -offset;

			FrameSlot.SetSize(seg, len, 3);
			FrameSlot.SetPos(seg, c[0] + Math.Cos(ang) * offset, c[1] + Math.Sin(ang) * offset);
			seg.SetRotation(ang * Math.RAD2DEG);
			seg.SetVisible(true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Throttle lever position for the pilot (aim cues exist only for the local pilot).
	protected void UpdateThrottleHud(IEntity owner)
	{
		if (!m_wThrottle)
			return;

		if (!m_Flight)
			m_Flight = A29_FlightComponent.Cast(owner.FindComponent(A29_FlightComponent));

		bool show = m_bShowThrottle && m_Flight;
		m_wThrottle.SetVisible(show);
		if (!show)
			return;

		int percent = Math.Round(m_Flight.GetThrottle() * 100);
		m_wThrottle.SetText("THROTTLE " + percent.ToString() + " %");
	}

	//------------------------------------------------------------------------------------------------
	protected TextWidget CreateStatusLine(WorkspaceWidget ws, float y, int size)
	{
		TextWidget text = TextWidget.Cast(ws.CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOWRAP, Color.FromRGBA(90, 255, 120, 240), 7, m_wAimRoot));
		if (!text)
			return null;

		text.SetFont(STATUS_FONT);
		text.SetExactFontSize(size);
		FrameSlot.SetAnchorMin(text, 0.5, 1);
		FrameSlot.SetAnchorMax(text, 0.5, 1);
		FrameSlot.SetAlignment(text, 0.5, 0.5);
		FrameSlot.SetSizeToContent(text, true);
		FrameSlot.SetPos(text, 0, y);
		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Rounds / tubes left in the weapon slots of the selected group.
	protected int GroupAmmo()
	{
		array<int> indices = {};
		m_FireModeMgr.GetCurrentWeaponIndices(indices);
		array<Managed> slots = {};
		m_FireModeMgr.GetOwner().FindComponents(WeaponSlotComponent, slots);
		int total;
		foreach (Managed m : slots)
		{
			WeaponSlotComponent slot = WeaponSlotComponent.Cast(m);
			if (!slot || !indices.Contains(slot.GetWeaponSlotIndex()))
				continue;

			array<BaseMuzzleComponent> muzzles = {};
			slot.GetMuzzlesList(muzzles);
			foreach (BaseMuzzleComponent muzzle : muzzles)
			{
				if (!muzzle)
					continue;

				BaseMagazineComponent mag = muzzle.GetMagazine();
				if (mag && !RocketEjectorMuzzleComponent.Cast(muzzle))
					total += mag.GetAmmoCount();
				else
					total += muzzle.GetAmmoCount();
			}
		}

		return total;
	}

	//------------------------------------------------------------------------------------------------
	//! Up-front panel LCD: an RTTextureWidget rendered onto the A29_Part_lcd slot model, only while the local player
	//! flies the aircraft (the vanilla ballistic table gadget works the same way).
	protected void CreateLcd()
	{
		if (m_wLcd || !m_LcdEntity || m_LcdEntity.IsDeleted())
			return;

		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return;

		int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wLcdRoot = ws.CreateWidget(WidgetType.FrameWidgetTypeID, flags, Color.FromInt(Color.WHITE), 0);
		if (!m_wLcdRoot)
			return;

		FrameSlot.SetPos(m_wLcdRoot, 0, 0);
		FrameSlot.SetSize(m_wLcdRoot, LCD_W, LCD_H);
		m_wLcd = RTTextureWidget.Cast(ws.CreateWidget(WidgetType.RTTextureWidgetTypeID, flags, Color.FromInt(Color.WHITE), 0, m_wLcdRoot));
		if (!m_wLcd)
		{
			DestroyLcd();
			return;
		}

		FrameSlot.SetPos(m_wLcd, 0, 0);
		FrameSlot.SetSize(m_wLcd, LCD_W, LCD_H);

		// dark green screen background, then two lines of green text
		ImageWidget back = ImageWidget.Cast(ws.CreateWidget(WidgetType.ImageWidgetTypeID, flags | WidgetFlags.STRETCH, Color.FromRGBA(6, 24, 10, 255), 0, m_wLcd));
		if (back)
		{
			FrameSlot.SetAnchorMin(back, 0, 0);
			FrameSlot.SetAnchorMax(back, 1, 1);
			FrameSlot.SetOffsets(back, 0, 0, 0, 0);
		}

		m_wLcdLine1 = CreateLcdLine(ws, 12);
		m_wLcdLine2 = CreateLcdLine(ws, 76);
		m_wLcd.SetMaxFPS(10);
		m_wLcd.SetRenderTarget(m_LcdEntity);
		m_sLcdText = string.Empty;
		m_iLastGroup = -2;
		ShowLcd(true);
	}

	//------------------------------------------------------------------------------------------------
	protected TextWidget CreateLcdLine(WorkspaceWidget ws, float y)
	{
		TextWidget text = TextWidget.Cast(ws.CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOWRAP, Color.FromRGBA(90, 255, 120, 255), 1, m_wLcd));
		if (!text)
			return null;

		text.SetFont(STATUS_FONT);
		text.SetExactFontSize(54);
		FrameSlot.SetPos(text, 20, y);
		FrameSlot.SetSizeToContent(text, true);
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyLcd()
	{
		if (m_wLcd && m_LcdEntity && !m_LcdEntity.IsDeleted())
			m_wLcd.RemoveRenderTarget(m_LcdEntity);

		if (m_wLcdRoot)
			m_wLcdRoot.RemoveFromHierarchy();

		m_wLcdRoot = null;
		m_wLcd = null;
		m_wLcdLine1 = null;
		m_wLcdLine2 = null;
		m_sLcdText = string.Empty;
		ShowLcd(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowLcd(bool show)
	{
		if (!m_LcdEntity || m_LcdEntity.IsDeleted() || show == m_bLcdShown)
			return;

		m_bLcdShown = show;
		if (show)
			m_LcdEntity.SetFlags(EntityFlags.VISIBLE, true);
		else
			m_LcdEntity.ClearFlags(EntityFlags.VISIBLE, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Selected weapon (short name) and the rounds / rockets / bombs left (+ ripple quantity) on the LCD.
	protected void UpdateLcd(int group, float timeSlice)
	{
		CreateLcd();
		if (!m_wLcdLine1 || !m_wLcdLine2)
			return;

		m_fStatusTimer -= timeSlice;
		if (m_fStatusTimer > 0 && group == m_iLastGroup)
			return;

		m_iLastGroup = group;
		m_fStatusTimer = 0.2;
		string line1 = "NO WEAPON";
		string line2;
		if (m_FireModeMgr && group >= 0)
		{
			int ammo = GroupAmmo();
			int ripple = m_FireModeMgr.GetRippleQuantity();
			if (group == m_iGunGroup)
			{
				line1 = m_sLcdGunName;
				line2 = string.Format("%1 RDS", ammo);
			}
			else if (group == m_iRocketGroup)
			{
				line1 = m_sLcdRocketName;
				line2 = string.Format("%1 RKT   RIPPLE %2", ammo, ripple);
			}
			else if (group == m_iBombGroup)
			{
				line1 = m_sLcdBombName;
				line2 = string.Format("%1 BOMB   RIPPLE %2", ammo, ripple);
			}
			else
			{
				m_FireModeMgr.GetWeaponGroupID(line1);
				line1.ToUpper();
				line2 = ammo.ToString();
			}
		}

		string text = line1 + "|" + line2;
		if (text == m_sLcdText)
			return;

		m_sLcdText = text;
		m_wLcdLine1.SetText(line1);
		m_wLcdLine2.SetText(line2);
	}

	//------------------------------------------------------------------------------------------------
	protected ImageWidget CreateCue(WorkspaceWidget ws, Color color, float size)
	{
		ImageWidget img = ImageWidget.Cast(ws.CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.STRETCH | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOWRAP, color, 6, m_wAimRoot));
		if (!img)
			return null;

		if (m_sPipperTexture)
			img.LoadImageTexture(0, m_sPipperTexture);

		FrameSlot.SetAnchorMin(img, 0, 0);
		FrameSlot.SetAnchorMax(img, 0, 0);
		FrameSlot.SetAlignment(img, 0.5, 0.5);
		FrameSlot.SetSize(img, size, size);
		img.SetVisible(false);
		return img;
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyAimCues()
	{
		if (m_wAimRoot)
			m_wAimRoot.RemoveFromHierarchy();

		m_wAimRoot = null;
		m_wPipper = null;
		m_wCCIP = null;
		m_wFlight = null;
		m_wThrottle = null;
		m_aLadder.Clear();
		m_aLadderPitch.Clear();
		m_iLastGroup = -2;
		DestroyLcd();
	}

	//------------------------------------------------------------------------------------------------
	protected int GetSelectedWeaponGroup()
	{
		if (!m_FireModeMgr)
		{
			m_fFireModeLookup -= 1;
			if (m_fFireModeLookup > 0)
				return -1;

			m_fFireModeLookup = 30;
			SlotManagerComponent slots = SlotManagerComponent.Cast(m_Owner.FindComponent(SlotManagerComponent));
			if (slots)
			{
				array<EntitySlotInfo> infos = {};
				slots.GetSlotInfos(infos);
				foreach (EntitySlotInfo info : infos)
				{
					IEntity attached = info.GetAttachedEntity();
					if (attached && !m_FireModeMgr)
						m_FireModeMgr = SCR_FireModeManagerComponent.Cast(attached.FindComponent(SCR_FireModeManagerComponent));
				}
			}

			IEntity child = m_Owner.GetChildren();
			while (child && !m_FireModeMgr)
			{
				m_FireModeMgr = SCR_FireModeManagerComponent.Cast(child.FindComponent(SCR_FireModeManagerComponent));
				child = child.GetSibling();
			}

			if (!m_FireModeMgr)
				return -1;
		}

		string name;
		return m_FireModeMgr.GetWeaponGroupID(name);
	}

	//------------------------------------------------------------------------------------------------
	protected bool PlaceCue(ImageWidget cue, vector worldPos, BaseWorld world)
	{
		if (!cue)
			return false;

		vector screen = GetGame().GetWorkspace().ProjWorldToScreen(worldPos, world);
		if (screen[2] <= 0)
		{
			cue.SetVisible(false);
			return false;
		}

		FrameSlot.SetPos(cue, screen[0], screen[1]);
		cue.SetVisible(true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateAimCues(IEntity owner, float timeSlice)
	{
		if (!m_bShowAimCues || !A29_PilotUtil.IsLocalPilot(owner))
		{
			if (m_wAimRoot)
				DestroyAimCues();

			return;
		}

		CreateAimCues();
		if (!m_wPipper || !m_wCCIP)
			return;

		BaseWorld world = owner.GetWorld();
		Physics physics = owner.GetPhysics();
		vector velocity = vector.Zero;
		if (physics)
			velocity = physics.GetVelocity();

		int group = GetSelectedWeaponGroup();
		UpdateLcd(group, timeSlice);
		UpdateFlightHud(owner, velocity, world);
		UpdateThrottleHud(owner);
		vector fwd = owner.VectorToParent(vector.Forward);
		float gravity = 9.81;

		// gun / rocket pipper: point on the boresight at range, dropped by gravity over the time of flight
		float range = m_fGunRange;
		float speed = m_fGunMuzzleVelocity;
		if (group == m_iRocketGroup)
		{
			range = m_fRocketRange;
			speed = m_fRocketVelocity;
		}

		if (group == m_iBombGroup)
		{
			m_wPipper.SetVisible(false);
		}
		else
		{
			// rounds inherit the aircraft velocity, so for static targets this is the impact point (CCIP)
			float tof = range / Math.Max(speed + velocity.Length(), 50);
			vector aim = owner.CoordToParent(m_vGunOrigin) + (velocity + fwd * speed) * tof - vector.Up * (0.5 * gravity * tof * tof);
			PlaceCue(m_wPipper, aim, world);
		}

		// bomb CCIP: free fall from the release point with the aircraft's velocity
		if (group != m_iBombGroup || !world)
		{
			m_wCCIP.SetVisible(false);
			return;
		}

		vector p = owner.CoordToParent(m_vBombOrigin);
		vector v = velocity;
		float dt = 0.05;
		bool hit;
		for (int i = 0; i < 800; i++)
		{
			v = v - vector.Up * (gravity * dt);
			v = v * (1 - 0.004 * dt * v.Length() / 100); // light drag
			p = p + v * dt;
			if (p[1] <= world.GetSurfaceY(p[0], p[2]))
			{
				hit = true;
				break;
			}
		}

		if (hit)
			PlaceCue(m_wCCIP, p, world);
		else
			m_wCCIP.SetVisible(false);
	}
}
