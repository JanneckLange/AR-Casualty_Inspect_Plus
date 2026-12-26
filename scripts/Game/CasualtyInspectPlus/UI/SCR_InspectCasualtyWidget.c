//------------------------------------------------------------------------------------------------
//! The only place where this mod changes what is displayed ("Inspect casualty" window)
modded class SCR_InspectCasualtyWidget : SCR_InfoDisplayExtended
{
	//------------------------------------------------------------------------------------------------
	override void UpdateWidgetData()
	{
		super.UpdateWidgetData();
		
		if (!m_Target || !m_wCasualtyInspectWidget)
			return;
		
		CIP_UpdateBloodText();
		
		ACE_Medical_MedicationComponent medication = ACE_Medical_MedicationComponent.Cast(m_Target.FindComponent(ACE_Medical_MedicationComponent));
		if (!medication)
			return;
		
		CIP_UpdateSalineText(medication);
		
		SCR_InventoryDamageInfoUI damageInfoUI = SCR_InventoryDamageInfoUI.Cast(m_wCasualtyInspectWidget.FindHandler(SCR_InventoryDamageInfoUI));
		if (!damageInfoUI)
			return;
		
		string medicationText = medication.CIP_GetInspectText();
		damageInfoUI.ACE_Medical_SetMedicationVisible(!medicationText.IsEmpty(), medicationText);
	}
	
	//------------------------------------------------------------------------------------------------
	//! ACE shows no text when the blood pool is empty, but the patient is still alive
	protected void CIP_UpdateBloodText()
	{
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(m_Target.FindComponent(SCR_CharacterDamageManagerComponent));
		if (!damageManager || damageManager.GetBloodHitZone().GetDamageState() != ACE_Medical_EBloodState.FATAL)
			return;
		
		TextWidget bloodWidget = TextWidget.Cast(m_wCasualtyInspectWidget.FindAnyWidget("BleedingInfo_text"));
		if (!bloodWidget)
		{
			CIP_Log.WarningOnce("Widget 'BleedingInfo_text' not found, critical blood loss cannot be shown");
			return;
		}
		
		// ACE already appended the bleeding rate in a second line, if there is any
		string text = WidgetManager.Translate("#CIP-Critical");
		string bleedingText = bloodWidget.GetText();
		if (!bleedingText.IsEmpty())
		{
			if (!bleedingText.StartsWith("\n"))
				text = text + "\n";
			
			text = text + bleedingText;
		}
		
		bloodWidget.SetText(text);
	}
	
	//------------------------------------------------------------------------------------------------
	protected void CIP_UpdateSalineText(ACE_Medical_MedicationComponent medication)
	{
		TextWidget salineWidget = TextWidget.Cast(m_wCasualtyInspectWidget.FindAnyWidget("SalineBagInfo_text"));
		if (!salineWidget)
		{
			CIP_Log.WarningOnce("Widget 'SalineBagInfo_text' not found, remaining saline cannot be shown");
			return;
		}
		
		if (!salineWidget.IsVisible())
			return;
		
		// Round up to 10 ml, so that it only disappears when the bag is empty
		int remaining = 10 * Math.Ceil(medication.CIP_GetRemainingSaline() / 10);
		if (remaining <= 0)
			return;
		
		string applied = WidgetManager.Translate("#AR-DamageInfo_SalineBagApplied");
		salineWidget.SetText(applied + " (" + WidgetManager.Translate("#CIP-SalineRemaining", remaining.ToString()) + ")");
	}
}
