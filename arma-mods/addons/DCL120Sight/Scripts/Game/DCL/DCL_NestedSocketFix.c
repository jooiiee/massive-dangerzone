//! Fix for Nested Attachments - Core (6A3CCEC67529CE12, 1.0.1): GetSocketTransformInWeaponSpace multiplies
//! (socket, host) in the order that applies the HOST offset inside the socket's frame, so a rotated socket gets the
//! host's offset rotated into it. Its own adapters have unrotated sockets, where both orders give the same result;
//! the DCL-120 side rails are rolled +-90 deg and the lasers floated 13.5 cm outboard on a SCAR-H (= the sight's
//! slot offset turned sideways, game test 2026-10-14). Socket first, then the host's transform in the weapon.
modded class SCR_WeaponAttachmentsStorageComponent
{
	//------------------------------------------------------------------------------------------------
	override protected bool GetSocketTransformInWeaponSpace(IEntity host, string socketName, out vector outMat[4])
	{
		vector socketMS[4];
		if (!NSTD_NestedAttachmentUtils.GetSocketModelTransform(host, socketName, socketMS))
			return false;

		vector hostLS[4];
		host.ComputeLocalTransform(hostLS);
		Math3D.MatrixMultiply4(hostLS, socketMS, outMat);
		return true;
	}
}
