//! Bunkern Drive-By v0.1 - see BunkernDriveBy_DevTools/DESIGN.md.
//! Firing position = vanilla no-door get-out to the player's own seat cushion, crouched; the engine's character linking
//! carries him (riding limits: Prefabs/Characters/Core/Character_Base.et); back = vanilla get-in to his reserved seat.
//! The SERVER owns the state; the owner (the player's machine) only asks and then performs the vanilla compartment calls.
//! Every timeout or inconsistency ends in NONE (seated normally or a normal soldier on foot = vanilla, req. 4a).

enum DBY_EState
{
	NONE,
	GOING_OUT,		//!< server approved, owner is getting out to the firing spot
	FIRING,			//!< on the vehicle at his seat, seat reserved for him
	GOING_BACK		//!< owner is getting back into his reserved seat
}

//------------------------------------------------------------------------------------------------
//! Server-side list of characters in a drive-by state + the watchdog tick (every 0.5 s).
class DBY_Manager
{
	protected static ref DBY_Manager s_Instance;
	protected ref array<SCR_CharacterControllerComponent> m_aActive = {};

	//------------------------------------------------------------------------------------------------
	static DBY_Manager Get()
	{
		if (!s_Instance)
		{
			s_Instance = new DBY_Manager();
			GetGame().GetCallqueue().CallLater(s_Instance.Tick, 500, true);
		}

		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		if (s_Instance)
			GetGame().GetCallqueue().Remove(s_Instance.Tick);
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	void Register(SCR_CharacterControllerComponent ctrl)
	{
		if (ctrl && !m_aActive.Contains(ctrl))
			m_aActive.Insert(ctrl);
	}

	//------------------------------------------------------------------------------------------------
	void Unregister(SCR_CharacterControllerComponent ctrl)
	{
		m_aActive.RemoveItem(ctrl);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		array<SCR_CharacterControllerComponent> list = {};
		foreach (SCR_CharacterControllerComponent ctrl : m_aActive)
		{
			if (ctrl)
				list.Insert(ctrl);
		}

		m_aActive.Clear();
		m_aActive.InsertAll(list);
		foreach (SCR_CharacterControllerComponent ctrl : list)
			ctrl.DBY_Watchdog();
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	protected static const float DBY_TRANSITION_TIMEOUT = 3;	//!< s for GOING_OUT / GOING_BACK
	protected static const float DBY_UNLINKED_TIMEOUT = 1.5;	//!< s not linked to his vehicle before FIRING ends
	protected static const float DBY_MAX_DISTANCE = 3;			//!< m from his seat before FIRING ends

	// server
	protected DBY_EState m_eDBY_State;
	protected float m_fDBY_StateTime = -1;
	protected float m_fDBY_UnlinkedSince = -1;
	protected bool m_bDBY_ThenGetOut;
	// server + owner
	protected IEntity m_DBY_Vehicle;
	protected int m_iDBY_SeatId = -1;
	protected int m_iDBY_MgrId = -1;
	// owner
	protected bool m_bDBY_LocalFiring;
	// server: this passenger kneels inside a roofed vehicle (DBY_Cabin)
	protected bool m_bDBY_Cabin;
	// clients: the same, from the cabin broadcast
	protected bool m_bDBY_CabinRemote;
	// owner: the server's rules for this drive-by (DBY_Settings, sent with DBY_RpcDo_Rules)
	protected int m_iDBY_WeaponMask = 15;
	protected float m_fDBY_AccuracyPenalty = 1;
	// server: last back-to-seat request (cabin mode retries while he is still ragdolling)
	protected float m_fDBY_LastBackTry;
	protected const float DBY_CABIN_BACK_TIMEOUT = 8;

	//------------------------------------------------------------------------------------------------
	//! Owner: last resort out of a roofed car whose solid hull is about to come back - stand beside it.
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DBY_RpcDo_Teleport(vector pos)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		if (!character || character.IsInVehicle())
			return;

		vector m[4];
		character.GetWorldTransform(m);
		vector fwd = m[2];
		fwd[1] = 0;
		if (fwd.LengthSq() < 0.01)
			fwd = vector.Forward;
		fwd.Normalize();
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, m);
		m[3] = pos;
		character.Teleport(m);
	}

	//------------------------------------------------------------------------------------------------
	//! Server + owner: the vehicle he rides in drive-by (null when not in drive-by on this machine's knowledge).
	IEntity DBY_GetVehicle()
	{
		if (m_eDBY_State == DBY_EState.NONE && !m_bDBY_LocalFiring)
			return null;

		return m_DBY_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: allowed weapon categories (DBY_Settings.WeaponBit).
	int DBY_WeaponMask()
	{
		return m_iDBY_WeaponMask;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: accuracy penalty multiplier (0 = off).
	float DBY_AccuracyPenalty()
	{
		return m_fDBY_AccuracyPenalty;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DBY_RpcDo_Rules(int weaponMask, float accuracyPenalty)
	{
		m_iDBY_WeaponMask = weaponMask;
		m_fDBY_AccuracyPenalty = accuracyPenalty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: does he carry at least one weapon of an allowed category?
	protected bool DBY_HasAllowedWeapon(ChimeraCharacter character, int mask)
	{
		if (mask == 15)
			return true;

		BaseWeaponManagerComponent wm = BaseWeaponManagerComponent.Cast(character.FindComponent(BaseWeaponManagerComponent));
		if (!wm)
			return false;

		array<IEntity> weapons = {};
		wm.GetWeaponsList(weapons);
		foreach (IEntity w : weapons)
		{
			BaseWeaponComponent wc = BaseWeaponComponent.Cast(w.FindComponent(BaseWeaponComponent));
			if (wc && (DBY_Settings.WeaponBit(wc.GetWeaponType()) & mask))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: in the firing position as far as this machine knows (input contexts, hints).
	bool DBY_IsLocalFiring()
	{
		return m_bDBY_LocalFiring;
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine: kneeling inside a roofed vehicle - the weapon obstruction test is skipped (DBY_Obstruction.c),
	//! it saw the car interior around him and never let the rifle fire (run 27; clipping is accepted, user 2026-10-16).
	bool DBY_SkipsObstruction()
	{
		return m_bDBY_Cabin || m_bDBY_CabinRemote;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: current state (tests, watchdog).
	DBY_EState DBY_GetState()
	{
		return m_eDBY_State;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: U / D-pad down pressed in a cargo seat or in the firing position.
	void DBY_RequestToggle()
	{
		Rpc(DBY_RpcAsk_Toggle);
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: vanilla get-out pressed in the firing position -> back to the seat, then the vanilla get-out.
	void DBY_RequestGetOut()
	{
		Rpc(DBY_RpcAsk_GetOut);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void DBY_RpcAsk_Toggle()
	{
		DBY_ServerToggle(false);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void DBY_RpcAsk_GetOut()
	{
		DBY_ServerToggle(true);
	}

	//------------------------------------------------------------------------------------------------
	protected float DBY_Now()
	{
		return GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	protected void DBY_SetState(DBY_EState state)
	{
		m_eDBY_State = state;
		m_fDBY_StateTime = DBY_Now();
		PrintFormat("[DBY] %1 state %2", GetOwner(), typename.EnumToString(DBY_EState, state));
	}

	//------------------------------------------------------------------------------------------------
	//! Server: start (from a seat) or stop (from the firing position). Requests during a transition are ignored -
	//! the watchdog resolves transitions within DBY_TRANSITION_TIMEOUT.
	protected void DBY_ServerToggle(bool thenGetOut)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		if (!character || GetLifeState() != ECharacterLifeState.ALIVE)
			return;

		if (m_eDBY_State == DBY_EState.NONE)
		{
			if (!thenGetOut)
				DBY_ServerStart(character);
			return;
		}

		if (m_eDBY_State == DBY_EState.FIRING)
			DBY_ServerBack(character, thenGetOut);
	}

	//------------------------------------------------------------------------------------------------
	protected void DBY_ServerStart(ChimeraCharacter character)
	{
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access || !access.IsInCompartment() || access.IsGettingIn() || access.IsGettingOut() || access.IsSwitchingSeatsAnim())
		{
			Rpc(DBY_RpcDo_Hint, "Drive-by is not possible right now.");
			return;
		}

		BaseCompartmentSlot seat = access.GetCompartment();
		if (!seat || seat.GetType() != ECompartmentType.CARGO)
		{
			Rpc(DBY_RpcDo_Hint, "Drive-by is only possible from a passenger seat.");
			return;
		}

		EntitySlotInfo point = seat.GetPassengerPointInfo();
		IEntity seatOwner = seat.GetOwner();
		if (!point || !seatOwner)
			return;

		IEntity vehicle = seatOwner.GetRootParent();
		if (!vehicle)
			vehicle = seatOwner;

		RplComponent vehicleRpl = RplComponent.Cast(vehicle.FindComponent(RplComponent));
		if (!vehicleRpl)
			return;

		// server rules (requirement 21)
		DBY_Settings settings = DBY_Settings.Get();
		string why;
		if (!settings.VehicleAllowed(vehicle, why))
		{
			Rpc(DBY_RpcDo_Hint, why);
			return;
		}

		int weaponMask = settings.WeaponMask();
		if (!DBY_HasAllowedWeapon(character, weaponMask))
		{
			Rpc(DBY_RpcDo_Hint, "You carry no weapon that is allowed for drive-by on this server.");
			return;
		}

		Rpc(DBY_RpcDo_Rules, weaponMask, settings.AccuracyPenalty);

		vector pm[4];
		point.GetWorldTransform(pm);
		vector spot[4];
		vehicle.GetWorldTransform(spot);
		spot[3] = pm[3] + vector.Up * 0.05;

		m_DBY_Vehicle = vehicle;
		m_iDBY_SeatId = seat.GetCompartmentSlotID();
		m_iDBY_MgrId = seat.GetCompartmentMgrID();
		m_bDBY_ThenGetOut = false;
		m_fDBY_UnlinkedSince = -1;
		seat.SetReserved(character);
		DBY_SetState(DBY_EState.GOING_OUT);
		DBY_Manager.Get().Register(this);

		// roofed car: kneel inside on a hidden floor (cabin mode) instead of being pushed onto the roof
		m_bDBY_Cabin = DBY_Cabin.IsRoofed(vehicle, pm[3], character);
		if (m_bDBY_Cabin)
		{
			spot[3] = pm[3] + vector.Up * (0.05 - DBY_Cabin.FLOOR_BELOW_SEAT) + vehicle.VectorToParent(vector.Forward) * DBY_Cabin.KNEEL_FORWARD;
			DBY_Cabin.Enable(vehicle, m_iDBY_SeatId, m_iDBY_MgrId);
			Rpc(DBY_RpcDo_Cabin, vehicleRpl.Id(), m_iDBY_SeatId, m_iDBY_MgrId, true);	// sent before the move (same channel, in order)
			DBY_RecordCabin(true);	// for clients that receive him later
		}

		Rpc(DBY_RpcDo_GoToSpot, vehicleRpl.Id(), m_iDBY_SeatId, m_iDBY_MgrId, spot[0], spot[1], spot[2], spot[3]);
	}

	//------------------------------------------------------------------------------------------------
	protected void DBY_ServerBack(ChimeraCharacter character, bool thenGetOut)
	{
		BaseCompartmentSlot seat = DBY_FindSeat(m_DBY_Vehicle, m_iDBY_SeatId, m_iDBY_MgrId);
		RplComponent vehicleRpl;
		if (m_DBY_Vehicle)
			vehicleRpl = RplComponent.Cast(m_DBY_Vehicle.FindComponent(RplComponent));

		IEntity occupant;
		if (seat)
			occupant = seat.GetOccupant();
		if (!seat || !vehicleRpl || (occupant && occupant != character))
		{
			// seat gone or taken: he simply stays a normal soldier on foot (safe state)
			DBY_ServerEnd("seat not available");
			Rpc(DBY_RpcDo_Hint, "Your seat is not available - you stay where you are.");
			return;
		}

		m_bDBY_ThenGetOut = thenGetOut;
		m_fDBY_LastBackTry = DBY_Now();
		DBY_SetState(DBY_EState.GOING_BACK);
		Rpc(DBY_RpcDo_BackToSeat, vehicleRpl.Id(), m_iDBY_SeatId, m_iDBY_MgrId, thenGetOut);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: back to NONE, reservation released, owner told.
	protected void DBY_ServerEnd(string why)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		BaseCompartmentSlot seat = DBY_FindSeat(m_DBY_Vehicle, m_iDBY_SeatId, m_iDBY_MgrId);
		if (seat && character && seat.IsReservedBy(character))
			seat.SetReserved(null);

		PrintFormat("[DBY] %1 drive-by ended: %2", GetOwner(), why);
		if (m_bDBY_Cabin)
		{
			m_bDBY_Cabin = false;
			DBY_RecordCabin(false);
			DBY_Cabin.Disable(m_DBY_Vehicle, m_iDBY_SeatId, m_iDBY_MgrId);
			RplComponent vehicleRpl;
			if (m_DBY_Vehicle)
				vehicleRpl = RplComponent.Cast(m_DBY_Vehicle.FindComponent(RplComponent));
			if (vehicleRpl)
				Rpc(DBY_RpcDo_Cabin, vehicleRpl.Id(), m_iDBY_SeatId, m_iDBY_MgrId, false);
		}

		DBY_SetState(DBY_EState.NONE);
		m_fDBY_UnlinkedSince = -1;
		DBY_Manager.Get().Unregister(this);
		Rpc(DBY_RpcDo_Ended);
	}

	//------------------------------------------------------------------------------------------------
	//! Server, every 0.5 s while in a drive-by state.
	void DBY_Watchdog()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		if (!character || GetLifeState() != ECharacterLifeState.ALIVE)
		{
			DBY_ServerEnd("dead or unconscious");
			return;
		}

		if (!m_DBY_Vehicle)
		{
			DBY_ServerEnd("vehicle gone");
			return;
		}

		float now = DBY_Now();
		float inState = now - m_fDBY_StateTime;
		switch (m_eDBY_State)
		{
			case DBY_EState.GOING_OUT:
			{
				if (!character.IsInVehicle())
				{
					DBY_SetState(DBY_EState.FIRING);
					m_fDBY_UnlinkedSince = -1;
				}
				else if (inState > DBY_TRANSITION_TIMEOUT)
				{
					DBY_ServerEnd("get-out to the firing spot timed out (still seated)");
				}
				return;
			}

			case DBY_EState.FIRING:
			{
				if (character.IsInVehicle())
				{
					DBY_ServerEnd("in a seat again");
					return;
				}

				vector spot = DBY_SeatPoint();
				if (spot != vector.Zero && vector.Distance(character.GetOrigin(), spot) > DBY_MAX_DISTANCE)
				{
					DBY_ServerEnd("too far from his seat");
					return;
				}

				if (DBY_IsLinkedTo(m_DBY_Vehicle))
				{
					m_fDBY_UnlinkedSince = -1;
					return;
				}

				if (m_fDBY_UnlinkedSince < 0)
				{
					m_fDBY_UnlinkedSince = now;
				}
				else if (now - m_fDBY_UnlinkedSince > DBY_UNLINKED_TIMEOUT)
				{
					// inside a roofed car he is still in the cabin (thrown by hard braking, run 28): ending here would
					// restore the solid hull around him - put him back in his seat instead (ends on foot if it is taken)
					if (m_bDBY_Cabin)
					{
						PrintFormat("[DBY] %1 unlinked inside the cabin -> back to his seat", GetOwner());
						DBY_ServerBack(character, false);
					}
					else
					{
						DBY_ServerEnd("not riding on the vehicle any more (stepped or thrown off)");
					}
				}
				return;
			}

			case DBY_EState.GOING_BACK:
			{
				if (character.IsInVehicle())
				{
					DBY_ServerEnd("back in his seat");
					return;
				}

				if (m_bDBY_Cabin)
				{
					// inside a roofed car the get-in is refused while he still ragdolls (sedan run 49) - retry; as a last
					// resort put him beside the car BEFORE the solid hull comes back around him
					if (inState > DBY_CABIN_BACK_TIMEOUT)
					{
						Rpc(DBY_RpcDo_Teleport, DBY_Recovery.GroundSpotBeside(m_DBY_Vehicle, character));
						DBY_ServerEnd("get-in from the cabin timed out - put down beside the car");
						return;
					}

					RplComponent vehicleRpl = RplComponent.Cast(m_DBY_Vehicle.FindComponent(RplComponent));
					if (vehicleRpl && now - m_fDBY_LastBackTry > 1)
					{
						m_fDBY_LastBackTry = now;
						Rpc(DBY_RpcDo_BackToSeat, vehicleRpl.Id(), m_iDBY_SeatId, m_iDBY_MgrId, m_bDBY_ThenGetOut);
					}
					return;
				}

				if (inState > DBY_TRANSITION_TIMEOUT)
					DBY_ServerEnd("get-in to the seat timed out (stays on foot)");
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool DBY_IsLinkedTo(IEntity vehicle)
	{
		CharacterAnimationComponent anim = GetAnimationComponent();
		if (!anim || !anim.PhysicsIsLinked())
			return false;

		IEntity linked = anim.GetLinkedEntity();
		if (!linked)
			return true;	// linked but not streamed in: the engine keeps the last transform (API doc)

		return linked == vehicle || linked.GetRootParent() == vehicle;
	}

	//------------------------------------------------------------------------------------------------
	protected vector DBY_SeatPoint()
	{
		BaseCompartmentSlot seat = DBY_FindSeat(m_DBY_Vehicle, m_iDBY_SeatId, m_iDBY_MgrId);
		if (!seat || !seat.GetPassengerPointInfo())
			return vector.Zero;

		vector pm[4];
		seat.GetPassengerPointInfo().GetWorldTransform(pm);
		return pm[3];
	}

	//------------------------------------------------------------------------------------------------
	//! Seats of child parts (benches) are listed by the root vehicle's manager too (probe run 1).
	static BaseCompartmentSlot DBY_FindSeat(IEntity vehicle, int seatId, int mgrId)
	{
		if (!vehicle)
			return null;

		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!mgr)
			return null;

		array<BaseCompartmentSlot> seats = {};
		mgr.GetCompartments(seats);
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (seat.GetCompartmentSlotID() == seatId && seat.GetCompartmentMgrID() == mgrId)
				return seat;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	static IEntity DBY_EntityFromRplId(RplId id)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
		if (!rpl)
			return null;

		return rpl.GetEntity();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DBY_RpcDo_GoToSpot(RplId vehicleId, int seatId, int mgrId, vector x, vector y, vector z, vector pos)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		if (!character)
			return;

		m_DBY_Vehicle = DBY_EntityFromRplId(vehicleId);
		m_iDBY_SeatId = seatId;
		m_iDBY_MgrId = mgrId;
		vector spot[4];
		spot[0] = x;
		spot[1] = y;
		spot[2] = z;
		spot[3] = pos;
		if (!character.GetCompartmentAccessComponent().GetOutVehicle_NoDoor(spot, false, false))
			return;	// the server's watchdog ends the attempt (still seated)

		m_bDBY_LocalFiring = true;
		GetGame().GetCallqueue().CallLater(DBY_CrouchAtSpot, 600);
	}

	//------------------------------------------------------------------------------------------------
	//! Every client: cabin mode on/off for a roofed vehicle (the server does the same locally). A client that misses
	//! it (not streamed in) keeps the solid hull, which only matters for its own soldier walking into that car.
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void DBY_RpcDo_Cabin(RplId vehicleId, int seatId, int mgrId, bool on)
	{
		m_bDBY_CabinRemote = on;
		// through the client list: applied now if the vehicle is here, later when it streams in, removed when the
		// passenger leaves this machine (DBY_CabinSync.c)
		DBY_CabinSync.Set(GetOwner(), vehicleId, seatId, mgrId, on);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: record the cabin seat on the passenger for clients that receive him later (DBY_CabinStateComponent).
	protected void DBY_RecordCabin(bool on)
	{
		DBY_CabinStateComponent state = DBY_CabinStateComponent.Cast(GetOwner().FindComponent(DBY_CabinStateComponent));
		if (!state)
			return;

		RplId vehicleId = RplId.Invalid();
		if (on && m_DBY_Vehicle)
		{
			RplComponent rpl = RplComponent.Cast(m_DBY_Vehicle.FindComponent(RplComponent));
			if (rpl)
				vehicleId = rpl.Id();
		}

		state.DBY_Set(vehicleId, m_iDBY_SeatId, m_iDBY_MgrId);
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: the decided pose (user 2026-10-16) - crouched/kneeling on the seat cushion.
	protected void DBY_CrouchAtSpot()
	{
		if (m_bDBY_LocalFiring)
			SetStanceChange(ECharacterStanceChange.STANCECHANGE_TOCROUCH);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DBY_RpcDo_BackToSeat(RplId vehicleId, int seatId, int mgrId, bool thenGetOut)
	{
		m_bDBY_LocalFiring = false;
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		IEntity vehicle = DBY_EntityFromRplId(vehicleId);
		BaseCompartmentSlot seat = DBY_FindSeat(vehicle, seatId, mgrId);
		if (!character || !seat)
			return;

		character.GetCompartmentAccessComponent().GetInVehicle(vehicle, seat, true, -1, ECloseDoorAfterActions.INVALID, false);
		if (thenGetOut)
			GetGame().GetCallqueue().CallLater(DBY_VanillaGetOut, 1000);
	}

	//------------------------------------------------------------------------------------------------
	//! Owner: the normal get-out, from the seat (vanilla door and exit point).
	protected void DBY_VanillaGetOut()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetOwner());
		if (character && character.IsInVehicle())
			character.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DBY_RpcDo_Ended()
	{
		m_bDBY_LocalFiring = false;
		m_bDBY_CabinRemote = false;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DBY_RpcDo_Hint(string text)
	{
		SCR_HintManagerComponent.ShowCustomHint(text, "DRIVE-BY", 4);
	}
}

//------------------------------------------------------------------------------------------------
//! Local input: U / D-pad down in a passenger seat or in the firing position; vanilla get-out in the firing position.
modded class SCR_PlayerController
{
	protected bool m_bDBY_Listening;

	//------------------------------------------------------------------------------------------------
	override void OnUpdate(float timeSlice)
	{
		super.OnUpdate(timeSlice);
		if (!m_bIsLocalPlayerController)
			return;

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		if (!m_bDBY_Listening)
		{
			// registered here, not in OnInit: m_bIsLocalPlayerController is only set in OnUpdate (Holows bug 2)
			input.AddActionListener("DBY_Toggle", EActionTrigger.DOWN, DBY_OnToggle);
			input.AddActionListener("DBY_TogglePad", EActionTrigger.DOWN, DBY_OnToggle);
			input.AddActionListener("GetOut", EActionTrigger.DOWN, DBY_OnGetOut);
			m_bDBY_Listening = true;
		}

		// contexts last one frame - activate every frame (Holows bug 3)
		SCR_CharacterControllerComponent ctrl = DBY_LocalController();
		if (!ctrl)
			return;

		bool firing = ctrl.DBY_IsLocalFiring();
		if (firing)
			input.ActivateContext("DBY_FiringContext");
		else if (DBY_InCargoSeat())
			input.ActivateContext("DBY_SeatContext");

		// gamepad: single tap of D-pad down in a context that does not take the button away (req 17a: vanilla
		// double tap = compass, hold = binoculars keep working for seated passengers)
		if (firing || DBY_InCargoSeat())
			input.ActivateContext("DBY_PadContext");

		// grenade in hand inside a roofed vehicle, own vehicle in the way: the throw button is swallowed (DBY_Sway.c)
		if (firing && ctrl.DBY_IsThrowBlocked())
			input.ActivateContext("DBY_NoThrowContext");
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_CharacterControllerComponent DBY_LocalController()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetControlledEntity());
		if (!character)
			return null;

		return SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
	}

	//------------------------------------------------------------------------------------------------
	protected bool DBY_InCargoSeat()
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || !character.IsInVehicle())
			return false;

		BaseCompartmentSlot seat = character.GetCompartmentAccessComponent().GetCompartment();
		return seat && seat.GetType() == ECompartmentType.CARGO;
	}

	//------------------------------------------------------------------------------------------------
	protected void DBY_OnToggle(float value, EActionTrigger reason)
	{
		SCR_CharacterControllerComponent ctrl = DBY_LocalController();
		if (ctrl && (ctrl.DBY_IsLocalFiring() || DBY_InCargoSeat()))
			ctrl.DBY_RequestToggle();
	}

	//------------------------------------------------------------------------------------------------
	protected void DBY_OnGetOut(float value, EActionTrigger reason)
	{
		SCR_CharacterControllerComponent ctrl = DBY_LocalController();
		if (ctrl && ctrl.DBY_IsLocalFiring())
			ctrl.DBY_RequestGetOut();
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override protected void OnGameStart()
	{
		super.OnGameStart();
		DBY_Manager.Reset();	// fresh list and tick for every game (server-side; harmless on clients)
	}
}
