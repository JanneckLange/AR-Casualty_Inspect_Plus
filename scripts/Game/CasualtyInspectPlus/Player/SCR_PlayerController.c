//------------------------------------------------------------------------------------------------
//! ACE settings only exist on the server, so the visibility is replicated to each player
modded class SCR_PlayerController : PlayerController
{
	[RplProp(condition: RplCondition.OwnerOnly)]
	protected CIP_EStatusVisibility m_eCIP_StatusVisibility = CIP_EStatusVisibility.OFF;
	
	protected static bool s_bCIP_WereSettingsLogged = false;
	
	//------------------------------------------------------------------------------------------------
	protected override void OnInit(IEntity owner)
	{
		super.OnInit(owner);
		
		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;
		
		m_eCIP_StatusVisibility = CIP_EStatusVisibility.MEDIC_ONLY;
		
		CIP_Settings settings = ACE_SettingsHelperT<CIP_Settings>.GetModSettings();
		if (settings)
			m_eCIP_StatusVisibility = settings.m_eStatusVisibility;
		
		if (m_eCIP_StatusVisibility < CIP_EStatusVisibility.OFF || m_eCIP_StatusVisibility > CIP_EStatusVisibility.ALL)
		{
			CIP_Log.WarningOnce(string.Format("Invalid value for m_eStatusVisibility: %1 (allowed: 0, 1, 2). Using 1 (MEDIC_ONLY).", settings.m_eStatusVisibility));
			m_eCIP_StatusVisibility = CIP_EStatusVisibility.MEDIC_ONLY;
		}
		
		if (!s_bCIP_WereSettingsLogged)
		{
			s_bCIP_WereSettingsLogged = true;
			CIP_Log.Info(string.Format("Medication status visible for: %1", SCR_Enum.GetEnumName(CIP_EStatusVisibility, m_eCIP_StatusVisibility)));
		}
		
		Replication.BumpMe();
	}
	
	//------------------------------------------------------------------------------------------------
	//! Whether the local player may see the status of medications
	bool CIP_CanSeeStatus()
	{
		if (m_eCIP_StatusVisibility == CIP_EStatusVisibility.ALL)
			return true;
		
		if (m_eCIP_StatusVisibility == CIP_EStatusVisibility.MEDIC_ONLY)
			return CIP_HasMedicalKit(GetControlledEntity());
		
		return false;
	}
	
	//------------------------------------------------------------------------------------------------
	//! Whether the character has a medical kit in the inventory or in hand
	protected bool CIP_HasMedicalKit(IEntity character)
	{
		if (!character)
			return false;
		
		SCR_GadgetManagerComponent gadgetManager = SCR_GadgetManagerComponent.GetGadgetManager(character);
		if (gadgetManager)
		{
			IEntity gadget = gadgetManager.GetHeldGadget();
			if (gadget && gadget.FindComponent(SCR_HealSupportStationComponent))
				return true;
		}
		
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(character.FindComponent(InventoryStorageManagerComponent));
		if (!inventory)
			return false;
		
		return inventory.FindItem(new CIP_MedicalKitPredicate(), EStoragePurpose.PURPOSE_ANY) != null;
	}
}

//------------------------------------------------------------------------------------------------
//! ACE and vanilla both identify medical kits by their heal support station
class CIP_MedicalKitPredicate : InventorySearchPredicate
{
	//------------------------------------------------------------------------------------------------
	override protected bool IsMatch(BaseInventoryStorageComponent storage, IEntity item, array<GenericComponent> queriedComponents, array<BaseItemAttributeData> queriedAttributes)
	{
		return item.FindComponent(SCR_HealSupportStationComponent) != null;
	}
}
