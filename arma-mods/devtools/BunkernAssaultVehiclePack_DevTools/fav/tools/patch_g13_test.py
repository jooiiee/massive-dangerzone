"""One-off patch (DEV round 3 / G items): adds the -favtest=g13 close-up mode to FAV_AutoTest.c.
usage: python -I patch_g13_test.py <FAV_AutoTest.c>
"""
import sys

p = sys.argv[1]
s = open(p, encoding='utf-8').read()


def rep(a, b):
    global s
    assert s.count(a) == 1, a
    s = s.replace(a, b)


rep('|| m_sMode == "mk19can" || m_sMode == "seats")', '|| m_sMode == "mk19can" || m_sMode == "seats" || m_sMode == "g13")')
rep('''		if (m_sMode == "seats")
		{
			TickSeats();
			return;
		}
''', '''		if (m_sMode == "seats")
		{
			TickSeats();
			return;
		}

		if (m_sMode == "g13")
		{
			TickG13();
			return;
		}
''')
rep('''	//------------------------------------------------------------------------------------------------
	protected void TickSeats()
''', '''	//------------------------------------------------------------------------------------------------
	//! -favtest=g13: close-ups for DEV round 3 (FIXLIST G1/G3/G5/G6) on the crewed black FAV: Mk19 green post + plate at
	//! rest / -25 / +35 deg (G1), the side-pack bars (G3), the engine from the user's rear angle and from above (G5),
	//! front lamps with presence + high beams on (G6)
	protected void TickG13()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		TurretControllerComponent mk19 = TurretCtrl("Mk19Turret");
		if (m_fTime >= 5 && Once("c_post"))
			SetCam(Vector(-1.3, 1.65, 0.15), Vector(0, 1.5, 0.02));
		if (m_fTime >= 6 && Once("s_post"))
			Shot("g1_post_side_idle");
		if (m_fTime >= 6.2 && Once("a_down") && mk19)
			mk19.SetAimingAngles(0, -25 * Math.DEG2RAD);
		if (m_fTime >= 8 && Once("s_down"))
			Shot("g1_post_side_down25");
		if (m_fTime >= 8.2 && Once("a_up") && mk19)
			mk19.SetAimingAngles(0, 35 * Math.DEG2RAD);
		if (m_fTime >= 10 && Once("s_up"))
			Shot("g1_post_side_up35");
		if (m_fTime >= 10.2 && Once("c_front"))
		{
			if (mk19)
				mk19.SetAimingAngles(0, 0);
			SetCam(Vector(-0.55, 1.3, 1.15), Vector(0, 1.47, 0.02));
		}
		if (m_fTime >= 11.5 && Once("s_front"))
			Shot("g1_post_front_low");
		if (m_fTime >= 11.7 && Once("c_bl"))
			SetCam(Vector(-2.3, 1.55, -1.35), Vector(-0.55, 1.45, -1.4));
		if (m_fTime >= 12.7 && Once("s_bl"))
			Shot("g3_bars_left");
		if (m_fTime >= 12.9 && Once("c_br"))
			SetCam(Vector(2.3, 1.55, -1.35), Vector(0.55, 1.45, -1.4));
		if (m_fTime >= 13.9 && Once("s_br"))
			Shot("g3_bars_right");
		if (m_fTime >= 14.1 && Once("c_er"))
			SetCam(Vector(0, 1.0, -3.4), Vector(0, 0.7, -1.6));
		if (m_fTime >= 15.1 && Once("s_er"))
			Shot("g5_engine_rear");
		if (m_fTime >= 15.3 && Once("c_et"))
			SetCam(Vector(0.9, 2.5, -0.6), Vector(0, 0.8, -1.4));
		if (m_fTime >= 16.3 && Once("s_et"))
			Shot("g5_engine_top");
		if (m_fTime >= 16.5 && Once("lights"))
		{
			BaseLightManagerComponent lm = BaseLightManagerComponent.Cast(m_Vehicle.FindComponent(BaseLightManagerComponent));
			Check(lm != null, "light manager");
			if (lm)
			{
				lm.SetLightsState(ELightType.Presence, true);
				lm.SetLightsState(ELightType.HiBeam, true);
				array<BaseLightSlot> slots = {};
				Log(string.Format("G6 light slots %1, presence %2, hi beams %3", lm.GetLights(slots), lm.GetLightsState(ELightType.Presence), lm.GetLightsState(ELightType.HiBeam)));
			}
			SetCam(Vector(0.4, 1.0, 4.6), Vector(0, 0.85, 1.9));
		}
		if (m_fTime >= 18 && Once("s_hb"))
			Shot("g6_hibeams_front");
		if (m_fTime >= 18.5 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void TickSeats()
''')
open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('patched', p)
