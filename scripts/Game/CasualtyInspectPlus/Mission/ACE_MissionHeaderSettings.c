//------------------------------------------------------------------------------------------------
//! Add mod settings to mission header, so that they can be changed in the server config
[BaseContainerProps()]
modded class ACE_MissionHeaderSettings
{
	[Attribute()]
	protected ref CIP_Settings m_CIP_Settings;
	
	//------------------------------------------------------------------------------------------------
	override void ApplyToSettingsConfig(notnull ACE_SettingsConfig config)
	{
		super.ApplyToSettingsConfig(config);
		
		if (!m_CIP_Settings)
			return;
		
		config.SetModSettings(m_CIP_Settings);
		CIP_Log.Info("Settings loaded from mission header");
	}
}
