"""One-off patch (E13): adds the -favtest=seats mode to FAV_AutoTest.c (switch seat to the driver from the gun seats).
usage: python -I patch_seats_test.py <FAV_AutoTest.c>
"""
import sys

p = sys.argv[1]
s = open(p, encoding='utf-8').read()


def rep(a, b):
    global s
    assert s.count(a) == 1, a
    s = s.replace(a, b)


rep('if (m_sMode == "" || m_sMode == "spawn" || m_sMode == "details" || m_sMode == "mk19aim" || m_sMode == "mk19can")',
    'if (m_sMode == "" || m_sMode == "spawn" || m_sMode == "details" || m_sMode == "mk19aim" || m_sMode == "mk19can" || m_sMode == "seats")')
rep('''		if (m_sMode == "mk19can")
		{
			TickMk19Can();
			return;
		}
''', '''		if (m_sMode == "mk19can")
		{
			TickMk19Can();
			return;
		}

		if (m_sMode == "seats")
		{
			TickSeats();
			return;
		}
''')
rep('''		m_Ref = SpawnBeside(REF_M151, frame, -18);
''', '''		m_Ref = SpawnBeside(REF_M151, frame, -18);
		if (m_sMode == "seats")
		{
			m_Uaz = SpawnBeside(REF_UAZ_PKM, frame, -27);		// vanilla reference: pintle gunner -> driver switch
			GroundFrame(25, 9, params.Transform);
			m_UazGunner = GetGame().SpawnEntityPrefab(Resource.Load(CREW), GetGame().GetWorld(), params);
		}
''')
rep('''			if (!ch || i >= m_aSeats.Count())
				continue;

			if (m_aSeats[i].GetOccupant() == ch)''', '''			if (!ch || i >= m_aSeats.Count() || (m_sMode == "seats" && i == 0))
				continue;

			if (m_aSeats[i].GetOccupant() == ch)''')
rep('''		if (seated < m_aSeats.Count() && m_iBoardTries < 12)''', '''		if (m_sMode == "seats")
		{
			seated++;		// the empty driver seat
			BaseCompartmentSlot uazTurret = UazTurretSeat();
			if (uazTurret && m_UazGunner && uazTurret.GetOccupant() != m_UazGunner)
				ChimeraCharacter.Cast(m_UazGunner).GetCompartmentAccessComponent().GetInVehicle(uazTurret.GetOwner(), uazTurret, true, -1, ECloseDoorAfterActions.INVALID, false);
		}

		if (seated < m_aSeats.Count() && m_iBoardTries < 12)''')
rep('''		foreach (int i, BaseCompartmentSlot s : m_aSeats)
			Check(s.GetOccupant() != null, "crew in " + m_aSeatNames[i]);
	}
''', '''		foreach (int i, BaseCompartmentSlot s : m_aSeats)
		{
			if (m_sMode == "seats" && i == 0)
				Check(s.GetOccupant() == null, "driver seat left empty");
			else
				Check(s.GetOccupant() != null, "crew in " + m_aSeatNames[i]);
		}
	}

	//------------------------------------------------------------------------------------------------
	// seats mode (E13, user DEV 2026-10-14: "there is no interact point for switching seat to driver when you're
	// already in"): driver seat empty, player possessed in the M249 seat, then the Mk19 seat, then (reference) the
	// vanilla UAZ PKM gunner seat; logs the driver's switch-seat action (shown / can perform), the seat contexts
	// (distance, angle from the view, line of sight) and what the interaction handler collects
	//------------------------------------------------------------------------------------------------
	static const ResourceName REF_UAZ_PKM = "{0B4DEA8078B78A9B}Prefabs/Vehicles/Wheeled/UAZ469/UAZ469_PKM.et";
	protected IEntity m_Uaz;
	protected IEntity m_UazGunner;

	//------------------------------------------------------------------------------------------------
	protected BaseCompartmentSlot UazTurretSeat()
	{
		if (!m_Uaz)
			return null;

		SlotManagerComponent slots = SlotManagerComponent.Cast(m_Uaz.FindComponent(SlotManagerComponent));
		if (!slots)
			return null;

		array<EntitySlotInfo> infos = {};
		slots.GetSlotInfos(infos);
		foreach (EntitySlotInfo info : infos)
		{
			IEntity e = info.GetAttachedEntity();
			if (!e || !e.FindComponent(TurretControllerComponent))
				continue;

			SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(e.FindComponent(SCR_BaseCompartmentManagerComponent));
			if (!mgr)
				continue;

			array<BaseCompartmentSlot> comps = {};
			mgr.GetCompartments(comps);
			if (!comps.IsEmpty())
				return comps[0];
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseCompartmentSlot SeatOnSlot(string slotName)
	{
		TurretControllerComponent tc = TurretCtrl(slotName);
		if (!tc)
			return null;

		foreach (BaseCompartmentSlot s : m_aSeats)
		{
			if (s.GetOwner() == tc.GetOwner())
				return s;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void ProbeSwitchSeat(IEntity root, string tag)
	{
		ChimeraCharacter ch = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!ch || !root)
		{
			Check(false, tag + ": player and vehicle present");
			return;
		}

		vector cam[4];
		GetGame().GetCameraManager().CurrentCamera().GetWorldTransform(cam);
		Log(string.Format("%1: player in vehicle %2, camera at %3 (vehicle space), looking %4", tag, ch.IsInVehicle(), root.CoordToLocal(cam[3]), root.VectorToLocal(cam[2])));

		array<IEntity> owners = {root};
		SlotManagerComponent slots = SlotManagerComponent.Cast(root.FindComponent(SlotManagerComponent));
		if (slots)
		{
			array<EntitySlotInfo> infos = {};
			slots.GetSlotInfos(infos);
			foreach (EntitySlotInfo info : infos)
			{
				IEntity e = info.GetAttachedEntity();
				if (e && e.FindComponent(BaseActionsManagerComponent))
					owners.Insert(e);
			}
		}

		bool driverShown;
		foreach (IEntity owner : owners)
		{
			BaseActionsManagerComponent am = BaseActionsManagerComponent.Cast(owner.FindComponent(BaseActionsManagerComponent));
			if (!am)
				continue;

			array<BaseUserAction> actions = {};
			am.GetActionsList(actions);
			foreach (BaseUserAction a : actions)
			{
				SCR_SwitchSeatAction sw = SCR_SwitchSeatAction.Cast(a);
				if (!sw)
					continue;

				BaseCompartmentSlot cs = sw.GetCompartmentSlot();
				string seat = "?";
				bool occupied;
				if (cs)
				{
					seat = cs.Type().ToString();
					occupied = cs.GetOccupant() != null;
				}
				bool shown = sw.CanBeShownScript(ch);
				bool perform = sw.CanBePerformedScript(ch);
				Log(string.Format("%1: switch-seat action to %2 on %3 (occupied %4): CanBeShown %5, CanBePerformed %6", tag, seat, owner.GetPrefabData().GetPrefabName(), occupied, shown, perform));
				if (PilotCompartmentSlot.Cast(cs) && shown && perform)
					driverShown = true;
			}

			array<UserActionContext> contexts = {};
			am.GetContextList(contexts);
			foreach (UserActionContext ctx : contexts)
			{
				string n = ctx.GetContextName();
				if (n != "driver" && n != "pintle_gunner" && n != "gunner" && n != "codriver" && n != "cargo" && !n.StartsWith("door"))
					continue;

				vector pos = ctx.GetOrigin();
				vector d = pos - cam[3];
				float dist = d.Length();
				float ang = Math.Acos(Math.Clamp(vector.Dot(d.Normalized(), cam[2]), -1, 1)) * Math.RAD2DEG;
				TraceParam tp = new TraceParam();
				tp.Start = cam[3];
				tp.End = pos;
				tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
				tp.Exclude = ch;
				float frac = GetGame().GetWorld().TraceMove(tp, null);
				string hit = "clear";
				if (frac < 1 && tp.TraceEnt)
					hit = string.Format("BLOCKED at %1 by an entity (%2)", frac, tp.TraceEnt.ClassName());
				else if (frac < 1)
					hit = string.Format("BLOCKED at %1 (terrain)", frac);
				Log(string.Format("%1: context '%2' at %3, radius %4, %5 actions, line-of-sight check %6, distance %7, %8 deg off the view, line %9",
					tag, n, root.CoordToLocal(pos), ctx.GetRadius(), ctx.GetActionsCount(), ctx.ShouldCheckLineOfSight(), dist, ang, hit));
			}
		}

		SCR_InteractionHandlerComponent ih = SCR_InteractionHandlerComponent.Cast(GetGame().GetPlayerController().FindComponent(SCR_InteractionHandlerComponent));
		if (ih)
		{
			array<UserActionContext> lists = {};
			ih.GetNearbyAvailableContextList(lists);
			string avail;
			foreach (UserActionContext c : lists)
				avail += c.GetContextName() + " ";
			lists.Clear();
			ih.GetNearbyShowableContextList(lists);
			string showable;
			foreach (UserActionContext c2 : lists)
				showable += c2.GetContextName() + " ";
			string current = "none";
			if (ih.GetCurrentContext())
				current = ih.GetCurrentContext().GetContextName();
			Log(string.Format("%1: handler nearby available [%2], showable [%3], current %4", tag, avail, showable, current));
		}

		Log(string.Format("%1: switch to the driver allowed by the action itself: %2", tag, driverShown));
	}

	//------------------------------------------------------------------------------------------------
	protected void TickSeats()
	{
		if (!m_Vehicle)
		{
			EndTest();
			return;
		}

		BaseCompartmentSlot m249 = SeatOnSlot("PintleTurret");
		BaseCompartmentSlot mk19 = SeatOnSlot("Mk19Turret");
		if (m_fTime >= 7 && Once("p_m249") && m249)
			Possess(m249.GetOccupant());
		if (m_fTime >= 9.5 && Once("probe_m249"))
		{
			ProbeSwitchSeat(m_Vehicle, "M249 seat");
			Shot("seats_m249_view");
		}
		if (m_fTime >= 10 && Once("p_mk19") && mk19)
			Possess(mk19.GetOccupant());
		if (m_fTime >= 12.5 && Once("probe_mk19"))
		{
			ProbeSwitchSeat(m_Vehicle, "Mk19 seat");
			Shot("seats_mk19_view");
		}
		if (m_fTime >= 13 && Once("p_uaz"))
		{
			BaseCompartmentSlot uaz = UazTurretSeat();
			Check(uaz && uaz.GetOccupant() == m_UazGunner, "UAZ PKM gunner seated");
			if (uaz)
				Possess(uaz.GetOccupant());
		}
		if (m_fTime >= 15.5 && Once("probe_uaz"))
		{
			ProbeSwitchSeat(m_Uaz, "UAZ PKM seat (vanilla)");
			Shot("seats_uaz_view");
		}
		if (m_fTime >= 16.5 && Once("end"))
			EndTest();
	}
''')
open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('patched', p)
