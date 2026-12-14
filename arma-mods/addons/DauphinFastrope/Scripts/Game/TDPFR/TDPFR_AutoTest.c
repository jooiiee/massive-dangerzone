//! Automated in-game test of fastroping from the AS365 Dauphin (development aid). Runs only when the
//! game is started with -tdpfrtest. Spawns a Dauphin on the nearest runway with two riflemen in the
//! cabin, holds it in a hover, prepares FRIES, deploys the ropes and makes each rifleman fastrope down
//! one side, then cuts the ropes and retracts FRIES. Logs "[TDPFR]" telemetry and PASS/FAIL verdicts,
//! takes screenshots from a ground observer, and closes the game unless -tdpfrtestkeep is given.
class TDPFR_AutoTest
{
	static const ResourceName HELI = "{8782D16CB076D457}Prefabs/Vehicles/Helicopters/TDP_Dauphin/TDP_Dauphin_base.et";
	static const ResourceName UH1 = "{D03C0F6044DB5208}Prefabs/Vehicles/Helicopters/UH1H/UH1H_base.et";
	static const ResourceName TROOPER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const float HOVER_HEIGHT = 10;

	protected static ref TDPFR_AutoTest s_Instance;

	protected IEntity m_Heli;
	protected IEntity m_Observer;
	protected IEntity m_FrontObserver;
	protected ref array<IEntity> m_aTroopers = {};
	protected vector m_vHover[4];
	protected float m_fGroundY;
	protected bool m_bHolding;
	protected float m_fTime;
	protected int m_iShot;
	protected int m_iFails;
	protected ref array<string> m_aDone = {};
	protected ref array<bool> m_aLanded = {};
	protected ref array<float> m_aRopeStart = {};
	protected string m_sMode;
	protected ref array<ref Shape> m_aMarkers = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		s_Instance = new TDPFR_AutoTest();
		Print("[TDPFR] scheduled");
		GetGame().GetCallqueue().CallLater(s_Instance.Spawn, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[TDPFR] t=%1 %2", m_fTime.ToString(5, 1), msg);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(bool ok, string what)
	{
		if (ok)
		{
			Log("PASS " + what);
			return;
		}

		m_iFails++;
		Log("FAIL " + what);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Once(string key)
	{
		if (m_aDone.Contains(key))
			return false;

		m_aDone.Insert(key);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Shot(string tag)
	{
		m_iShot++;
		string path = string.Format("$profile:TDPFR_%1_%2", m_iShot, tag);
		System.MakeScreenshot(path);
		Log("screenshot " + path);
	}

	protected ref array<vector> m_aRunwayMarks = {};

	//------------------------------------------------------------------------------------------------
	protected bool CollectRunwayMark(IEntity e)
	{
		VObject obj = e.GetVObject();
		if (obj && obj.GetResourceName().Contains("Markings/Runway/Runway_Line"))
			m_aRunwayMarks.Insert(e.GetOrigin());

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Height of whatever is below a point (terrain or objects such as the runway), ignoring the helicopter.
	protected float GroundY(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		float terrain = world.GetSurfaceY(pos[0], pos[2]);
		TraceParam tp = new TraceParam();
		tp.Start = Vector(pos[0], pos[1] - 0.5, pos[2]);
		tp.End = Vector(pos[0], terrain - 2, pos[2]);
		tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		tp.Exclude = m_Heli;
		float frac = world.TraceMove(tp, null);
		return tp.Start[1] + frac * (tp.End[1] - tp.Start[1]);
	}

	//------------------------------------------------------------------------------------------------
	protected void Spawn()
	{
		BaseWorld world = GetGame().GetWorld();
		vector mins, maxs;
		world.GetBoundBox(mins, maxs);
		world.QueryEntitiesByAABB(mins, maxs, CollectRunwayMark);
		vector pos;
		vector fwd = vector.Forward;
		if (m_aRunwayMarks.Count() >= 2)
		{
			pos = m_aRunwayMarks[0];
			fwd = m_aRunwayMarks[1] - m_aRunwayMarks[0];
			fwd[1] = 0;
			fwd.Normalize();
		}
		else
		{
			vector cam[4];
			world.GetCurrentCamera(cam);
			pos = cam[3] + cam[2] * 100;
		}

		m_fGroundY = GroundY(Vector(pos[0], world.GetSurfaceY(pos[0], pos[2]) + 50, pos[2]));
		pos[1] = m_fGroundY + 2;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.DirectionAndUpMatrix(fwd, vector.Up, params.Transform);
		params.Transform[3] = pos;
		System.GetCLIParam("tdpfrtest", m_sMode);
		string mode = m_sMode;
		ResourceName heli = HELI;
		if (mode == "uh1")
			heli = UH1;

		// sunk mode: placed 1.0 m too low, like Game Master leaves it (normal ride height: origin 1.82 m up;
		// 0.5 m too low the landing gear still climbs out on its own)
		if (mode == "sunk")
		{
			pos[1] = m_fGroundY + 0.82;
			params.Transform[3] = pos;
		}

		// gm mode: place it the way Game Master does (placing component + on-place handling), origin on the ground
		// like the placement preview puts it
		if (mode == "gm")
		{
			pos[1] = m_fGroundY;
			params.Transform[3] = pos;
			SCR_EditableEntityComponent placed = SCR_PlacingEditorComponent.SpawnEntityResource(heli, params.Transform);
			if (placed)
				m_Heli = placed.GetOwner();
		}
		else
			m_Heli = GetGame().SpawnEntityPrefab(Resource.Load(heli), world, params);
		if (!m_Heli)
		{
			Check(false, "Dauphin spawned");
			EndTest();
			return;
		}

		for (int i = 0; i < 4; i++)
			m_vHover[i] = params.Transform[i];

		m_vHover[3] = pos + vector.Up * HOVER_HEIGHT;
		Log(string.Format("%1 spawned at %2, ground %3", FilePath.StripPath(heli), pos, m_fGroundY));

		for (int t = 0; t < 2; t++)
		{
			params.Transform[3] = pos + params.Transform[0] * (4 + t);
			m_aTroopers.Insert(GetGame().SpawnEntityPrefab(Resource.Load(TROOPER), world, params));
			m_aLanded.Insert(false);
			m_aRopeStart.Insert(-1);
		}

		// observer 30 m to the right of the cabin, facing it (6 m in measure mode, for a close-up of the door)
		float obsDist = 30;
		if (m_sMode == "measure")
			obsDist = 6;

		vector obsPos = pos + params.Transform[0] * obsDist + params.Transform[2] * 2.5;
		obsPos[1] = GroundY(Vector(obsPos[0], obsPos[1] + 50, obsPos[2]));
		vector look = pos - obsPos;
		look[1] = 0;
		look.Normalize();
		Math3D.DirectionAndUpMatrix(look, vector.Up, params.Transform);
		params.Transform[3] = obsPos;
		m_Observer = GetGame().SpawnEntityPrefab(Resource.Load(TROOPER), world, params);

		// measure mode: a second observer ahead of the nose, slightly to the right, facing the helicopter
		if (m_sMode == "measure")
		{
			vector fwdDir = m_vHover[2];
			vector rightDir = m_vHover[0];
			vector frontPos = pos + fwdDir * 9 + rightDir * 0.5;
			frontPos[1] = GroundY(Vector(frontPos[0], frontPos[1] + 50, frontPos[2]));
			vector back = pos - frontPos;
			back[1] = 0;
			back.Normalize();
			Math3D.DirectionAndUpMatrix(back, vector.Up, params.Transform);
			params.Transform[3] = frontPos;
			m_FrontObserver = GetGame().SpawnEntityPrefab(Resource.Load(TROOPER), world, params);
		}

		GetGame().GetCallqueue().CallLater(Board, 2000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Board()
	{
		SCR_BaseCompartmentManagerComponent mgr = SCR_BaseCompartmentManagerComponent.Cast(m_Heli.FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		mgr.GetCompartments(slots);
		array<BaseCompartmentSlot> cargo = {};
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (CargoCompartmentSlot.Cast(slot) && !slot.GetOccupant())
				cargo.Insert(slot);
		}

		Log(string.Format("compartments %1, free cargo seats %2", slots.Count(), cargo.Count()));
		foreach (int i, IEntity trooper : m_aTroopers)
		{
			ChimeraCharacter c = ChimeraCharacter.Cast(trooper);
			if (!c || i >= cargo.Count())
				continue;

			bool ok = c.GetCompartmentAccessComponent().GetInVehicle(m_Heli, cargo[i], true, -1, ECloseDoorAfterActions.INVALID, false);
			Log(string.Format("trooper %1 boards cargo seat %2: %3", i, i, ok));
		}

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && m_sMode != "measure")
		{
			pc.SetPossessedEntity(m_Observer);
			SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
			if (core)
			{
				SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
				if (editor)
					editor.Close();
			}
		}

		GetGame().GetCallqueue().CallLater(Tick, 250, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the helicopter in a hover at the test position.
	protected void Hold()
	{
		if (!m_bHolding || !m_Heli)
		{
			GetGame().GetCallqueue().Remove(Hold);
			return;
		}

		m_Heli.SetWorldTransform(m_vHover);
		Physics physics = m_Heli.GetPhysics();
		if (physics)
		{
			physics.SetVelocity(vector.Zero);
			physics.SetAngularVelocity(vector.Zero);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected ICR_FastropeSystem Fries()
	{
		return ICR_FastropeSystem.Cast(m_Heli.FindComponent(ICR_FastropeSystem));
	}

	//------------------------------------------------------------------------------------------------
	//! Rope props (slot entities with ICR_FastropeComponent), by slot name.
	protected IEntity Rope(string slotName)
	{
		array<EntitySlotInfo> slots = {};
		EntitySlotInfo.GetSlotInfos(m_Heli, slots);
		foreach (EntitySlotInfo slot : slots)
		{
			IEntity e = slot.GetAttachedEntity();
			if (e && e.FindComponent(ICR_FastropeComponent) && slot.GetSourceName() == slotName)
				return e;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected ScriptedUserAction FindAction(IEntity owner, typename type)
	{
		if (!owner)
			return null;

		ActionsManagerComponent am = ActionsManagerComponent.Cast(owner.FindComponent(ActionsManagerComponent));
		if (!am)
			return null;

		array<BaseUserAction> actions = {};
		am.GetActionsList(actions);
		foreach (BaseUserAction a : actions)
		{
			if (a.IsInherited(type))
				return ScriptedUserAction.Cast(a);
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Perform(IEntity owner, typename type, IEntity user, string what)
	{
		ScriptedUserAction a = FindAction(owner, type);
		if (!a)
		{
			Check(false, what + ": action " + type.ToString() + " found");
			return false;
		}

		bool can = a.CanBePerformedScript(user);
		Log(string.Format("%1: %2 can be performed %3", what, type.ToString(), can));
		if (can)
			a.PerformAction(owner, user);

		return can;
	}

	//------------------------------------------------------------------------------------------------
	//! Positions (aircraft-local) of the fastrope-related parts, and the cabin doors for reference.
	protected void DumpGeometry()
	{
		Log(string.Format("helicopter origin %1 m above ground", (m_Heli.GetOrigin()[1] - GroundY(m_Heli.GetOrigin())).ToString(5, 2)));
		ActionsManagerComponent am = ActionsManagerComponent.Cast(m_Heli.FindComponent(ActionsManagerComponent));
		array<UserActionContext> contexts = {};
		am.GetContextList(contexts);
		foreach (UserActionContext ctx : contexts)
		{
			string name = ctx.GetContextName();
			if (name.Contains("fastrope") || name.Contains("fries") || name.Contains("door") || name.Contains("passenger"))
				Log(string.Format("context %1 at %2", name, m_Heli.CoordToLocal(ctx.GetOrigin())));
		}

		foreach (string slotName : {"fastropeL", "fastropeR"})
		{
			IEntity rope = Rope(slotName);
			if (!rope)
			{
				Log("rope slot " + slotName + ": none");
				continue;
			}

			ActionsManagerComponent ram = ActionsManagerComponent.Cast(rope.FindComponent(ActionsManagerComponent));
			UserActionContext top = ram.GetContext("fastrope");
			UserActionContext rear = ram.GetContext("fastrope_rear");
			string rearPos = "none";
			if (rear)
				rearPos = m_Heli.CoordToLocal(rear.GetOrigin()).ToString();

			Log(string.Format("rope %1 top (hangs from) at %2, Fastrope prompts: front door %3, rear door %4", slotName, m_Heli.CoordToLocal(rope.CoordToParent(Vector(0, 4.1317, 0))), m_Heli.CoordToLocal(top.GetOrigin()), rearPos));
			vector rmins, rmaxs, rtm[4];
			rope.GetBounds(rmins, rmaxs);
			rope.GetWorldTransform(rtm);
			string mesh = "none";
			if (rope.GetVObject())
				mesh = rope.GetVObject().GetResourceName();

			Log(string.Format("rope %1 mesh %2 bounds %3..%4 up %5 visible %6", slotName, mesh, rmins, rmaxs, rtm[1], (rope.GetFlags() & EntityFlags.VISIBLE) != 0));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string Where(IEntity trooper)
	{
		ChimeraCharacter c = ChimeraCharacter.Cast(trooper);
		CompartmentAccessComponent access = c.GetCompartmentAccessComponent();
		string place = "on foot";
		if (access.IsInCompartment())
		{
			IEntity vehicle = access.GetCompartment().GetOwner();
			place = "in " + FilePath.StripPath(vehicle.GetPrefabData().GetPrefabName());
		}

		SCR_CharacterDamageManagerComponent dmg = SCR_CharacterDamageManagerComponent.Cast(c.FindComponent(SCR_CharacterDamageManagerComponent));
		float health = -1;
		if (dmg)
			health = dmg.GetHealthScaled();

		return string.Format("%1, %2 m above ground, %3 m from the helicopter axis, health %4", place, (c.GetOrigin()[1] - m_fGroundY).ToString(5, 2), vector.DistanceXZ(c.GetOrigin(), m_Heli.GetOrigin()).ToString(5, 2), health);
	}

	//------------------------------------------------------------------------------------------------
	protected void Rappel(int i, string slotName)
	{
		IEntity rope = Rope(slotName);
		Check(rope != null, "rope " + slotName + " present");
		if (!rope)
			return;

		Check((rope.GetFlags() & EntityFlags.VISIBLE) != 0, "rope " + slotName + " visible after deploying");
		m_aRopeStart[i] = m_fTime;
		Perform(rope, SCR_Fastrope, m_aTroopers[i], string.Format("trooper %1 fastropes on %2", i, slotName));
	}

	//------------------------------------------------------------------------------------------------
	protected void TrackTrooper(int i)
	{
		if (m_aRopeStart[i] < 0 || m_aLanded[i])
			return;

		IEntity t = m_aTroopers[i];
		ChimeraCharacter c = ChimeraCharacter.Cast(t);
		float agl = c.GetOrigin()[1] - m_fGroundY;
		if (Math.Repeat(m_fTime, 0.5) < 0.01)
			Log(string.Format("trooper %1: %2", i, Where(t)));

		if (!c.GetCompartmentAccessComponent().IsInCompartment() && agl < 1 && m_fTime - m_aRopeStart[i] > 1)
		{
			m_aLanded[i] = true;
			SCR_CharacterDamageManagerComponent dmg = SCR_CharacterDamageManagerComponent.Cast(c.FindComponent(SCR_CharacterDamageManagerComponent));
			Check(dmg && dmg.GetHealthScaled() > 0.95, string.Format("trooper %1 reached the ground unhurt after %2 s (%3)", i, (m_fTime - m_aRopeStart[i]).ToString(4, 1), Where(t)));
			Check(vector.DistanceXZ(c.GetOrigin(), m_Heli.GetOrigin()) < 4, string.Format("trooper %1 landed below the cabin door, not off to the side", i));

			// clear the landing spot like a player would (there is only one rope; the next trooper lands here)
			vector away = c.GetOrigin() + m_Heli.VectorToParent(Vector(3, 0, -1));
			away[1] = m_fGroundY;
			c.SetOrigin(away);
			Log(string.Format("trooper %1 stepped away from the rope (%2 m from it)", i, vector.DistanceXZ(c.GetOrigin(), m_Heli.CoordToParent(Vector(1.5, 0, 2.44))).ToString(4, 1)));
		}
		else if (m_fTime - m_aRopeStart[i] > 15)
		{
			m_aLanded[i] = true;
			Check(false, string.Format("trooper %1 reached the ground within 15 s (%2)", i, Where(t)));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Distance along a ray (aircraft-local start/end) to the helicopter's collision hull, -1 if missed.
	protected float HullHit(vector localStart, vector localEnd)
	{
		TraceParam tp = new TraceParam();
		tp.Start = m_Heli.CoordToParent(localStart);
		tp.End = m_Heli.CoordToParent(localEnd);
		tp.Flags = TraceFlags.ENTS;
		tp.LayerMask = EPhysicsLayerPresets.Projectile;
		float frac = GetGame().GetWorld().TraceMove(tp, null);
		if (frac >= 1 || !tp.TraceEnt)
			return -1;

		return frac * vector.Distance(localStart, localEnd);
	}

	//------------------------------------------------------------------------------------------------
	//! Side profile of the right side of the cabin and the roof line, from rays against the hull.
	protected void MeasureHull()
	{
		Log("hull side profile, right side: x of the hull surface (rays from x=3 inward), rows y, columns z");
		string header = "  y \ z ";
		for (float z = 0.8; z <= 4.01; z += 0.4)
			header += string.Format("%1 ", z.ToString(5, 1));

		Log(header);
		for (float y = 0.8; y >= -1.61; y -= 0.2)
		{
			string row = string.Format("%1  ", y.ToString(5, 1));
			for (float z2 = 0.8; z2 <= 4.01; z2 += 0.4)
			{
				float d = HullHit(Vector(3, y, z2), Vector(0, y, z2));
				if (d < 0)
					row += "   -  ";
				else
					row += string.Format("%1 ", (3 - d).ToString(5, 2));
			}

			Log(row);
		}

		Log("roof line: y of the hull surface (rays from y=3 down), rows x, columns z");
		Log(header);
		foreach (float x : {0.0, 0.4, 0.8, 1.0, 1.2})
		{
			string row2 = string.Format("%1  ", x.ToString(5, 1));
			for (float z3 = 0.8; z3 <= 4.01; z3 += 0.4)
			{
				float d2 = HullHit(Vector(x, 3, z3), Vector(x, -2, z3));
				if (d2 < 0)
					row2 += "   -  ";
				else
					row2 += string.Format("%1 ", (3 - d2).ToString(5, 2));
			}

			Log(row2);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Points the Game Master camera from eyeLocal at targetLocal (helicopter space).
	protected void SetCam(vector eyeLocal, vector targetLocal)
	{
		SCR_ManualCamera cam = SCR_CameraEditorComponent.GetCameraInstance();
		if (!cam)
		{
			Log("no editor camera");
			return;
		}

		vector eye = m_Heli.CoordToParent(eyeLocal);
		vector dir = m_Heli.CoordToParent(targetLocal) - eye;
		dir.Normalize();
		vector m[4];
		Math3D.DirectionAndUpMatrix(dir, vector.Up, m);
		m[3] = eye;
		cam.SetInputEnabled(false);
		cam.SetWorldTransform(m);
		cam.SetDirty(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Marker(vector local, int color)
	{
		m_aMarkers.Insert(Shape.CreateSphere(color, ShapeFlags.VISIBLE | ShapeFlags.NOOUTLINE | ShapeFlags.NOZBUFFER, m_Heli.CoordToParent(local), 0.006));
	}

	//------------------------------------------------------------------------------------------------
	//! Red: rope anchors, green: Fastrope prompts, blue: Deploy Ropes, yellow: FRIES panel.
	protected void PlaceMarkers()
	{
		foreach (string slotName : {"fastropeL", "fastropeR"})
		{
			IEntity rope = Rope(slotName);
			if (!rope)
				continue;

			Marker(m_Heli.CoordToLocal(rope.CoordToParent(Vector(0, 4.1317, 0))), 0xFFFF2020);
			ActionsManagerComponent ram = ActionsManagerComponent.Cast(rope.FindComponent(ActionsManagerComponent));
			foreach (string ctxName : {"fastrope", "fastrope_rear"})
			{
				UserActionContext ctx = ram.GetContext(ctxName);
				if (ctx)
					Marker(m_Heli.CoordToLocal(ctx.GetOrigin()), 0xFF20FF20);
			}
		}

		ActionsManagerComponent am = ActionsManagerComponent.Cast(m_Heli.FindComponent(ActionsManagerComponent));
		foreach (string heliCtx : {"fastropel", "fastroper"})
			Marker(m_Heli.CoordToLocal(am.GetContext(heliCtx).GetOrigin()), 0xFF2060FF);

		Marker(m_Heli.CoordToLocal(am.GetContext("fries").GetOrigin()), 0xFFFFE020);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		m_fTime += 0.25;
		if (!m_Heli)
		{
			Check(false, "helicopter still exists");
			EndTest();
			return;
		}

		if (m_sMode == "sunk" || m_sMode == "gm")
		{
			TDPFR_GroundFixComponent fix = TDPFR_GroundFixComponent.Cast(m_Heli.FindComponent(TDPFR_GroundFixComponent));
			if (m_fTime >= 0.25 && Once("sunk_start"))
			{
				Check(fix != null, "Dauphin has the ground fix component");
				Shot("sunk_start");
			}

			if (Math.Repeat(m_fTime, 0.5) < 0.01 && fix)
				Log(string.Format("origin %1 m above ground, deepest wheel %2 m below ground", (m_Heli.GetOrigin()[1] - m_fGroundY).ToString(5, 2), fix.GetWheelPenetration().ToString(5, 2)));

			if (m_fTime >= 8 && Once("sunk_end"))
			{
				float height = m_Heli.GetOrigin()[1] - m_fGroundY;
				Check(Math.AbsFloat(height - 1.82) < 0.12, string.Format("helicopter stands on its wheels at its normal height (origin %1 m above ground, normal 1.82)", height.ToString(5, 2)));
				Check(fix != null && fix.GetWheelPenetration() < 0.3, "no wheel below the ground");
				Shot("sunk_fixed");
				EndTest();
			}

			return;
		}

		if (m_sMode == "measure")
		{
			if (m_fTime >= 1 && Once("measure"))
			{
				DumpGeometry();
				Perform(m_Heli, ICR_PrepareFRIES, m_Heli, "prepare FRIES");
				Perform(m_Heli, ICR_DeployRopes, m_Heli, "deploy ropes");
				PlaceMarkers();
			}

			// close-up tour: per side from outside, from the front looking aft along the pylon, and from the cabin
			// looking up at the pylon's silver cylinder (rope top must be at its bottom); then the overhead panel
			array<string> names = {"pylon_right_outside", "pylon_right_front", "pylon_right_from_cabin", "pylon_left_outside", "pylon_left_front", "pylon_left_from_cabin", "overhead_panel_from_pilot"};
			array<vector> eyes = {Vector(2.5, 0.6, 1.5), Vector(1.25, 0.3, 3.3), Vector(0.7, -0.55, 2.35), Vector(-2.5, 0.6, 1.5), Vector(-1.26, 0.3, 3.3), Vector(-0.7, -0.55, 2.35), Vector(0.45, -0.02, 4.35)};
			array<vector> targets = {Vector(1.34, 0.22, 2.05), Vector(1.34, 0.15, 2.05), Vector(1.34, 0.15, 2.05), Vector(-1.34, 0.22, 2.05), Vector(-1.34, 0.15, 2.05), Vector(-1.34, 0.15, 2.05), Vector(-0.05, 0.17, 3.97)};
			for (int v = 0; v < names.Count(); v++)
			{
				float tView = 1.5 + v * 1.5;
				if (m_fTime >= tView && Once("cam_" + names[v]))
					SetCam(eyes[v], targets[v]);

				if (m_fTime >= tView + 1 && Once("shot_" + names[v]))
					Shot(names[v]);
			}

			if (m_fTime >= 1.5 + names.Count() * 1.5 && Once("measure_end"))
				EndTest();

			return;
		}

		if (m_fTime >= 1 && Once("geometry"))
		{
			DumpGeometry();
			Check(Fries() != null, "Dauphin has the fastrope system (ICR_FastropeSystem)");
			Check(Rope("fastropeR") != null && Rope("fastropeL") != null, "Dauphin has a rope on each side");
			foreach (string side : {"fastropeL", "fastropeR"})
			{
				IEntity r = Rope(side);
				ActionsManagerComponent ram2;
				if (r)
					ram2 = ActionsManagerComponent.Cast(r.FindComponent(ActionsManagerComponent));

				Check(ram2 != null && ram2.GetContext("fastrope") != null && ram2.GetContext("fastrope_rear") != null, side + ": Fastrope prompts at the front and the rear cabin door");
			}
			foreach (int i, IEntity t : m_aTroopers)
				Log(string.Format("trooper %1: %2", i, Where(t)));
		}

		if (m_fTime >= 2 && Once("liftoff"))
		{
			m_bHolding = true;
			GetGame().GetCallqueue().CallLater(Hold, 50, true);
			Log(string.Format("hovering %1 m above the runway", HOVER_HEIGHT));
		}

		if (m_fTime >= 4 && Once("fries"))
		{
			ICR_FastropeSystem fries = Fries();
			Perform(m_Heli, ICR_PrepareFRIES, m_aTroopers[0], "prepare FRIES");
			Check(fries && fries.GetFRIES(), "FRIES prepared");
			Perform(m_Heli, ICR_DeployRopes, m_aTroopers[0], "deploy ropes");
			Check(fries && fries.GetRopesState(), "ropes deployed");
		}

		if (m_fTime >= 5 && Once("shot_ropes"))
		{
			Shot("ropes_deployed");
			DumpGeometry();
		}

		if (m_fTime >= 6 && Once("rappel0"))
			Rappel(0, "fastropeR");

		if (m_fTime >= 7.5 && Once("shot_rappel0"))
			Shot("trooper0_on_rope");

		if (m_fTime >= 9 && Once("shot_ropes_idle"))
			Shot("ropes_idle");

		if (m_fTime >= 10 && Once("rappel1"))
			Rappel(1, "fastropeL");

		if (m_fTime >= 11.5 && Once("shot_rappel1"))
			Shot("trooper1_on_rope");

		for (int i = 0; i < m_aTroopers.Count(); i++)
			TrackTrooper(i);

		if (m_fTime >= 26 && Once("cut"))
		{
			Shot("troopers_down");
			ICR_FastropeSystem fries = Fries();
			Perform(m_Heli, ICR_CutRopes, m_Heli, "cut ropes");
			Check(fries && !fries.GetRopesState() && Rope("fastropeR") != null && (Rope("fastropeR").GetFlags() & EntityFlags.VISIBLE) == 0, "ropes cut and hidden");
			Perform(m_Heli, ICR_RetractFRIES, m_Heli, "retract FRIES");
			Check(fries && !fries.GetFRIES(), "FRIES retracted");
		}

		if (m_fTime >= 28 && Once("end"))
			EndTest();
	}

	//------------------------------------------------------------------------------------------------
	protected void EndTest()
	{
		GetGame().GetCallqueue().Remove(Tick);
		m_bHolding = false;
		Log(string.Format("TEST COMPLETE failures=%1", m_iFails));
		if (!System.IsCLIParam("tdpfrtestkeep"))
			GetGame().GetCallqueue().CallLater(Quit, 3000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Quit()
	{
		GetGame().RequestClose();
	}
}

modded class SCR_BaseGameMode
{
	//------------------------------------------------------------------------------------------------
	override protected void OnGameStart()
	{
		super.OnGameStart();
		if (System.IsCLIParam("tdpfrtest") && !System.IsConsoleApp())
			TDPFR_AutoTest.Start();
	}
}
