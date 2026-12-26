//------------------------------------------------------------------------------------------------
//! All console output of this mod goes through this class, so that its origin is always clear
class CIP_Log
{
	protected static const string PREFIX = "[Casualty Inspect Plus] ";
	protected static ref set<string> s_aShownWarnings = new set<string>();
	
	//------------------------------------------------------------------------------------------------
	static void Info(string message)
	{
		Print(PREFIX + message, LogLevel.NORMAL);
	}
	
	//------------------------------------------------------------------------------------------------
	static void Warning(string message)
	{
		Print(PREFIX + message, LogLevel.WARNING);
	}
	
	//------------------------------------------------------------------------------------------------
	//! For code that runs repeatedly: Shows the same warning only once
	static void WarningOnce(string message)
	{
		if (s_aShownWarnings.Contains(message))
			return;
		
		s_aShownWarnings.Insert(message);
		Warning(message);
	}
}
