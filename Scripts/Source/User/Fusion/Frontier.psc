Scriptname Fusion:Frontier Hidden
{Commands of The Frontier's own NVSE plugin (TheFrontier.dll), for scripts ported from that mod. Plain Papyrus: they
only concern Steam achievements, which Fallout 4 does not have for it.}

Bool Function GetIsFrontierSteamVersion() Global
{Always False.}
	Return False
EndFunction

Function AddFrontierAchievement(String asAchievement) Global
{No Steam achievement to unlock under Fallout 4; the call is logged.}
	Debug.Trace("Fusion:Frontier: achievement " + asAchievement + " (no Steam achievements under Fallout 4)")
EndFunction
