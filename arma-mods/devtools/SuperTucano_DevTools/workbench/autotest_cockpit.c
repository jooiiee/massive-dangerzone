	//------------------------------------------------------------------------------------------------
	// Cockpit test: seat cameras (eye points for placement work) and animated get-in / get-out
	//------------------------------------------------------------------------------------------------
	protected IEntity m_Rear;

	//------------------------------------------------------------------------------------------------
	protected BaseCompartmentSlot GetSeat(bool pilot)
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Plane.FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		int n;
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (!PilotCompartmentSlot.Cast(slot))
				continue;

			if ((n == 0) == pilot)
				return slot;

			n++;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Logs the active camera in aircraft space (eye point, view axes, vertical FOV, screen size).
	protected void LogCamera(string tag)
	{
		CameraBase cam = GetGame().GetCameraManager().CurrentCamera();
		if (!cam)
		{
			Log("no camera");
			return;
		}

		vector m[4];
		cam.GetWorldTransform(m);
		WorkspaceWidget ws = GetGame().GetWorkspace();
		Log(string.Format("CAMERA %1 pos %2 fwd %3 up %4 right %5 vfov %6 screen %7x%8", tag, m_Plane.CoordToLocal(m[3]), m_Plane.VectorToLocal(m[2]), m_Plane.VectorToLocal(m[1]), m_Plane.VectorToLocal(m[0]), cam.GetVerticalFOV(), ws.GetWidth(), ws.GetHeight()));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetView(IEntity character, bool thirdPerson)
	{
		CameraHandlerComponent cam = CameraHandlerComponent.Cast(character.FindComponent(CameraHandlerComponent));
		if (cam)
			cam.SetThirdPerson(thirdPerson);
	}

	//------------------------------------------------------------------------------------------------
	protected string SideOf(IEntity character)
	{
		vector local = m_Plane.CoordToLocal(character.GetOrigin());
		string side = "RIGHT";
		if (local[0] < 0)
			side = "LEFT";

		return string.Format("%1 (aircraft-local %2)", side, local);
	}

	//------------------------------------------------------------------------------------------------
	protected void TickCockpit()
	{
		ChimeraCharacter pilot = ChimeraCharacter.Cast(m_Pilot);
		if (m_fTime >= 1 && Once("ck_fp"))
			SetView(m_Pilot, false);

		if (m_fTime >= 3 && Once("ck_pilot"))
		{
			LogCamera("pilot");
			Shot("cockpit_pilot");
		}

		if (m_fTime >= 3.5 && Once("ck_rear_spawn"))
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			params.Transform[3] = m_Plane.CoordToParent(Vector(-4, 0.3, -1));
			m_Rear = GetGame().SpawnEntityPrefab(Resource.Load(PILOT), GetGame().GetWorld(), params);
		}

		ChimeraCharacter rear = ChimeraCharacter.Cast(m_Rear);
		if (m_fTime >= 4.5 && Once("ck_rear_in") && rear)
			Log("rear seat teleport in: " + rear.GetCompartmentAccessComponent().GetInVehicle(m_Plane, GetSeat(false), true, -1, ECloseDoorAfterActions.INVALID, false));

		if (m_fTime >= 5.5 && Once("ck_rear_possess") && rear)
		{
			Possess(rear);
			SetView(rear, false);
		}

		if (m_fTime >= 8 && Once("ck_rear_cam"))
		{
			LogCamera("rear");
			Shot("cockpit_rear");
		}

		// animated get-out / get-in, rear seat (watched in third person)
		if (m_fTime >= 9 && Once("ck_rear_out") && rear)
		{
			SetView(rear, true);
			Log("rear get out (animated): " + rear.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 10 && Once("ck_rear_out_shot"))
			Shot("rear_getting_out");

		if (m_fTime >= 14 && Once("ck_rear_side") && rear)
		{
			Log("rear seat exit side: " + SideOf(rear));
			Check(m_Plane.CoordToLocal(rear.GetOrigin())[0] < 0 && !rear.IsInVehicle(), "rear seat: get out on the left side");
			Log("rear get in (animated): " + rear.GetCompartmentAccessComponent().GetInVehicle(m_Plane, GetSeat(false), false, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 14.6 && Once("ck_rear_in1"))
			Shot("rear_getting_in_1");

		if (m_fTime >= 15.4 && Once("ck_rear_in2"))
			Shot("rear_getting_in_2");

		if (m_fTime >= 16.4 && Once("ck_rear_in3"))
			Shot("rear_getting_in_3");

		if (m_fTime >= 20 && Once("ck_rear_seated") && rear)
			Check(rear.IsInVehicle() && !rear.GetCompartmentAccessComponent().IsGettingIn(), "rear seat: animated get-in completes");

		// pilot
		if (m_fTime >= 21 && Once("ck_pilot_out") && pilot)
		{
			Possess(pilot);
			SetView(pilot, true);
			Log("pilot get out (animated): " + pilot.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.ANIMATED, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 22 && Once("ck_pilot_out_shot"))
			Shot("pilot_getting_out");

		if (m_fTime >= 26 && Once("ck_pilot_side") && pilot)
		{
			Log("pilot exit side: " + SideOf(pilot));
			Check(m_Plane.CoordToLocal(pilot.GetOrigin())[0] < 0 && !pilot.IsInVehicle(), "pilot: get out on the left side");
			Log("pilot get in (animated): " + pilot.GetCompartmentAccessComponent().GetInVehicle(m_Plane, GetSeat(true), false, -1, ECloseDoorAfterActions.INVALID, false));
		}

		if (m_fTime >= 26.6 && Once("ck_pilot_in1"))
			Shot("pilot_getting_in_1");

		if (m_fTime >= 27.4 && Once("ck_pilot_in2"))
			Shot("pilot_getting_in_2");

		if (m_fTime >= 28.4 && Once("ck_pilot_in3"))
			Shot("pilot_getting_in_3");

		if (m_fTime >= 32 && Once("ck_pilot_seated") && pilot)
		{
			Check(pilot.IsInVehicle() && !pilot.GetCompartmentAccessComponent().IsGettingIn(), "pilot: animated get-in completes");
			SetView(pilot, false);
		}

		if (m_fTime >= 34 && Once("ck_end"))
		{
			LogCamera("pilot_after");
			Shot("cockpit_pilot_after");
			EndTest();
		}
	}

