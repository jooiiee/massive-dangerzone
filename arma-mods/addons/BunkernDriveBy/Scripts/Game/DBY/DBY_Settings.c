//! Server-admin settings (requirement 21), read on the server from $profile:BunkernDriveBy.json. The file is
//! written back after every load, so a missing file appears with the defaults on first start and new keys are added
//! to old files. Clients get what they need through the drive-by RPCs (allowed weapon types, accuracy multiplier).
class DBY_Settings
{
	static const string FILE = "$profile:BunkernDriveBy.json";

	// weapon types (default: all allowed, user 2026-10-16)
	bool AllowPistols = true;
	bool AllowRiflesAndEquivalent = true;	//!< rifles, MGs, sniper rifles, shotguns, standalone grenade launchers
	bool AllowLaunchers = true;			//!< RPG, LAW, ...
	bool AllowThrowables = true;			//!< frag and smoke grenades
	// vehicle types
	bool AllowLandVehicles = true;
	//! off by default (user 2026-10-17): in the vanilla helicopters the collision does not match the visual model
	bool AllowHelicopters = false;
	//! written into the file next to AllowHelicopters (JSON has no comments; this key is never read)
	static const string NOTE_HELICOPTERS = "Vanilla helicopters (UH-1H, Mi-8) do not work with drive-by: their collision (hitbox) does not match the visual model. Leave AllowHelicopters false unless you have tested a mod helicopter.";
	bool AllowBoats = true;
	bool AllowPlanes = true;
	bool AllowArmoured = false;			//!< GM label TRAIT_ARMOR (BRDM-2, BTR-70, LAV-25 ...), user 2026-10-17
	// damage rules
	bool AllowOwnVehicleDamage = true;
	bool AllowFriendlyFireInVehicle = true;	//!< drive-by shooter hitting the crew of his own vehicle
	// accuracy penalty from vehicle movement (requirement 25): 0 = off, 1 = default
	float AccuracyPenalty = 1.0;

	protected static ref DBY_Settings s_Instance;

	//------------------------------------------------------------------------------------------------
	//! Server: the settings, loaded (and the file written) on first use.
	static DBY_Settings Get()
	{
		if (!s_Instance)
		{
			s_Instance = new DBY_Settings();
			s_Instance.Load();
		}

		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! Tests: forget the loaded settings (next Get() reads the file again).
	static void Reset()
	{
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Load()
	{
		if (FileIO.FileExists(FILE))
		{
			JsonLoadContext ctx = new JsonLoadContext(false);
			if (ctx.LoadFromFile(FILE))
			{
				// missing keys keep their defaults
				ctx.ReadValue("AllowPistols", AllowPistols);
				ctx.ReadValue("AllowRiflesAndEquivalent", AllowRiflesAndEquivalent);
				ctx.ReadValue("AllowLaunchers", AllowLaunchers);
				ctx.ReadValue("AllowThrowables", AllowThrowables);
				ctx.ReadValue("AllowLandVehicles", AllowLandVehicles);
				ctx.ReadValue("AllowHelicopters", AllowHelicopters);
				ctx.ReadValue("AllowBoats", AllowBoats);
				ctx.ReadValue("AllowPlanes", AllowPlanes);
				ctx.ReadValue("AllowArmoured", AllowArmoured);
				ctx.ReadValue("AllowOwnVehicleDamage", AllowOwnVehicleDamage);
				ctx.ReadValue("AllowFriendlyFireInVehicle", AllowFriendlyFireInVehicle);
				ctx.ReadValue("AccuracyPenalty", AccuracyPenalty);
				PrintFormat("[DBY] settings loaded from %1", FILE);
			}
			else
			{
				PrintFormat("[DBY] settings file %1 could not be read - using defaults", FILE);
			}
		}

		AccuracyPenalty = Math.Clamp(AccuracyPenalty, 0, 5);
		Save();
		PrintFormat("[DBY] settings: weapons pistol %1 rifle %2 launcher %3 throwable %4 | vehicles land %5 heli %6 boat %7 plane %8 armoured %9",
			AllowPistols, AllowRiflesAndEquivalent, AllowLaunchers, AllowThrowables, AllowLandVehicles, AllowHelicopters, AllowBoats, AllowPlanes, AllowArmoured);
		PrintFormat("[DBY] settings: own vehicle damage %1, friendly fire in vehicle %2, accuracy penalty %3",
			AllowOwnVehicleDamage, AllowFriendlyFireInVehicle, AccuracyPenalty);
	}

	//------------------------------------------------------------------------------------------------
	protected void Save()
	{
		JsonSaveContext ctx = new JsonSaveContext();
		ctx.WriteValue("AllowPistols", AllowPistols);
		ctx.WriteValue("AllowRiflesAndEquivalent", AllowRiflesAndEquivalent);
		ctx.WriteValue("AllowLaunchers", AllowLaunchers);
		ctx.WriteValue("AllowThrowables", AllowThrowables);
		ctx.WriteValue("AllowLandVehicles", AllowLandVehicles);
		ctx.WriteValue("Note_Helicopters", NOTE_HELICOPTERS);
		ctx.WriteValue("AllowHelicopters", AllowHelicopters);
		ctx.WriteValue("AllowBoats", AllowBoats);
		ctx.WriteValue("AllowPlanes", AllowPlanes);
		ctx.WriteValue("AllowArmoured", AllowArmoured);
		ctx.WriteValue("AllowOwnVehicleDamage", AllowOwnVehicleDamage);
		ctx.WriteValue("AllowFriendlyFireInVehicle", AllowFriendlyFireInVehicle);
		ctx.WriteValue("AccuracyPenalty", AccuracyPenalty);
		if (!ctx.SaveToFile(FILE))
			PrintFormat("[DBY] settings file %1 could not be written", FILE);
	}

	//------------------------------------------------------------------------------------------------
	//! Bit per weapon category: 1 pistol, 2 rifle & equivalent, 4 launcher, 8 throwable.
	static int WeaponBit(EWeaponType type)
	{
		switch (type)
		{
			case EWeaponType.WT_NONE:
				return 0;
			case EWeaponType.WT_HANDGUN:
				return 1;
			case EWeaponType.WT_ROCKETLAUNCHER:
				return 4;
			case EWeaponType.WT_FRAGGRENADE:
			case EWeaponType.WT_SMOKEGRENADE:
				return 8;
		}

		return 2;	// rifles, MGs, sniper rifles, grenade launchers, anything a mod adds
	}

	//------------------------------------------------------------------------------------------------
	//! Allowed weapon categories as a bit mask (see WeaponBit).
	int WeaponMask()
	{
		int mask;
		if (AllowPistols)
			mask |= 1;
		if (AllowRiflesAndEquivalent)
			mask |= 2;
		if (AllowLaunchers)
			mask |= 4;
		if (AllowThrowables)
			mask |= 8;
		return mask;
	}

	//------------------------------------------------------------------------------------------------
	//! Is drive-by allowed in this vehicle? why = the hint for the player when not.
	bool VehicleAllowed(notnull IEntity vehicle, out string why)
	{
		bool armoured, heli, plane;
		SCR_EditableVehicleComponent editable = SCR_EditableVehicleComponent.Cast(vehicle.FindComponent(SCR_EditableVehicleComponent));
		if (editable)
		{
			SCR_EditableEntityUIInfo info = SCR_EditableEntityUIInfo.Cast(editable.GetInfo());
			if (info)
			{
				armoured = info.HasEntityLabel(EEditableEntityLabel.TRAIT_ARMOR);
				heli = info.HasEntityLabel(EEditableEntityLabel.VEHICLE_HELICOPTER);
				plane = info.HasEntityLabel(EEditableEntityLabel.VEHICLE_AIRPLANE);
			}
		}

		if (!heli && vehicle.FindComponent(HelicopterControllerComponent))
			heli = true;

		bool boat = !heli && !plane && IsBoat(vehicle);
		if (armoured && !AllowArmoured)
		{
			why = "Drive-by is disabled in armoured vehicles on this server.";
			return false;
		}

		if (heli && !AllowHelicopters)
		{
			why = "Drive-by is disabled in helicopters on this server.";
			return false;
		}

		if (plane && !AllowPlanes)
		{
			why = "Drive-by is disabled in planes on this server.";
			return false;
		}

		if (boat && !AllowBoats)
		{
			why = "Drive-by is disabled in boats on this server.";
			return false;
		}

		if (!heli && !plane && !boat && !AllowLandVehicles)
		{
			why = "Drive-by is disabled in land vehicles on this server.";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! No vanilla boats and no GM label for them: a mod boat is recognised by a component class named *Boat*.
	protected static bool IsBoat(IEntity vehicle)
	{
		array<Managed> comps = {};
		vehicle.FindComponents(GenericComponent, comps);
		foreach (Managed c : comps)
		{
			string name = c.ClassName();
			name.ToLower();
			if (name.Contains("boat"))
				return true;
		}

		return false;
	}
}
