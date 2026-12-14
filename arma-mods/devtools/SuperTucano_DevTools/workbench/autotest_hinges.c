	//------------------------------------------------------------------------------------------------
	// Hinge test: Game Master camera close-ups of every moving part in fixed poses (no crew needed)
	//------------------------------------------------------------------------------------------------
	protected ref array<ref Shape> m_aMarkers = {};

	//------------------------------------------------------------------------------------------------
	//! Points the Game Master camera from eyeLocal at targetLocal (aircraft space).
	protected void SetCam(vector eyeLocal, vector targetLocal)
	{
		SCR_ManualCamera cam = SCR_CameraEditorComponent.GetCameraInstance();
		if (!cam)
		{
			Log("no editor camera");
			return;
		}

		vector eye = m_Plane.CoordToParent(eyeLocal);
		vector dir = m_Plane.CoordToParent(targetLocal) - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		cam.SetInputEnabled(false);
		cam.SetWorldTransform(m);
		cam.SetDirty(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartHinges()
	{
		GetGame().GetCallqueue().CallLater(TickHinges, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Views (eye, target) in aircraft space.
	protected void HingeView(int view)
	{
		switch (view)
		{
			case 0: SetCam(Vector(6.5, 1.0, -0.1), Vector(2.0, 0.9, -0.1)); break;      // right main gear, from the side
			case 1: SetCam(Vector(0.5, 1.3, 9.5), Vector(0, 0.9, 0)); break;           // front
			case 2: SetCam(Vector(4.0, 0.9, 3.0), Vector(0, 0.8, 3.0)); break;          // nose gear, from the side
			case 3: SetCam(Vector(3.5, 0.25, -0.6), Vector(0, 1.0, -0.6)); break;       // underside: airbrake
			case 4: SetCam(Vector(6.0, 4.5, -11.0), Vector(0, 1.5, -3.0)); break;       // rear three-quarter: surfaces
			case 5: SetCam(Vector(-6.0, 4.5, -11.0), Vector(0, 1.5, -3.0)); break;      // rear three-quarter, left
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TickHinges()
	{
		m_fTime += 0.25;
		if (!m_Plane)
		{
			EndTest();
			return;
		}

		A29_SystemsComponent sys = A29_SystemsComponent.Cast(m_Plane.FindComponent(A29_SystemsComponent));
		A29_VisualsComponent vis = A29_VisualsComponent.Cast(m_Plane.FindComponent(A29_VisualsComponent));
		// (time, action): views 0-3 with the gear down, gear up + landing flaps + airbrake, views again,
		// then every control surface at +20 and -20 deg from both rear quarters
		if (m_fTime >= 1 && Once("h_v0")) HingeView(0);
		if (m_fTime >= 2 && Once("h_s0")) { Shot("gear_down_side"); HingeView(1); }
		if (m_fTime >= 3 && Once("h_s1")) { Shot("gear_down_front"); HingeView(2); }
		if (m_fTime >= 4 && Once("h_s2")) { Shot("nose_gear_down"); HingeView(3); }
		if (m_fTime >= 5 && Once("h_s3"))
		{
			Shot("underside_airbrake_in");
			sys.SetSystemsState(false, 2, true);
			Log("gear up, landing flaps, airbrake out");
		}

		if (m_fTime >= 13 && Once("h_v0b")) HingeView(0);
		if (m_fTime >= 14 && Once("h_s4")) { Shot("gear_up_side"); HingeView(1); }
		if (m_fTime >= 15 && Once("h_s5")) { Shot("gear_up_front"); HingeView(2); }
		if (m_fTime >= 16 && Once("h_s6")) { Shot("nose_gear_up"); HingeView(3); }
		if (m_fTime >= 17 && Once("h_s7"))
		{
			Shot("underside_airbrake_out");
			sys.SetSystemsState(true, 0, false);
			vis.SetHingeDebugAngle(20);
			HingeView(4);
		}

		if (m_fTime >= 18 && Once("h_s8")) { Shot("surfaces_plus20_right"); HingeView(5); }
		if (m_fTime >= 19 && Once("h_s9")) { Shot("surfaces_plus20_left"); vis.SetHingeDebugAngle(-20); HingeView(4); }
		if (m_fTime >= 20 && Once("h_s10")) { Shot("surfaces_minus20_right"); HingeView(5); }
		if (m_fTime >= 21 && Once("h_s11"))
		{
			Shot("surfaces_minus20_left");
			vis.SetHingeDebugAngle(0);
		}

		if (m_fTime >= 22 && Once("h_end"))
			EndTest();
	}

