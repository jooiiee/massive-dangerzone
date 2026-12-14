//! Automated in-game test of fastroping from the Reaper NH-90 (development aid). Runs only when the game is
//! started with -nhfrtest (=survey: geometry dump and overview shots, =measure: close-ups of ropes and prompts).
//! Spawns an NH-90 on the nearest runway with two riflemen in the cabin, holds it in a hover, prepares FRIES,
//! deploys the ropes and makes each rifleman fastrope down one side, then cuts the ropes and retracts FRIES.
//! Logs "[NHFR]" telemetry and PASS/FAIL verdicts, takes screenshots, and closes the game unless
//! -nhfrtestkeep is given.
class NHFR_AutoTest
{
	static const ResourceName HELI = "{94020804B838124E}Prefabs/Vehicles/Helicopters/REAPER_NH90/REAPER_NH90_base.et";
	static const ResourceName UH1 = "{D03C0F6044DB5208}Prefabs/Vehicles/Helicopters/UH1H/UH1H_base.et";
	static const ResourceName TROOPER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	static const float HOVER_HEIGHT = 8;

	protected static ref NHFR_AutoTest s_Instance;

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
	protected ref array<string> m_aRopeSlot = {"", ""};
	protected string m_sMode;
	protected ref array<ref Shape> m_aMarkers = {};

	//------------------------------------------------------------------------------------------------
	static void Start()
	{
		s_Instance = new NHFR_AutoTest();
		Print("[NHFR] scheduled");
		GetGame().GetCallqueue().CallLater(s_Instance.Spawn, 10000);
	}

	//------------------------------------------------------------------------------------------------
	protected void Log(string msg)
	{
		PrintFormat("[NHFR] t=%1 %2", m_fTime.ToString(5, 1), msg);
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
		string path = string.Format("$profile:NHFR_%1_%2", m_iShot, tag);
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
		System.GetCLIParam("nhfrtest", m_sMode);
		string mode = m_sMode;
		ResourceName heli = HELI;
		if (mode == "uh1")
			heli = UH1;

		m_Heli = GetGame().SpawnEntityPrefab(Resource.Load(heli), world, params);
		if (!m_Heli)
		{
			Check(false, "NH-90 spawned");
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

		// observer 18 m to the right of the cabin, facing it (6 m in measure mode, for a close-up of the door)
		float obsDist = 18;
		if (m_sMode == "measure")
			obsDist = 7;

		vector obsPos = pos + params.Transform[0] * obsDist + params.Transform[2] * 2.5;
		vector lookAt = pos;
		// angle mode: 45 degrees off the front-right of the rope, 18 m away
		if (m_sMode == "angle")
		{
			lookAt = pos + params.Transform[0] * 1.5 + params.Transform[2] * 2.7;
			obsPos = lookAt + params.Transform[0] * 12.73 + params.Transform[2] * 12.73;
		}

		obsPos[1] = GroundY(Vector(obsPos[0], obsPos[1] + 50, obsPos[2]));
		vector look = lookAt - obsPos;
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
			vector frontPos = pos + fwdDir * 17 + rightDir * 1;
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
			string lower = name;
			lower.ToLower();
			if (m_sMode == "survey" || lower.Contains("fastrope") || lower.Contains("fries") || lower.Contains("door") || lower.Contains("passenger"))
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
			Log(string.Format("rope %1 top (hangs from) at %2, Fastrope prompt %3", slotName, m_Heli.CoordToLocal(rope.CoordToParent(Vector(0, 4.1317, 0))), m_Heli.CoordToLocal(top.GetOrigin())));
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

		return string.Format("%1, %2 m above ground, at %3 in helicopter space, health %4", place, (c.GetOrigin()[1] - m_fGroundY).ToString(5, 2), m_Heli.CoordToLocal(c.GetOrigin()), health);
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
		m_aRopeSlot[i] = slotName;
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
			IEntity rope = Rope(m_aRopeSlot[i]);
			float fromRope = -1;
			if (rope)
				fromRope = vector.DistanceXZ(c.GetOrigin(), rope.GetOrigin());

			Check(fromRope >= 0 && fromRope < 1.5, string.Format("trooper %1 landed at the foot of the %2 rope (%3 m from it)", i, m_aRopeSlot[i], fromRope.ToString(4, 2)));

			// clear the landing spot like a player would (one rope: the next trooper lands here)
			vector away = c.GetOrigin() + m_Heli.VectorToParent(Vector(3, 0, -1));
			away[1] = m_fGroundY;
			c.SetOrigin(away);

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
		m_aMarkers.Insert(Shape.CreateSphere(color, ShapeFlags.VISIBLE | ShapeFlags.NOOUTLINE | ShapeFlags.NOZBUFFER, m_Heli.CoordToParent(local), 0.04));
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
			foreach (string ctxName : {"fastrope"})
			{
				UserActionContext ctx = ram.GetContext(ctxName);
				if (ctx)
					Marker(m_Heli.CoordToLocal(ctx.GetOrigin()), 0xFF20FF20);
			}
		}

		ActionsManagerComponent am = ActionsManagerComponent.Cast(m_Heli.FindComponent(ActionsManagerComponent));
		foreach (string heliCtx : {"fastropel", "fastroper"})
		{
			if (am.GetContext(heliCtx))
				Marker(m_Heli.CoordToLocal(am.GetContext(heliCtx).GetOrigin()), 0xFF2060FF);
		}

		if (am.GetContext("fries"))
			Marker(m_Heli.CoordToLocal(am.GetContext("fries").GetOrigin()), 0xFFFFE020);
	}

	//------------------------------------------------------------------------------------------------
	//! Takes over a character (closing the Game Master editor) for screenshots without the editor interface.
	protected void PossessClean(IEntity character)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc || !character)
			return;

		pc.SetPossessedEntity(character);
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (!core)
			return;

		SCR_EditorManagerEntity editor = core.GetEditorManager(pc.GetPlayerId());
		if (editor)
			editor.Close();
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

		if (m_sMode == "survey")
		{
			if (m_fTime >= 1 && Once("survey"))
			{
				DumpGeometry();
				foreach (int si, IEntity st : m_aTroopers)
					Log(string.Format("trooper %1: %2", si, Where(st)));

				array<EntitySlotInfo> slots = {};
				EntitySlotInfo.GetSlotInfos(m_Heli, slots);
				foreach (EntitySlotInfo slot : slots)
				{
					IEntity e = slot.GetAttachedEntity();
					if (e)
						Log(string.Format("slot %1 at %2", slot.GetSourceName(), m_Heli.CoordToLocal(e.GetOrigin())));
				}

				vector bmins, bmaxs;
				m_Heli.GetBounds(bmins, bmaxs);
				Log(string.Format("helicopter bounds %1 .. %2", bmins, bmaxs));
				SetCam(Vector(14, 1.5, 1), Vector(0, 1, 1));
			}

			if (m_fTime >= 2.5 && Once("shot_r"))
			{
				Shot("survey_right");
				SetCam(Vector(-14, 1.5, 1), Vector(0, 1, 1));
			}

			if (m_fTime >= 4 && Once("shot_l"))
			{
				Shot("survey_left");
				SetCam(Vector(0.01, 22, 1), Vector(0, 0, 1));
			}

			if (m_fTime >= 5.5 && Once("shot_top"))
			{
				Shot("survey_top");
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
				SetCam(Vector(2.7, 2.7, 3.7), Vector(1.49, 2.55, 2.67));
			}

			if (m_fTime >= 2.5 && Once("shot_rope_r"))
			{
				Shot("hook_front_outboard");
				SetCam(Vector(2.4, 2.2, 1.3), Vector(1.49, 2.5, 2.67));
			}

			if (m_fTime >= 4 && Once("shot_rope_l"))
			{
				Shot("hook_from_behind");
				SetCam(Vector(11, 2.2, 2.6), Vector(0, 1.8, 2.6));
			}

			if (m_fTime >= 5.5 && Once("shot_side"))
			{
				Shot("right_side");
				SetCam(Vector(0.3, 2.6, 17), Vector(0, 2.2, 2.6));
			}

			if (m_fTime >= 7 && Once("shot_front"))
			{
				Shot("front_view");
				PossessClean(m_Observer);
			}

			// clean views without the Game Master interface, for marking positions
			if (m_fTime >= 9 && Once("shot_side_clean"))
			{
				Shot("side_clean");
				PossessClean(m_FrontObserver);
			}

			if (m_fTime >= 11 && Once("shot_front_clean"))
			{
				Shot("front_clean");
				EndTest();
			}

			return;
		}

		// ropeonly: is the rope still drawn over time when nobody uses it, and after one descent?
		if (m_sMode == "ropeonly" || m_sMode == "angle")
		{

			if (m_fTime >= 2 && Once("ro_lift"))
			{
				m_bHolding = true;
				GetGame().GetCallqueue().CallLater(Hold, 50, true);
			}

			if (m_fTime >= 4 && Once("ro_deploy"))
			{
				Perform(m_Heli, ICR_PrepareFRIES, m_Heli, "prepare FRIES");
				Perform(m_Heli, ICR_DeployRopes, m_Heli, "deploy ropes");
			}

			foreach (float st : {5.0, 6.0, 7.0, 8.0, 10.0, 12.5, 14.0})
			{
				if (m_fTime >= st && Once("ro_shot" + st))
					Shot("ropeonly_t" + st.ToString(4, 1));
			}

			if (m_fTime >= 11 && Once("ro_rappel"))
				Rappel(0, "fastropeR");

			TrackTrooper(0);
			if (Math.Repeat(m_fTime, 1) < 0.01 && m_fTime >= 5)
			{
				IEntity rv2 = Rope("fastropeR_visual");
				if (rv2)
					Log(string.Format("visual rope: visible %1, scale %2, top at %3", (rv2.GetFlags() & EntityFlags.VISIBLE) != 0, rv2.GetScale(), m_Heli.CoordToLocal(rv2.CoordToParent(Vector(0, 4.1317, 0)))));
			}

			if (m_fTime >= 15 && Once("ro_end"))
				EndTest();

			return;
		}

		if (m_fTime >= 1 && Once("geometry"))
		{
			DumpGeometry();
			Check(Fries() != null, "NH-90 has the fastrope system (ICR_FastropeSystem)");
			Check(Rope("fastropeR") != null, "NH-90 has the hoist rope (right side)");
			Check(Rope("fastropeL") == null, "no rope on the left side (single attachment point)");
			IEntity r = Rope("fastropeR");
			Check(r != null && FindAction(r, SCR_Fastrope) != null, "the rope carries the Fastrope action");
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
			Rappel(1, "fastropeR");

		if (m_fTime >= 11.5 && Once("shot_rappel1"))
			Shot("trooper1_on_rope");

		for (int i = 0; i < m_aTroopers.Count(); i++)
			TrackTrooper(i);

		// rope state while it is in use (it vanished from view once the first trooper started down)
		if (m_fTime >= 4.5 && m_fTime <= 14 && Math.Repeat(m_fTime, 0.5) < 0.01)
		{
			IEntity rs = Rope("fastropeR");
			if (!rs)
			{
				Log("rope state: no rope entity in the slot");
			}
			else
			{
				DestructibleEntity de = DestructibleEntity.Cast(rs);
				float hp = -1;
				if (de)
					hp = de.GetCurrentHealth();

				string mesh = "none";
				if (rs.GetVObject())
					mesh = FilePath.StripPath(rs.GetVObject().GetResourceName());

				Log(string.Format("rope state: visible %1, health %2, mesh %3, top at %4, deleted %5", (rs.GetFlags() & EntityFlags.VISIBLE) != 0, hp, mesh, m_Heli.CoordToLocal(rs.CoordToParent(Vector(0, 4.1317, 0))), rs.IsDeleted()));
				IEntity rv = Rope("fastropeR_visual");
				if (rv)
					Log(string.Format("visual rope: visible %1, scale %2, top at %3", (rv.GetFlags() & EntityFlags.VISIBLE) != 0, rv.GetScale(), m_Heli.CoordToLocal(rv.CoordToParent(Vector(0, 4.1317, 0)))));
			}
		}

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
		if (!System.IsCLIParam("nhfrtestkeep"))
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
		if (System.IsCLIParam("nhfrtest") && !System.IsConsoleApp())
			NHFR_AutoTest.Start();
	}
}
