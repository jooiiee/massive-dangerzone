//! Safe-state recovery (requirement 4a), prototype. Server-side helpers the watchdog will use: detect the two
//! known broken states and put the character back into a plain vanilla state (standing on the ground beside the
//! vehicle) from which the normal get-in / get-out work again.
//!  - "swimming": not in a compartment, but still a hierarchy child of a vehicle
//!  - "stuck": in a compartment by the seat's account, but the normal get-out does not take him out
class DBY_Recovery
{
	//------------------------------------------------------------------------------------------------
	//! The vehicle (root entity with a compartment manager) the character hangs on, or null.
	static IEntity AttachedVehicle(notnull IEntity character)
	{
		IEntity parent = character.GetParent();
		if (!parent)
			return null;

		IEntity root = parent.GetRootParent();
		if (!root)
			root = parent;
		if (!root.FindComponent(BaseCompartmentManagerComponent))
			return null;

		return root;
	}

	//------------------------------------------------------------------------------------------------
	//! Swimming state: attached to a vehicle without being in any of its seats (and not known to the caller as FIRING).
	static bool IsSwimming(notnull ChimeraCharacter character)
	{
		return !character.IsInVehicle() && AttachedVehicle(character) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! A free spot on the ground next to the vehicle: right side, left side, behind, in front (vehicle space).
	static vector GroundSpotBeside(notnull IEntity vehicle, notnull IEntity character)
	{
		vector mins, maxs;
		vehicle.GetBounds(mins, maxs);
		array<vector> candidates = {
			Vector(maxs[0] + 1.0, 0, 0),
			Vector(mins[0] - 1.0, 0, 0),
			Vector(0, 0, mins[2] - 1.5),
			Vector(0, 0, maxs[2] + 1.5)
		};

		BaseWorld world = vehicle.GetWorld();
		foreach (vector local : candidates)
		{
			vector pos = vehicle.CoordToParent(local);
			float ground = world.GetSurfaceY(pos[0], pos[2]);
			TraceParam tp = new TraceParam();
			tp.Start = Vector(pos[0], ground + 2, pos[2]);
			tp.End = Vector(pos[0], ground - 2, pos[2]);
			tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			tp.Exclude = character;
			float frac = world.TraceMove(tp, null);
			if (tp.TraceEnt && (tp.TraceEnt == vehicle || tp.TraceEnt.GetRootParent() == vehicle))
				continue;		// that spot is under/inside the vehicle

			pos[1] = tp.Start[1] - frac * 4 + 0.05;
			return pos;
		}

		vector fallback = vehicle.CoordToParent(candidates[0]);
		fallback[1] = world.GetSurfaceY(fallback[0], fallback[2]) + 0.05;
		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	//! Detach from any vehicle and stand on the ground beside it. Last resort; returns what it did.
	static string ForceToGround(notnull ChimeraCharacter character, IEntity vehicle)
	{
		string done = "";
		IEntity parent = character.GetParent();
		if (parent)
		{
			parent.RemoveChild(character, true);
			done += "detached ";
		}

		if (!vehicle)
			vehicle = parent;

		vector m[4];
		character.GetWorldTransform(m);
		vector fwd = m[2];
		fwd[1] = 0;
		if (fwd.LengthSq() < 0.01)
			fwd = vector.Forward;
		fwd.Normalize();
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, m);
		if (vehicle)
			m[3] = GroundSpotBeside(vehicle, character);
		else
			m[3] = Vector(m[3][0], character.GetWorld().GetSurfaceY(m[3][0], m[3][2]) + 0.05, m[3][2]);

		character.Teleport(m);
		Physics phys = character.GetPhysics();
		if (phys)
		{
			phys.SetVelocity(vector.Zero);
			phys.SetAngularVelocity(vector.Zero);
		}

		done += "teleported";
		return done;
	}
}
