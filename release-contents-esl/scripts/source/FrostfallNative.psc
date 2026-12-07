scriptname FrostfallNative hidden
{Frostfall 3.5: bridge to Frostfall.dll, the SKSE plugin behind the HUD bars, the start-up logo and the
SKSE Menu Framework settings page. Every native call is guarded by IsInstalled(), so Frostfall runs exactly as
before (message boxes, SkyUI meters, MCM) when the plugin is not installed.}

bool function IsInstalled() global
	return SKSE.GetPluginVersion("Frostfall") > 0
endFunction

; Implemented by Frostfall.dll
bool function AutoStartEnabled() global native
function ShowStartupLogo() global native
bool function HudBarsActive() global native
float function GetPlayerWaterDepth() global native
float[] function GetCampSpot(ObjectReference akFire, float afDistance, float afAngleOffset) global native
; Reports the SkyUI widget path of an original meter (0 exposure, 1 wetness, 2 weathersense), so the HUD page can measure where it really is.
function SetOldMeterWidgetRoot(int aiMeter, string asRoot) global native

; How deep the water is at the player's feet (game units; 0 = dry ground, or Frostfall.dll not installed).
float function WaterDepthAtPlayer() global
	if IsInstalled()
		return GetPlayerWaterDepth()
	endif
	return 0.0
endFunction

; True while Frostfall.dll's HUD bars replace Frostfall's SkyUI meters (the meters then stay hidden).
bool function OldMetersHidden() global
	return IsInstalled() && HudBarsActive()
endFunction

; Called by Frostfall.dll when its HUD bars are switched on or off: hide the SkyUI meters, or bring them back.
function RefreshOldMeters() global
	GlobalVariable running = Game.GetFormFromFile(0x000A9A, "Frostfall.esp") as GlobalVariable
	if !running || running.GetValueInt() != 2
		return
	endif
	if OldMetersHidden()
		SendMeterEvent("Frostfall_RemoveExposureMeter")
		SendMeterEvent("Frostfall_RemoveWetnessMeter")
		SendMeterEvent("Frostfall_RemoveWeathersenseMeter")
	else
		SendMeterEvent("Frostfall_ForceExposureMeterDisplay", true)
		SendMeterEvent("Frostfall_ForceWetnessMeterDisplay", true)
	endif
endFunction

function SendMeterEvent(string asEvent, bool abWithFlag = false) global
	int handle = ModEvent.Create(asEvent)
	if handle
		if abWithFlag
			ModEvent.PushBool(handle, false)
		endif
		ModEvent.Send(handle)
	endif
endFunction

; Called by Frostfall.dll's menu buttons. Same steps as the MCM's Start / Stop Frostfall option.
function StartFromMenu() global
	_Frost_Main main = Game.GetFormFromFile(0x000A08, "Frostfall.esp") as _Frost_Main
	if main
		main.StartFromMenu()
	endif
endFunction

function StopFromMenu() global
	_Frost_Main main = Game.GetFormFromFile(0x000A08, "Frostfall.esp") as _Frost_Main
	if main
		main.StopFromMenu()
	endif
endFunction

; Frostfall.dll's HUD page moves and recolours the original SkyUI meters (0 = exposure, 1 = wetness, 2 = weathersense).
; Fill direction 0 = left, 1 = right, 2 = both; horizontal anchor 0 = left, 1 = right, 2 = center; vertical anchor 0 = top,
; 1 = bottom, 2 = center. X, Y, width and height are in the 1280x720 space of the SkyUI widgets.
function ApplyOldMeter(int aiMeter, int aiFillDirection, int aiHAnchor, int aiVAnchor, float afX, float afY, float afHeight, float afWidth, int aiColor) global
	CommonMeterInterfaceHandler handler = None
	if aiMeter == 0
		handler = FrostUtil.GetExposureMeterHandler() as CommonMeterInterfaceHandler
	elseif aiMeter == 1
		handler = FrostUtil.GetWetnessMeterHandler() as CommonMeterInterfaceHandler
	elseif aiMeter == 2
		handler = FrostUtil.GetWeathersenseMeterHandler() as CommonMeterInterfaceHandler
	endif
	if !handler || !handler.Meter
		debug.trace("[Frostfall] ApplyOldMeter " + aiMeter + ": no meter handler or widget")
		return
	endif
	debug.trace("[Frostfall] ApplyOldMeter " + aiMeter + ": ready=" + handler.Meter.Ready + " alpha=" + handler.Meter.Alpha + " displayMode=" + handler.DisplayMode.GetValueInt() + " opacity=" + handler.Opacity.GetValue() + " x=" + afX + " y=" + afY + " w=" + afWidth + " h=" + afHeight)
	string[] fills = new string[3]
	fills[0] = "Left"
	fills[1] = "Right"
	fills[2] = "Both"
	string[] hAnchors = new string[3]
	hAnchors[0] = "Left"
	hAnchors[1] = "Right"
	hAnchors[2] = "Center"
	string[] vAnchors = new string[3]
	vAnchors[0] = "Top"
	vAnchors[1] = "Bottom"
	vAnchors[2] = "Center"
	Common_SKI_MeterWidget meter = handler.Meter
	meter.FillDirection = fills[aiFillDirection]
	meter.HAnchor = hAnchors[aiHAnchor]
	meter.VAnchor = vAnchors[aiVAnchor]
	meter.X = afX
	meter.Y = afY
	meter.Height = afHeight
	meter.Width = afWidth
	SetOldMeterWidgetRoot(aiMeter, meter.WidgetRoot)
	handler.SetMeterColors(aiColor, -1)
	handler.ForceMeterDisplay()
	debug.trace("[Frostfall] ApplyOldMeter " + aiMeter + " done: alpha=" + handler.Meter.Alpha)
endFunction
