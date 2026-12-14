//! Natureza Lawn compass on the map (user decisions 2026-10-12):
//!  - a flat (2D) compass: the plate image is turned under a fixed north-up dial image (needle + floating housing),
//!    so the index mark on the plate reads the bearing the plate's edge / direction arrow points along. The user
//!    picked this look over the 3D render target (the clear plate almost vanished on dark map areas in 3D).
//!  - the player turns the compass with the map's rotate tool (like the ruler); the player's heading is only the
//!    start angle. Fixed vanilla sizes (400/600/800 px), so the printed scales do not match the map (accepted).
//! The vanilla render target still spawns the compass entity (the vanilla UI needs it) but is hidden and no longer
//! updated after the start angle. The vanilla compass frame has no ImageWidget as first child, so the vanilla
//! RotateWidget() cannot turn it: SCR_MapToolInteractionUI hands the rotation of our frame to SLV_RotateFromCursor().

//------------------------------------------------------------------------------------------------
modded class SCR_MapCompassUI
{
	protected static const float SLV_ROTATION_DEADZONE = 0.02;	// same slow-down near the centre as vanilla

	protected float m_fSLV_Angle;			// plate angle on the map, degrees (clockwise on screen)
	protected bool m_bSLV_AngleInit;
	protected ImageWidget m_wSLV_Plate;	// plate (turned)
	protected ImageWidget m_wSLV_Dial;		// dial (north up)

	//------------------------------------------------------------------------------------------------
	bool SLV_IsCompassFrame(Widget w)
	{
		return w && w == m_wFrame;
	}

	//------------------------------------------------------------------------------------------------
	float SLV_GetAngle()
	{
		return m_fSLV_Angle;
	}

	//------------------------------------------------------------------------------------------------
	void SLV_SetAngle(float deg)
	{
		m_fSLV_Angle = Math.Repeat(deg, 360);
		m_bSLV_AngleInit = true;
		SLV_ApplyLayers();
	}

	//------------------------------------------------------------------------------------------------
	//! Same maths as SCR_MapToolInteractionUI.RotateWidget (angle of the cursor around the frame centre).
	void SLV_RotateFromCursor(SCR_MapCursorInfo info)
	{
		if (!info || !m_wFrame)
			return;

		float fx = info.x - info.lastX;
		float fy = info.y - info.lastY;
		if (fx == 0 && fy == 0)
			return;

		float widgetX, widgetY, widgetH, widgetV;
		m_wFrame.GetScreenPos(widgetX, widgetY);
		m_wFrame.GetScreenSize(widgetH, widgetV);
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float centerX = workspace.DPIUnscale(widgetX + widgetH / 2);
		float centerY = workspace.DPIUnscale(widgetY + widgetV / 2);
		widgetH = workspace.DPIUnscale(widgetH);

		float newAngle = Math.RAD2DEG * Math.Atan2(info.x - centerX, info.y - centerY);
		float lastAngle = Math.RAD2DEG * Math.Atan2(info.lastX - centerX, info.lastY - centerY);
		float rotation = SCR_Math.FixAngle(newAngle - lastAngle, 180);

		vector grip = Vector(info.x - centerX, info.y - centerY, 0);
		float rotationScale = 1;
		if (widgetH > 0)
			rotationScale = Math.Clamp(grip.Length() / (widgetH * SLV_ROTATION_DEADZONE), 0, 1);

		SLV_SetAngle(m_fSLV_Angle - rotation * rotationScale * rotationScale);
		info.lastX = info.x;
		info.lastY = info.y;
	}

	//------------------------------------------------------------------------------------------------
	//! Plate and dial image widgets over the (hidden) render target, created once per map layout.
	protected void SLV_CreateLayers()
	{
		if (!m_wFrame || m_wSLV_Plate)
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		m_wSLV_Plate = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.STRETCH | WidgetFlags.IGNORE_CURSOR, Color.FromInt(Color.WHITE), 1, m_wFrame));
		m_wSLV_Dial = ImageWidget.Cast(workspace.CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.STRETCH | WidgetFlags.IGNORE_CURSOR, Color.FromInt(Color.WHITE), 2, m_wFrame));
		array<ImageWidget> layers = {m_wSLV_Plate, m_wSLV_Dial};
		array<ResourceName> textures = {SLV_NaturezaRes.MAP_PLATE, SLV_NaturezaRes.MAP_DIAL};
		foreach (int i, ImageWidget img : layers)
		{
			if (!img)
				continue;

			FrameSlot.SetAnchorMin(img, 0, 0);
			FrameSlot.SetAnchorMax(img, 1, 1);
			FrameSlot.SetOffsets(img, 0, 0, 0, 0);
			if (img.LoadImageTexture(0, textures[i]))
				img.SetImage(0);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SLV_ApplyLayers()
	{
		if (m_wRenderTarget)
			m_wRenderTarget.SetVisible(false);

		// shown explicitly: created without VISIBLE they stayed hidden once the 3D/2D switch was gone (game test 2026-10-12)
		if (m_wSLV_Plate)
		{
			m_wSLV_Plate.SetVisible(true);
			m_wSLV_Plate.SetRotation(m_fSLV_Angle);
		}

		if (m_wSLV_Dial)
			m_wSLV_Dial.SetVisible(true);
	}

	//------------------------------------------------------------------------------------------------
	//! For the test harness: the plate image exists and is shown.
	bool SLV_IsPlateShown()
	{
		return m_wSLV_Plate && m_wSLV_Plate.IsVisible() && m_wFrame && m_wFrame.IsVisible();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMapOpen(MapConfiguration config)
	{
		super.OnMapOpen(config);
		if (!m_wFrame)
			return;

		// let the rotate tool pick up the compass frame (the vanilla layout has m_bCanRotate 0)
		SCR_MapElementMoveComponent moveComp = SCR_MapElementMoveComponent.Cast(m_wFrame.FindHandler(SCR_MapElementMoveComponent));
		if (moveComp)
			moveComp.m_bCanRotate = true;

		m_wSLV_Plate = null;
		m_wSLV_Dial = null;
		SLV_CreateLayers();
		SLV_ApplyLayers();
	}

	//------------------------------------------------------------------------------------------------
	//! Vanilla turns the 3D compass with the player's heading every frame. Here the heading is only read once as
	//! the start angle (first opening); after that only the rotate tool turns the plate image.
	override protected void UpdateCompassEntity()
	{
		if (!m_bSLV_AngleInit)
		{
			super.UpdateCompassEntity();
			if (m_RTEntity && m_CompassComp)
			{
				m_fSLV_Angle = m_RTEntity.GetAngles()[1];
				m_bSLV_AngleInit = true;
			}
		}

		SLV_ApplyLayers();
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_MapToolInteractionUI
{
	//------------------------------------------------------------------------------------------------
	override void Update(float timeSlice)
	{
		if (!s_bIsDragging && s_bIsRotating && s_RotatedWidget && s_CursorInfo)
		{
			SCR_MapCompassUI compass = SCR_MapCompassUI.Cast(m_MapEntity.GetMapUIComponent(SCR_MapCompassUI));
			if (compass && compass.SLV_IsCompassFrame(s_RotatedWidget))
			{
				compass.SLV_RotateFromCursor(s_CursorInfo);
				return;
			}
		}

		super.Update(timeSlice);
	}
}
