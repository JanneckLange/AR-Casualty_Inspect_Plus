//------------------------------------------------------------------------------------------------
//! ACE only logs ammonium carbonate when it succeeded. Failed attempts are added to our own log,
//! which is only shown in the "Inspect casualty" window. The effect itself is unchanged.
[BaseContainerProps()]
modded class ACE_Medical_ConsumableAmmoniumCarbonate : SCR_ConsumableEffectHealthItems
{
	//------------------------------------------------------------------------------------------------
	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams)
	{
		// Read everything first, as the item may be gone afterwards
		ACE_Medical_MedicationComponent medication;
		string itemName;
		int entryCounter;
		
		if (Replication.IsServer() && item)
		{
			medication = ACE_Medical_MedicationComponent.Cast(target.FindComponent(ACE_Medical_MedicationComponent));
			InventoryItemComponent itemComponent = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			if (itemComponent && itemComponent.GetUIInfo())
				itemName = itemComponent.GetUIInfo().GetName();
		}
		
		if (medication)
			entryCounter = medication.CIP_GetEntryCounter();
		
		super.ApplyEffect(target, user, item, animParams);
		
		// No new entry means that the attempt failed
		if (medication && !itemName.IsEmpty() && medication.CIP_GetEntryCounter() == entryCounter)
			medication.CIP_AddFailedAttempt(itemName, GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(user));
	}
}
