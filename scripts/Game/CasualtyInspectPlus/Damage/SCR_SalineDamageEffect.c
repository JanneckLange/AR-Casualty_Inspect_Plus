//------------------------------------------------------------------------------------------------
//! Only reads the infusion, so that the remaining volume can be displayed. The effect itself is unchanged.
modded class SCR_SalineDamageEffect : SCR_DotDamageEffect
{
	//------------------------------------------------------------------------------------------------
	override void OnEffectAdded(SCR_ExtendedDamageManagerComponent dmgManager)
	{
		super.OnEffectAdded(dmgManager);
		
		ACE_Medical_MedicationComponent medication = CIP_GetMedicationComponent(dmgManager);
		if (medication)
			medication.CIP_AddSaline(Math.AbsFloat(GetDPS()) * GetMaxDuration(), GetMaxDuration());
	}
	
	//------------------------------------------------------------------------------------------------
	override void OnEffectRemoved(SCR_ExtendedDamageManagerComponent dmgManager)
	{
		super.OnEffectRemoved(dmgManager);
		
		ACE_Medical_MedicationComponent medication = CIP_GetMedicationComponent(dmgManager);
		if (medication)
			medication.CIP_RemoveSaline();
	}
	
	//------------------------------------------------------------------------------------------------
	protected ACE_Medical_MedicationComponent CIP_GetMedicationComponent(SCR_ExtendedDamageManagerComponent dmgManager)
	{
		if (!Replication.IsServer() || !dmgManager)
			return null;
		
		IEntity owner = dmgManager.GetOwner();
		if (!owner)
			return null;
		
		return ACE_Medical_MedicationComponent.Cast(owner.FindComponent(ACE_Medical_MedicationComponent));
	}
}
