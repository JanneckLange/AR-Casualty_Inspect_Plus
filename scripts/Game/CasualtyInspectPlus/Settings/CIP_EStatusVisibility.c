//------------------------------------------------------------------------------------------------
//! Who can see the status text (e.g. "wearing off") in the medication log
enum CIP_EStatusVisibility
{
	OFF,        //!< 0: Nobody
	MEDIC_ONLY, //!< 1: Only players that carry a medical kit
	ALL         //!< 2: Everyone
}
