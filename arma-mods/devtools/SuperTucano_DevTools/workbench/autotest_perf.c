	//------------------------------------------------------------------------------------------------
	// Performance test: top speed (thrust / drag / acceleration), roll and pitch rate, stall speed
	//------------------------------------------------------------------------------------------------
	protected float m_fPerfLastSpeed = -1;
	protected float m_fPerfMaxRoll;
	protected float m_fPerfMaxPitch;
	protected float m_fPerfMaxG;
	protected float m_fPerfStallSpeed;
	protected float m_fPerfStickSum;
	protected int m_iPerfStickN;
	protected vector m_vPerfLastVel;

	//------------------------------------------------------------------------------------------------
	protected void TickPerf(float dt, A29_SystemsComponent sys, A29_FlightController fc, SignalsManagerComponent sig)
	{
		Physics physics = m_Plane.GetPhysics();
		A29_FlightModel fm = A29_FlightModel.Cast(m_Plane.FindComponent(A29_FlightModel));
		if (!physics || !fm)
			return;

		vector vel = physics.GetVelocity();
		float v = vel.Length();
		float pitch = sig.GetSignalValue(sig.FindSignal("pitch"));
		float bank = sig.GetSignalValue(sig.FindSignal("bank"));
		float alt = m_Plane.GetOrigin()[1];
		vector w = m_Plane.VectorToLocal(physics.GetAngularVelocity()) * Math.RAD2DEG;
		vector accel = (vel - m_vPerfLastVel) / dt;
		m_vPerfLastVel = vel;
		float gLoad = vector.Dot(accel + vector.Up * 9.81, m_Plane.VectorToParent(vector.Up)) / 9.81;

		if (Once("perf_setup"))
		{
			sys.SetSystemsState(false, 0, false);
			Log("perf test: gear up, full power, altitude hold at " + m_fTargetAlt);
		}

		float pitchIn, rollIn;
		Autopilot(pitch, bank, alt, dt, pitchIn, rollIn);

		// phase 1 (0-75 s): full power level flight -> top speed
		if (m_fTime < 75)
		{
			fc.SetThrottleLocal(1);
			fc.SetInputOverride(true, pitchIn, rollIn, 0);
			if (m_fTime > 20)
			{
				m_fPerfStickSum += pitchIn;
				m_iPerfStickN++;
			}

			if (Math.Repeat(m_fTime, 5) < 0.01)
			{
				float thrust = fm.GetLastThrust();
				float mass = physics.GetMass();
				float along = 0;
				if (m_fPerfLastSpeed >= 0)
					along = (v - m_fPerfLastSpeed) / 5;

				m_fPerfLastSpeed = v;
				float climbAngle = Math.Asin(Math.Clamp(vel[1] / Math.Max(v, 1), -1, 1));
				float drag = thrust - mass * along - mass * 9.81 * Math.Sin(climbAngle);
				float rho = 1.225 * (1 - 0.0001 * alt);
				float cda = drag / (0.5 * rho * v * v);
				float vmax = Math.Pow(thrust * v / (0.5 * rho * Math.Max(cda, 0.01)), 1.0 / 3.0);
				Log(string.Format("PERF level v %1 km/h  accel %2 m/s2  thrust %3 N  mass %4 kg  drag %5 N  CdA %6 m2  est. top speed %7 km/h  alt %8",
					(v * 3.6).ToString(5, 1), along.ToString(5, 2), thrust.ToString(6, 0), mass.ToString(5, 0), drag.ToString(6, 0), cda.ToString(5, 3), (vmax * 3.6).ToString(5, 0), alt.ToString(6, 0)));
			}

			return;
		}

		if (Once("perf_trim"))
			Log(string.Format("PERF stick needed for level flight at full power: %1 (avg pitch input)", (m_fPerfStickSum / Math.Max(m_iPerfStickN, 1)).ToString(5, 3)));

		// phase 2 (75-76.5 s): full right aileron
		if (m_fTime < 76.5)
		{
			fc.SetInputOverride(true, pitchIn, 1, 0);
			m_fPerfMaxRoll = Math.Max(m_fPerfMaxRoll, Math.AbsFloat(w[2]));
			return;
		}

		if (Once("perf_roll"))
		{
			Log(string.Format("PERF roll rate (full aileron, %1 km/h): %2 deg/s", (v * 3.6).ToString(5, 0), m_fPerfMaxRoll.ToString(5, 1)));
			Shot("perf_roll");
		}

		// recover
		if (m_fTime < 86)
		{
			fc.SetInputOverride(true, pitchIn, rollIn, 0);
			return;
		}

		// phase 3 (86-87.5 s): full back stick
		if (m_fTime < 87.5)
		{
			fc.SetInputOverride(true, 1, rollIn, 0);
			m_fPerfMaxPitch = Math.Max(m_fPerfMaxPitch, Math.AbsFloat(w[0]));
			m_fPerfMaxG = Math.Max(m_fPerfMaxG, gLoad);
			return;
		}

		if (Once("perf_pitch"))
			Log(string.Format("PERF pitch rate (full back stick, %1 km/h): %2 deg/s, max load %3 g", (v * 3.6).ToString(5, 0), m_fPerfMaxPitch.ToString(5, 1), m_fPerfMaxG.ToString(4, 1)));

		// recover
		if (m_fTime < 100)
		{
			fc.SetInputOverride(true, pitchIn, rollIn, 0);
			if (Once("perf_relevel"))
				m_fTargetAlt = alt;

			return;
		}

		// phase 4 (100+ s): idle power, hold altitude until it can no longer be held -> stall speed
		fc.SetThrottleLocal(0);
		fc.SetInputOverride(true, pitchIn, rollIn, 0);
		if (Math.Repeat(m_fTime, 2) < 0.01)
			Log(string.Format("PERF slow-down v %1 km/h  vs %2 m/s  pitch %3  stick %4", (v * 3.6).ToString(5, 0), vel[1].ToString(5, 1), pitch.ToString(5, 1), pitchIn.ToString(5, 2)));

		if (m_fPerfStallSpeed == 0 && m_fTime > 104 && vel[1] < -4)
		{
			m_fPerfStallSpeed = v * 3.6;
			Log(string.Format("PERF stall / minimum level speed (clean, idle): %1 km/h", m_fPerfStallSpeed.ToString(5, 0)));
			Shot("perf_stall");
		}

		if (m_fTime > 150 || (m_fPerfStallSpeed > 0 && Once("perf_done")))
			EndTest();
	}

