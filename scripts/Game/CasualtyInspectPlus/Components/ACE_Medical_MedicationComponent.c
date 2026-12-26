//------------------------------------------------------------------------------------------------
//! Collects the data for the "Inspect casualty" window. Medication and saline behave exactly as in ACE.
//! Elapsed time is independent of the mission's time of day, which may be frozen or accelerated.
//! Based on ACE Anvil (https://github.com/acemod/ACE-Anvil), GPL-2.0
modded class ACE_Medical_MedicationComponent : ScriptComponent
{
	// Fractions of the maximum concentration at which the status changes
	protected static const float CIP_FADING_FRACTION = 0.5;
	protected static const float CIP_GONE_FRACTION = 0.1;
	
	protected static const float CIP_MAX_DURATION_S = 14400;
	protected static const float CIP_NO_STATUS = -1;
	protected static const float CIP_FAILED_ATTEMPT = -2; // Stored as gone time
	protected static const int CIP_VISIBILITY_CACHE_MS = 1000;
	
	// Server time of the first entry. Own log, so that ACE's log and its other displays stay untouched.
	[RplProp()]
	protected WorldTimestamp m_CIP_Base;
	[RplProp()]
	protected ref array<string> m_aCIP_Messages = {};
	[RplProp()]
	protected ref array<string> m_aCIP_Authors = {};
	[RplProp()]
	protected ref array<float> m_aCIP_Offsets = {}; // Seconds since m_CIP_Base
	[RplProp()]
	protected ref array<float> m_aCIP_PeakTimes = {}; // Seconds after administration
	[RplProp()]
	protected ref array<float> m_aCIP_FadingTimes = {};
	[RplProp()]
	protected ref array<float> m_aCIP_GoneTimes = {};
	
	// Running infusions
	[RplProp()]
	protected ref array<float> m_aCIP_SalineOffsets = {}; // Seconds since m_CIP_Base
	[RplProp()]
	protected ref array<float> m_aCIP_SalineAmounts = {}; // [ml]
	[RplProp()]
	protected ref array<float> m_aCIP_SalineDurations = {}; // [s]
	
	protected ACE_Medical_Dose m_CIP_PendingDose; // ACE adds the dose right before the log entry
	protected bool m_bCIP_HasBase = false;
	protected int m_iCIP_EntryCounter = 0;
	protected bool m_bCIP_CanSeeStatus = false;
	protected int m_iCIP_LastVisibilityCheckMS = -1;
	
	//------------------------------------------------------------------------------------------------
	override void AddMedication(ACE_Medical_Dose dose)
	{
		super.AddMedication(dose);
		m_CIP_PendingDose = dose;
	}
	
	//------------------------------------------------------------------------------------------------
	//! Called by ACE on the server
	override void AddLogEntry(string message, int authorID = -1)
	{
		super.AddLogEntry(message, authorID);
		
		float peakTime = CIP_NO_STATUS;
		float fadingTime = CIP_NO_STATUS;
		float goneTime = CIP_NO_STATUS;
		CIP_ComputeStatusTimes(m_CIP_PendingDose, peakTime, fadingTime, goneTime);
		m_CIP_PendingDose = null;
		
		m_iCIP_EntryCounter++;
		CIP_AddEntry(message, authorID, peakTime, fadingTime, goneTime);
	}
	
	//------------------------------------------------------------------------------------------------
	//! Server only: Number of entries that ACE has logged so far
	int CIP_GetEntryCounter()
	{
		return m_iCIP_EntryCounter;
	}
	
	//------------------------------------------------------------------------------------------------
	//! Server only: Log an attempt that ACE does not log
	void CIP_AddFailedAttempt(string message, int authorID)
	{
		CIP_AddEntry(message, authorID, CIP_NO_STATUS, CIP_NO_STATUS, CIP_FAILED_ATTEMPT);
	}
	
	//------------------------------------------------------------------------------------------------
	protected void CIP_AddEntry(string message, int authorID, float peakTime, float fadingTime, float goneTime)
	{
		float offset = CIP_GetServerOffset();
		RpcDo_CIP_AddEntry(m_CIP_Base, offset, message, authorID, peakTime, fadingTime, goneTime);
		Rpc(RpcDo_CIP_AddEntry, m_CIP_Base, offset, message, authorID, peakTime, fadingTime, goneTime);
	}
	
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_CIP_AddEntry(WorldTimestamp baseTime, float offset, string message, int authorID, float peakTime, float fadingTime, float goneTime)
	{
		m_CIP_Base = baseTime;
		
		// Keep only the latest failed attempt, so that retries do not push out medications
		if (goneTime == CIP_FAILED_ATTEMPT)
		{
			int previous = m_aCIP_GoneTimes.Find(CIP_FAILED_ATTEMPT);
			if (previous >= 0)
				CIP_RemoveEntry(previous);
		}
		
		if (m_aCIP_Offsets.Count() >= MAX_NUM_LOG_ENTRIES)
			CIP_RemoveEntry(0);
		
		string authorName = GetGame().GetPlayerManager().GetPlayerName(authorID);
		if (authorName.IsEmpty())
			authorName = "N/A";
		
		m_aCIP_Messages.Insert(message);
		m_aCIP_Authors.Insert(authorName);
		m_aCIP_Offsets.Insert(offset);
		m_aCIP_PeakTimes.Insert(peakTime);
		m_aCIP_FadingTimes.Insert(fadingTime);
		m_aCIP_GoneTimes.Insert(goneTime);
	}
	
	//------------------------------------------------------------------------------------------------
	protected void CIP_RemoveEntry(int idx)
	{
		m_aCIP_Messages.RemoveOrdered(idx);
		m_aCIP_Authors.RemoveOrdered(idx);
		m_aCIP_Offsets.RemoveOrdered(idx);
		m_aCIP_PeakTimes.RemoveOrdered(idx);
		m_aCIP_FadingTimes.RemoveOrdered(idx);
		m_aCIP_GoneTimes.RemoveOrdered(idx);
	}
	
	//------------------------------------------------------------------------------------------------
	//! ACE removes all drugs (e.g. on full heal), so they must not be shown as active anymore
	override void Clear()
	{
		super.Clear();
		
		if (!Replication.IsServer() || m_aCIP_Offsets.IsEmpty())
			return;
		
		RpcDo_CIP_MarkAllGone();
		Rpc(RpcDo_CIP_MarkAllGone);
	}
	
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_CIP_MarkAllGone()
	{
		for (int i = 0; i < m_aCIP_GoneTimes.Count(); i++)
		{
			if (m_aCIP_GoneTimes[i] >= 0)
				m_aCIP_GoneTimes[i] = 0;
		}
	}
	
	//------------------------------------------------------------------------------------------------
	//! Server only: Seconds since base time. Sets base time when needed.
	protected float CIP_GetServerOffset()
	{
		if (!m_bCIP_HasBase)
		{
			ChimeraWorld world = GetGame().GetWorld();
			m_CIP_Base = world.GetServerTimestamp();
			m_bCIP_HasBase = true;
		}
		
		return CIP_GetOffset();
	}
	
	//------------------------------------------------------------------------------------------------
	//! Seconds since base time
	protected float CIP_GetOffset()
	{
		ChimeraWorld world = GetGame().GetWorld();
		return Math.AbsFloat(world.GetServerTimestamp().DiffSeconds(m_CIP_Base));
	}
	
	//------------------------------------------------------------------------------------------------
	//! Server only: Remember a new infusion
	void CIP_AddSaline(float amount, float duration)
	{
		if (amount <= 0 || duration <= 0)
			return;
		
		float offset = CIP_GetServerOffset();
		RpcDo_CIP_AddSaline(m_CIP_Base, offset, amount, duration);
		Rpc(RpcDo_CIP_AddSaline, m_CIP_Base, offset, amount, duration);
	}
	
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_CIP_AddSaline(WorldTimestamp baseTime, float offset, float amount, float duration)
	{
		m_CIP_Base = baseTime;
		m_aCIP_SalineOffsets.Insert(offset);
		m_aCIP_SalineAmounts.Insert(amount);
		m_aCIP_SalineDurations.Insert(duration);
	}
	
	//------------------------------------------------------------------------------------------------
	//! Server only: An infusion ended or was removed
	void CIP_RemoveSaline()
	{
		if (m_aCIP_SalineOffsets.IsEmpty())
			return;
		
		RpcDo_CIP_RemoveSaline();
		Rpc(RpcDo_CIP_RemoveSaline);
	}
	
	//------------------------------------------------------------------------------------------------
	//! Removes the infusion that ends first
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_CIP_RemoveSaline()
	{
		int idx = -1;
		float firstEnd = 0;
		
		for (int i = 0; i < m_aCIP_SalineOffsets.Count(); i++)
		{
			float end = m_aCIP_SalineOffsets[i] + m_aCIP_SalineDurations[i];
			if (idx == -1 || end < firstEnd)
			{
				idx = i;
				firstEnd = end;
			}
		}
		
		if (idx == -1)
			return;
		
		m_aCIP_SalineOffsets.RemoveOrdered(idx);
		m_aCIP_SalineAmounts.RemoveOrdered(idx);
		m_aCIP_SalineDurations.RemoveOrdered(idx);
	}
	
	//------------------------------------------------------------------------------------------------
	//! Remaining volume of all running infusions [ml]
	float CIP_GetRemainingSaline()
	{
		int count = m_aCIP_SalineOffsets.Count();
		if (count == 0 || m_aCIP_SalineAmounts.Count() != count || m_aCIP_SalineDurations.Count() != count)
			return 0;
		
		float now = CIP_GetOffset();
		float remaining = 0;
		
		for (int i = 0; i < count; i++)
		{
			float progress = Math.Clamp((now - m_aCIP_SalineOffsets[i]) / m_aCIP_SalineDurations[i], 0, 1);
			remaining += m_aCIP_SalineAmounts[i] * (1 - progress);
		}
		
		return remaining;
	}
	
	//------------------------------------------------------------------------------------------------
	//! Medication log for the "Inspect casualty" window, newest entry first
	string CIP_GetInspectText()
	{
		int count = m_aCIP_Offsets.Count();
		if (count == 0)
			return "";
		
		float now = CIP_GetOffset();
		bool canSeeStatus = CIP_CanSeeStatus();
		
		array<string> lines = {};
		lines.Reserve(count);
		
		for (int i = count - 1; i >= 0; i--)
		{
			float elapsed = Math.Max(0, now - m_aCIP_Offsets[i]);
			string line = string.Format("%1 %2 (%3)", CIP_FormatElapsed(elapsed), m_aCIP_Messages[i], m_aCIP_Authors[i]);
			
			if (canSeeStatus && m_aCIP_GoneTimes[i] >= 0)
				line = line + " · " + CIP_GetStatusText(i, elapsed);
			
			lines.Insert(line);
		}
		
		return SCR_StringHelper.Join("\n", lines);
	}
	
	//------------------------------------------------------------------------------------------------
	protected string CIP_FormatElapsed(float elapsed)
	{
		int total = Math.Floor(elapsed);
		int hours = total / 3600;
		int minutes = (total / 60) % 60;
		int seconds = total % 60;
		
		if (hours > 0)
			return WidgetManager.Translate("#CIP-ElapsedHours", hours.ToString(), minutes.ToString(2), seconds.ToString(2));
		
		return WidgetManager.Translate("#CIP-ElapsedMinutes", minutes.ToString(), seconds.ToString(2));
	}
	
	//------------------------------------------------------------------------------------------------
	protected string CIP_GetStatusText(int idx, float elapsed)
	{
		if (elapsed >= m_aCIP_GoneTimes[idx])
			return WidgetManager.Translate("#CIP-StatusGone");
		
		if (elapsed >= m_aCIP_FadingTimes[idx])
			return WidgetManager.Translate("#CIP-StatusFading");
		
		if (elapsed >= m_aCIP_PeakTimes[idx])
			return WidgetManager.Translate("#CIP-StatusActive");
		
		return WidgetManager.Translate("#CIP-StatusRising");
	}
	
	//------------------------------------------------------------------------------------------------
	//! Cached, as the text is refreshed frequently while the window is open
	protected bool CIP_CanSeeStatus()
	{
		if (m_iCIP_LastVisibilityCheckMS != -1 && System.GetTickCount(m_iCIP_LastVisibilityCheckMS) < CIP_VISIBILITY_CACHE_MS)
			return m_bCIP_CanSeeStatus;
		
		m_iCIP_LastVisibilityCheckMS = System.GetTickCount();
		
		SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		m_bCIP_CanSeeStatus = playerController && playerController.CIP_CanSeeStatus();
		return m_bCIP_CanSeeStatus;
	}
	
	//------------------------------------------------------------------------------------------------
	//! Derive the times from ACE's own settings, so that changed drug settings are respected
	protected void CIP_ComputeStatusTimes(ACE_Medical_Dose dose, out float peakTime, out float fadingTime, out float goneTime)
	{
		peakTime = CIP_NO_STATUS;
		fadingTime = CIP_NO_STATUS;
		goneTime = CIP_NO_STATUS;
		
		// Items without a simulated dose (e.g. ammonium carbonate) have no status
		if (!ACE_Medical_Bolus.Cast(dose))
			return;
		
		ACE_Medical_Medication_Settings settings = ACE_SettingsHelperT<ACE_Medical_Medication_Settings>.GetModSettings();
		if (!settings)
			return;
		
		ACE_Medical_PharmacokineticsConfig config = settings.GetPharmacokineticsConfig(dose.GetDrugType());
		if (!config || config.m_fActivationRateConstant <= 0 || config.m_fDeactivationRateConstant <= 0)
		{
			CIP_Log.WarningOnce(string.Format("No valid pharmacokinetics for %1, status cannot be shown", SCR_Enum.GetEnumName(ACE_Medical_EDrugType, dose.GetDrugType())));
			return;
		}
		
		float ka = config.m_fActivationRateConstant;
		float kd = config.m_fDeactivationRateConstant;
		
		// Find maximum in steps of one second
		float peakValue = 0;
		float peak = 0;
		for (int t = 1; t < CIP_MAX_DURATION_S; t++)
		{
			float value = CIP_Concentration(ka, kd, t);
			if (value > peakValue)
			{
				peakValue = value;
				peak = t;
			}
			else if (value < 0.98 * peakValue)
			{
				break;
			}
		}
		
		peakTime = peak;
		fadingTime = CIP_FindDecayTime(ka, kd, peak, CIP_FADING_FRACTION * peakValue);
		goneTime = CIP_FindDecayTime(ka, kd, peak, CIP_GONE_FRACTION * peakValue);
	}
	
	//------------------------------------------------------------------------------------------------
	//! Bisection for the time after the peak at which the concentration drops below the target
	protected float CIP_FindDecayTime(float ka, float kd, float peak, float target)
	{
		float low = peak;
		float high = CIP_MAX_DURATION_S;
		
		for (int i = 0; i < 20; i++)
		{
			float mid = 0.5 * (low + high);
			if (CIP_Concentration(ka, kd, mid) > target)
				low = mid;
			else
				high = mid;
		}
		
		return high;
	}
	
	//------------------------------------------------------------------------------------------------
	//! Same kinetics as ACE_Medical_Bolus, but unscaled as only the shape matters
	protected float CIP_Concentration(float ka, float kd, float time)
	{
		// Limit for (almost) equal rates, which would suffer from float precision otherwise
		if (Math.AbsFloat(ka - kd) < 0.0001)
			return time * ACE_Math.Exp(-0.5 * (ka + kd) * time);
		
		return (ACE_Math.Exp(-kd * time) - ACE_Math.Exp(-ka * time)) / (ka - kd);
	}
}
