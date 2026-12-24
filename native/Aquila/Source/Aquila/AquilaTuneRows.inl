// IDs are persistent keys. All numbers are in the units the player sees.
AQ_DIAL(GroundAlarm, "Extraction", "Gate warning", "Campaign only. Warn this early on the ground and at the gate.", "s", 0, 12, 0.5, 3)
AQ_DIAL(GroundBuffer, "Extraction", "Early recall", "Campaign only. How early the next recall can wait for cargo.", "ms", 0, 1000, 100, 200)
AQ_DIAL(GroundImpact, "Extraction", "Impact detail", "Campaign only. Set chips and sparks from ground hits.", "%", 0, 250, 10, 100)
AQ_DIAL(GroundRadius, "Extraction", "Threat radius", "Alert when a raider nears a dropship outside the view.", "m", 18, 108, 5, 63)
AQ_DIAL(GroundLift, "Extraction", "Climb framing", "Look ahead when following a ship away from the landing.", "%", 0, 150, 5, 100)
AQ_DIAL(GroundLook, "Extraction", "Free look speed", "Right drag to turn in a free view on the surface.", "%", 25, 200, 5, 100)
AQ_DIAL(OrbitAlarm, "Orbit", "Wave warning", "How early the orbital clock changes to amber.", "s", 1, 6, 1, 5)
AQ_DIAL(OrbitReady, "Orbit", "Reload preview", "Show gun readiness this early beside each health bar.", "ms", 50, 950, 50, 350)
AQ_DIAL(OrbitDiamond, "Orbit", "Gun marker size", "Size of the diamonds beside orbital health bars.", "%", 50, 150, 5, 100)
AQ_DIAL(OrbitJump, "Orbit", "Jump signal height", "Height of the light columns around the departing ship.", "%", 0, 150, 5, 100)
AQ_DIAL(PortSweep, "Stations", "Inspection glint", "Ring sweep on the charts, at port and in the Treasure Room.", "ms", 250, 2000, 50, 950)
AQ_DIAL(PortApproach, "Stations", "Chart arrival time", "Time to ease into a new galaxy or star chart.", "%", 25, 175, 5, 100)
AQ_DIAL(PortPulse, "Stations", "Core pulse", "How much the center of the AI core expands and contracts.", "%", 0, 175, 5, 100)
AQ_DIAL(PortPress, "Stations", "Press lights", "Height of the progress lights on robot and magazine presses.", "%", 50, 125, 5, 100)
AQ_DIAL(PortEase, "Stations", "Cargo shuttle easing", "How gently the Treasure Room shuttle approaches each stop.", "%", 0, 100, 5, 100)
AQ_DIAL(PortWeld, "Stations", "Welding sparks", "Set the brightness and sparks at the shipbuilder's tools.", "%", 0, 100, 5, 100)
#include "AquilaTuneTravel.inl"
#include "AquilaTuneCombat.inl"
#include "AquilaTuneContact.inl"
