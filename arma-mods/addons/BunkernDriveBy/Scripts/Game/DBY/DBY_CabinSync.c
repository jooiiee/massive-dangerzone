//! Cabin mode on clients that were not there when it started (join in progress, or the passenger/vehicle streamed in
//! later): the server records the cabin seat on the passenger (DBY_CabinStateComponent, sent with the character's
//! initial replication), and every client keeps a small list of wanted cabins that a 1 s tick applies once the vehicle
//! exists there - and removes again when the passenger is gone (streamed out / deleted) or the server says off.
//! The server itself applies cabin mode directly (DBY_DriveBy.c); this list is client-only.
class DBY_CabinWish
{
	IEntity m_Passenger;	//!< weak: becomes null when the passenger is deleted / streamed out
	RplId m_VehicleId;
	int m_iSeatId;
	int m_iMgrId;
	IEntity m_Applied;		//!< the vehicle entity it was applied to (re-applied when that entity was replaced)
}

//------------------------------------------------------------------------------------------------
class DBY_CabinSync
{
	protected static ref array<ref DBY_CabinWish> s_aWishes = {};
	protected static bool s_bTicking;

	//------------------------------------------------------------------------------------------------
	//! Client: the server says this passenger kneels in cabin mode (on) or not any more (off).
	static void Set(IEntity passenger, RplId vehicleId, int seatId, int mgrId, bool on)
	{
		for (int i = s_aWishes.Count() - 1; i >= 0; i--)
		{
			DBY_CabinWish old = s_aWishes[i];
			if (old.m_Passenger != passenger && old.m_Passenger)
				continue;

			if (old.m_Applied)
				DBY_Cabin.Disable(old.m_Applied, old.m_iSeatId, old.m_iMgrId);
			s_aWishes.Remove(i);
		}

		if (!on || !passenger || !vehicleId.IsValid())
			return;

		DBY_CabinWish wish = new DBY_CabinWish();
		wish.m_Passenger = passenger;
		wish.m_VehicleId = vehicleId;
		wish.m_iSeatId = seatId;
		wish.m_iMgrId = mgrId;
		s_aWishes.Insert(wish);
		Tick();
		if (!s_bTicking)
		{
			s_bTicking = true;
			GetGame().GetCallqueue().CallLater(Tick, 1000, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Tick()
	{
		for (int i = s_aWishes.Count() - 1; i >= 0; i--)
		{
			DBY_CabinWish wish = s_aWishes[i];
			if (!wish.m_Passenger)
			{
				// passenger gone on this machine - nobody kneels there for us any more
				if (wish.m_Applied)
					DBY_Cabin.Disable(wish.m_Applied, wish.m_iSeatId, wish.m_iMgrId);
				s_aWishes.Remove(i);
				continue;
			}

			IEntity vehicle = SCR_CharacterControllerComponent.DBY_EntityFromRplId(wish.m_VehicleId);
			if (!vehicle)
				continue;	// not streamed in here (yet)

			if (wish.m_Applied == vehicle && DBY_Cabin.HasSeat(vehicle, wish.m_iSeatId, wish.m_iMgrId))
				continue;

			DBY_Cabin.Enable(vehicle, wish.m_iSeatId, wish.m_iMgrId);
			wish.m_Applied = vehicle;
		}

		if (s_aWishes.IsEmpty() && s_bTicking)
		{
			s_bTicking = false;
			GetGame().GetCallqueue().Remove(Tick);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: how many cabins this machine wants.
	static int Count()
	{
		return s_aWishes.Count();
	}
}

//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "Bunkern Drive-By", description: "Drive-by cabin state for late joiners (added to Character_Base by the mod)")]
class DBY_CabinStateComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! On every character (Character_Base.et override). Server: the cabin seat this passenger kneels at, written into the
//! character's initial replication (RplSave); a client that receives the character later (JIP, streaming) gets it in
//! RplLoad and hands it to DBY_CabinSync. Live changes still travel by the broadcast RPC in DBY_DriveBy.c.
class DBY_CabinStateComponent : ScriptComponent
{
	protected RplId m_VehicleId = RplId.Invalid();
	protected int m_iSeatId;
	protected int m_iMgrId;

	//------------------------------------------------------------------------------------------------
	//! Tests: the recorded cabin vehicle (invalid = none).
	RplId DBY_GetVehicleId()
	{
		return m_VehicleId;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: cabin on (valid vehicle id) or off (RplId.Invalid()).
	void DBY_Set(RplId vehicleId, int seatId, int mgrId)
	{
		m_VehicleId = vehicleId;
		m_iSeatId = seatId;
		m_iMgrId = mgrId;
	}

	//------------------------------------------------------------------------------------------------
	protected override bool RplSave(ScriptBitWriter writer)
	{
		writer.WriteRplId(m_VehicleId);
		if (m_VehicleId.IsValid())
		{
			writer.WriteInt(m_iSeatId);
			writer.WriteInt(m_iMgrId);
		}

		return super.RplSave(writer);
	}

	//------------------------------------------------------------------------------------------------
	protected override bool RplLoad(ScriptBitReader reader)
	{
		RplId vehicleId = RplId.Invalid();
		reader.ReadRplId(vehicleId);
		if (vehicleId.IsValid())
		{
			int seatId;
			int mgrId;
			reader.ReadInt(seatId);
			reader.ReadInt(mgrId);
			PrintFormat("[DBY] %1 arrives kneeling in cabin mode (join in progress / streamed in) - applying", GetOwner());
			DBY_CabinSync.Set(GetOwner(), vehicleId, seatId, mgrId, true);
		}

		return super.RplLoad(reader);
	}
}
