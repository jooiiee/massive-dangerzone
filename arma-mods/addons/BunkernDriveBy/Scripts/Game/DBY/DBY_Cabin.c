//! Cabin mode for roofed vehicles (user 2026-10-17: roofed cars must allow drive-by, not on the roof).
//! A closed car's character collision is a SOLID hull (VehicleComplex pieces, probe runs 20-25), so a passenger who
//! leaves his seat is pushed out onto the roof. While at least one drive-by passenger kneels inside a car:
//!  - its VehicleComplex hull pieces are switched off (characters pass through the body; bullets use separate fire
//!    geometry, the car's own world collision uses other pieces),
//!  - hidden collider tiles are merged into its physics: one kneel floor per passenger at his seat, plus low walls up to
//!    the window sill around the cabin (derived from the seat positions) so other soldiers cannot walk into the car.
//! Everything is restored when the last one leaves. Runs on EVERY machine (server + clients) so collision matches;
//! the server broadcasts on/off (DBY_DriveBy.c). Tiles are local, not replicated entities.
class DBY_CabinVehicle
{
	IEntity m_Vehicle;
	ref array<int> m_aHullIdx = {};
	ref array<int> m_aHullLayer = {};
	ref array<IEntity> m_aWalls = {};
	ref map<int, IEntity> m_mFloors = new map<int, IEntity>();
}

//------------------------------------------------------------------------------------------------
class DBY_Cabin
{
	static const ResourceName TILE = "{7707952FFA644B27}Prefabs/Collision/DBY_ColliderTile.et";
	//! kneel floor top below the seat point (run 26: 0.15 put his eye above the S105 roof line and the rifle was
	//! obstructed; ~0.40 = the footwell floor, eye and shoulder in the window opening)
	static const float FLOOR_BELOW_SEAT = 0.40;
	//! kneel spot (and its floor) this far ahead of the seat point (user 2026-10-17: he knelt too far back)
	static const float KNEEL_FORWARD = 0.15;
	static const float FLOOR_SCALE = 1.5;		//!< plate 0.48 x 0.47 x 0.07 -> 0.72 x 0.71 x 0.1
	static const float WALL_SCALE = 1.5;
	static const float WALL_STEP = 0.66;

	protected static ref array<ref DBY_CabinVehicle> s_aActive = {};

	//------------------------------------------------------------------------------------------------
	//! True when something of the vehicle itself is 0.75-2.2 m above the seat point (roof, canvas, armour).
	static bool IsRoofed(notnull IEntity vehicle, vector seatPointWorld, IEntity ignore)
	{
		// trace DOWN from above the car: a ray starting inside a convex hull piece (the sedan cabin) does not hit it
		TraceParam tp = new TraceParam();
		tp.Start = seatPointWorld + vector.Up * 2.2;
		// a roof is above head height (S105 roof 0.96 m above the seat point); the M151's seat back at ~0.5 m is not
		tp.End = seatPointWorld + vector.Up * 0.75;
		tp.Flags = TraceFlags.ENTS;
		// every layer; only parts of this vehicle count (CharCollide and the vehicle layers both missed the S105 roof)
		tp.LayerMask = -1;
		tp.Exclude = ignore;
		float frac = vehicle.GetWorld().TraceMove(tp, NotCrew);
		bool roofed = tp.TraceEnt && (tp.TraceEnt == vehicle || tp.TraceEnt.GetRootParent() == vehicle);
		PrintFormat("[DBY] roof check %1: hit %2 at %3 -> roofed %4", vehicle, tp.TraceEnt, frac, roofed);
		return roofed;
	}

	//------------------------------------------------------------------------------------------------
	//! Trace filter: seated soldiers are children of the vehicle - their bodies, helmets and weapons are no roof
	//! (M151 run 35: the shooter's own helmet made the open jeep "roofed").
	protected static bool NotCrew(notnull IEntity e, vector start = "0 0 0", vector dir = "0 0 0")
	{
		IEntity p = e;
		while (p)
		{
			if (ChimeraCharacter.Cast(p))
				return false;
			p = p.GetParent();
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static DBY_CabinVehicle Find(IEntity vehicle, bool create)
	{
		for (int i = s_aActive.Count() - 1; i >= 0; i--)
		{
			if (!s_aActive[i].m_Vehicle)
			{
				s_aActive.Remove(i);	// vehicle deleted (its tiles were children and went with it)
				continue;
			}

			if (s_aActive[i].m_Vehicle == vehicle)
				return s_aActive[i];
		}

		if (!create)
			return null;

		DBY_CabinVehicle rec = new DBY_CabinVehicle();
		rec.m_Vehicle = vehicle;
		s_aActive.Insert(rec);
		return rec;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsActive(IEntity vehicle)
	{
		return Find(vehicle, false) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Is cabin mode on for this seat of this vehicle (this machine)?
	static bool HasSeat(IEntity vehicle, int seatId, int mgrId)
	{
		DBY_CabinVehicle rec = Find(vehicle, false);
		return rec && rec.m_mFloors.Contains(seatId * 1000 + mgrId);
	}

	//------------------------------------------------------------------------------------------------
	//! Passenger (seat) enters cabin mode in this vehicle.
	static void Enable(notnull IEntity vehicle, int seatId, int mgrId)
	{
		int key = seatId * 1000 + mgrId;
		DBY_CabinVehicle rec = Find(vehicle, true);
		if (rec.m_mFloors.Contains(key))
			return;

		BaseCompartmentSlot seat = SCR_CharacterControllerComponent.DBY_FindSeat(vehicle, seatId, mgrId);
		if (!seat || !seat.GetPassengerPointInfo())
			return;

		if (rec.m_mFloors.IsEmpty())
		{
			HullOff(rec);
			BuildWalls(rec);
		}

		vector pm[4];
		seat.GetPassengerPointInfo().GetWorldTransform(pm);
		vector seatLocal = vehicle.CoordToLocal(pm[3]);
		rec.m_mFloors.Set(key, BuildFloor(vehicle, seatLocal));
		PrintFormat("[DBY] cabin mode ON %1 seat %2 (%3 kneeling)", vehicle, key, rec.m_mFloors.Count());
	}

	//------------------------------------------------------------------------------------------------
	//! Passenger (seat) leaves cabin mode; the last one restores the vehicle.
	static void Disable(IEntity vehicle, int seatId, int mgrId)
	{
		if (!vehicle)
			return;

		int key = seatId * 1000 + mgrId;
		DBY_CabinVehicle rec = Find(vehicle, false);
		if (!rec)
			return;

		IEntity floor = rec.m_mFloors.Get(key);
		rec.m_mFloors.Remove(key);
		RemoveTile(vehicle, floor);
		if (!rec.m_mFloors.IsEmpty())
			return;

		foreach (IEntity wall : rec.m_aWalls)
			RemoveTile(vehicle, wall);
		rec.m_aWalls.Clear();
		HullRestore(rec);
		s_aActive.RemoveItem(rec);
		PrintFormat("[DBY] cabin mode OFF %1 (vehicle restored)", vehicle);
	}

	//------------------------------------------------------------------------------------------------
	protected static void HullOff(DBY_CabinVehicle rec)
	{
		Physics phys = rec.m_Vehicle.GetPhysics();
		if (!phys)
			return;

		for (int i = 0; i < phys.GetNumGeoms(); i++)
		{
			int layer = phys.GetGeomInteractionLayer(i);
			if (!(layer & EPhysicsLayerDefs.VehicleComplex))
				continue;

			rec.m_aHullIdx.Insert(i);
			rec.m_aHullLayer.Insert(layer);
			phys.SetGeomInteractionLayer(i, layer & ~EPhysicsLayerDefs.VehicleComplex);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void HullRestore(DBY_CabinVehicle rec)
	{
		Physics phys = rec.m_Vehicle.GetPhysics();
		if (!phys)
			return;

		foreach (int k, int idx : rec.m_aHullIdx)
			phys.SetGeomInteractionLayer(idx, rec.m_aHullLayer[k]);
		rec.m_aHullIdx.Clear();
		rec.m_aHullLayer.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Hidden tile (the plate model, collider only) with its axes x/y/z in vehicle space, merged into the car's physics.
	//! Plate model bounds in its own space: x -0.247..0.234, y 0..0.472, z -0.071..-0.004 (z = thickness).
	protected static IEntity SpawnTile(IEntity vehicle, vector ax, vector ay, vector az, vector originLocal, float scale)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[0] = vehicle.VectorToParent(ax);
		params.Transform[1] = vehicle.VectorToParent(ay);
		params.Transform[2] = vehicle.VectorToParent(az);
		params.Transform[3] = vehicle.CoordToParent(originLocal);
		IEntity tile = GetGame().SpawnEntityPrefabLocal(Resource.Load(TILE), vehicle.GetWorld(), params);
		if (!tile)
			return null;

		tile.SetScale(scale);
		tile.ClearFlags(EntityFlags.VISIBLE, true);
		// the tile's character collider 'UBX_StablePlate_01' (run 31) has its own riding limits: Character_Base.et
		// LinkingObjects (braced inside a car - hard braking must not throw him around the cabin)
		vehicle.AddChild(tile, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM | EAddChildFlags.MERGE_PHYSICS);
		return tile;
	}

	//------------------------------------------------------------------------------------------------
	protected static void RemoveTile(IEntity vehicle, IEntity tile)
	{
		if (!tile)
			return;

		if (vehicle && tile.GetParent() == vehicle)
			vehicle.RemoveChild(tile, false);
		delete tile;
	}

	//------------------------------------------------------------------------------------------------
	//! Flat kneel floor: plate lying flat (thickness up), top at seat height - FLOOR_BELOW_SEAT, centred on the seat.
	protected static IEntity BuildFloor(IEntity vehicle, vector seatLocal)
	{
		float s = FLOOR_SCALE;
		float top = seatLocal[1] - FLOOR_BELOW_SEAT;
		// axes: plate x -> vehicle x, plate y -> vehicle -z, plate z (thickness) -> vehicle up
		vector origin = Vector(seatLocal[0] + 0.0065 * s, top + 0.004 * s, seatLocal[2] + KNEEL_FORWARD + 0.236 * s);
		return SpawnTile(vehicle, Vector(1, 0, 0), Vector(0, 0, -1), Vector(0, 1, 0), origin, s);
	}

	//------------------------------------------------------------------------------------------------
	//! Low walls (floor level to the window sill) around the cabin, which is derived from all seat points.
	protected static void BuildWalls(DBY_CabinVehicle rec)
	{
		IEntity vehicle = rec.m_Vehicle;
		BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!mgr)
			return;

		array<BaseCompartmentSlot> seats = {};
		mgr.GetCompartments(seats);
		float xHalf = 0;
		float zMin = 1e9;
		float zMax = -1e9;
		float yMin = 1e9;
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (!seat.GetPassengerPointInfo())
				continue;

			vector pm[4];
			seat.GetPassengerPointInfo().GetWorldTransform(pm);
			vector p = vehicle.CoordToLocal(pm[3]);
			xHalf = Math.Max(xHalf, Math.AbsFloat(p[0]));
			zMin = Math.Min(zMin, p[2]);
			zMax = Math.Max(zMax, p[2]);
			yMin = Math.Min(yMin, p[1]);
		}

		if (yMin > 1e8)
			return;

		xHalf += 0.45;
		zMin -= 0.65;
		zMax += 0.75;
		float floorY = yMin - 0.25;
		float s = WALL_SCALE;

		// side walls: plate x -> vehicle -z (length), plate y -> up, plate z (thickness) -> vehicle x
		for (float z = zMin + 0.35; z <= zMax; z += WALL_STEP)
		{
			rec.m_aWalls.Insert(SpawnTile(vehicle, Vector(0, 0, -1), Vector(0, 1, 0), Vector(1, 0, 0), Vector(xHalf, floorY, z), s));
			rec.m_aWalls.Insert(SpawnTile(vehicle, Vector(0, 0, -1), Vector(0, 1, 0), Vector(1, 0, 0), Vector(-xHalf + 0.08 * s, floorY, z), s));
		}

		// front and back walls: plate axes = vehicle axes (thickness along z)
		for (float x = -xHalf + 0.35; x <= xHalf; x += WALL_STEP)
		{
			rec.m_aWalls.Insert(SpawnTile(vehicle, Vector(1, 0, 0), Vector(0, 1, 0), Vector(0, 0, 1), Vector(x, floorY, zMax + 0.07 * s), s));
			rec.m_aWalls.Insert(SpawnTile(vehicle, Vector(1, 0, 0), Vector(0, 1, 0), Vector(0, 0, 1), Vector(x, floorY, zMin), s));
		}
	}
}
