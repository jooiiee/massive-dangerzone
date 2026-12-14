//! Attachment slot that shares its spot with other slots of the same weapon: while this slot or one of the
//! listed slots holds an item, the others refuse new items (e.g. a bipod and a foregrip on the same rail spot).
//! Slots are named by their InventoryStorageSlot name (the name after "AttachmentSlot InventoryStorageSlot").
class BMF_ExclusiveAttachmentSlotComponentClass : AttachmentSlotComponentClass
{
}

class BMF_ExclusiveAttachmentSlotComponent : AttachmentSlotComponent
{
	[Attribute(desc: "Slot names of this weapon that use the same spot; only one of them can hold an item")]
	protected ref array<string> m_aExclusiveWithSlots;

	//------------------------------------------------------------------------------------------------
	bool IsExclusiveWith(string slotName)
	{
		return m_aExclusiveWithSlots && m_aExclusiveWithSlots.Contains(slotName);
	}

	//------------------------------------------------------------------------------------------------
	bool HasExclusiveSlots()
	{
		return m_aExclusiveWithSlots && !m_aExclusiveWithSlots.IsEmpty();
	}
}

modded class SCR_WeaponAttachmentsStorageComponent
{
	//~ -1 = not checked yet, 0 = no exclusive slot on this weapon, 1 = has one
	protected int m_iBMF_HasExclusiveSlot = -1;

	//------------------------------------------------------------------------------------------------
	override bool CanStoreItem(IEntity item, int slotID)
	{
		if (!super.CanStoreItem(item, slotID))
			return false;

		return !BMF_IsSlotBlockedByExclusive(slotID);
	}

	//------------------------------------------------------------------------------------------------
	protected bool BMF_HasExclusiveSlot()
	{
		if (m_iBMF_HasExclusiveSlot >= 0)
			return m_iBMF_HasExclusiveSlot == 1;

		m_iBMF_HasExclusiveSlot = 0;
		for (int i = 0, count = GetSlotsCount(); i < count; i++)
		{
			InventoryStorageSlot slot = GetSlot(i);
			if (!slot)
				continue;

			BMF_ExclusiveAttachmentSlotComponent exclusive = BMF_ExclusiveAttachmentSlotComponent.Cast(slot.GetParentContainer());
			if (exclusive && exclusive.HasExclusiveSlots())
			{
				m_iBMF_HasExclusiveSlot = 1;
				break;
			}
		}

		return m_iBMF_HasExclusiveSlot == 1;
	}

	//------------------------------------------------------------------------------------------------
	//! True when the target slot shares its spot with a slot that already holds an item
	bool BMF_IsSlotBlockedByExclusive(int slotID)
	{
		if (!BMF_HasExclusiveSlot())
			return false;

		InventoryStorageSlot target = GetSlot(slotID);
		if (!target)
			return false;

		string targetName = target.GetSourceName();
		BMF_ExclusiveAttachmentSlotComponent targetExclusive = BMF_ExclusiveAttachmentSlotComponent.Cast(target.GetParentContainer());

		for (int i = 0, count = GetSlotsCount(); i < count; i++)
		{
			if (i == slotID)
				continue;

			InventoryStorageSlot other = GetSlot(i);
			if (!other || !other.GetAttachedEntity())
				continue;

			if (targetExclusive && targetExclusive.IsExclusiveWith(other.GetSourceName()))
				return true;

			BMF_ExclusiveAttachmentSlotComponent otherExclusive = BMF_ExclusiveAttachmentSlotComponent.Cast(other.GetParentContainer());
			if (otherExclusive && otherExclusive.IsExclusiveWith(targetName))
				return true;
		}

		return false;
	}
}
