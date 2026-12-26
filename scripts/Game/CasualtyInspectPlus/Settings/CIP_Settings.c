//------------------------------------------------------------------------------------------------
[BaseContainerProps()]
class CIP_Settings : ACE_ModSettings
{
	[Attribute(defvalue: "MEDIC_ONLY", desc: "Who can see the status of a medication", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(CIP_EStatusVisibility))]
	CIP_EStatusVisibility m_eStatusVisibility;
}
