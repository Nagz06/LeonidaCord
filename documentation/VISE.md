# Gameplay text with VISE

The optional VISE add-on adds gameplay text to your Discord card on LarpCity and Vodka. A session can show **Cruising at 45 mph near [nearest POI]** alongside **Playing as Lucia | Fleeing · 3 stars | 14:45 | Sunny | Sultan | Pistol**. Values appear when available. [Configuration](configuration.md)

## Enable gameplay text

1. Install VISE **0.6.0** for GTA VI **1.0.2.1** into the runner folder. VISE's runtime and profiles must be present; for Vodka, the runtime sits beside `vodka.exe` and plugins load from `plugins`. [VISE releases](https://github.com/letilav0/VISE/releases)
2. Run `LeonidaCord-Setup.exe` and select your launcher folder. The bundled installer places `LeonidaCordVise.asi` in LarpCity's `bin\plugins` or Vodka's `plugins` folder. New INI files use `text = on`; existing INI files keep their current choice, so turn it on if it is currently off.
3. Relaunch GTA VI and load into gameplay. In Vodka, leave native mods and `LeonidaCordVodka.dll` enabled so the mod can start the companion.

Set `text = off` and relaunch GTA VI to hide gameplay fields. When VISE is absent or the sample expires, the card shows the title and any enabled artwork and timer. [Installer and uninstall](installer.md)

## Gameplay states and details

When `text = on`, the companion creates a small shared memory mapping for the runner's process ID. The add-on opens that mapping on a VISE script tick, at most once per second. It skips gameplay queries when the mapping is absent.

The add-on checks read-only loading screen and cutscene flags first. A valid player who is dead or dying gets an **Incapacitated** label. These states omit region, speed, wanted level, and protagonist. Loading labels depend on VISE being able to sample during the transition.

During gameplay, the add-on recognizes driving, riding as a passenger, motorcycles, bicycles, boats, airborne aircraft, and grounded aircraft. It reads speed from the occupied vehicle. On foot it distinguishes standing, walking, running, sprinting, and climbing. In water it distinguishes surface swimming and diving. **Skydiving** uses the game's parachute free-fall flag. The add-on can also identify Jason or Lucia and report up to six wanted stars.

The add-on searches the 2,757-point VISE location catalog and reports the nearest named point, falling back to one of five broad Leonida regions when the player is outside the catalog bounds. It also samples the in-game clock, weather, occupied vehicle name (329 VISE catalog entries), selected weapon name (117 entries), VISE's active story-mission flag when exposed by the host, and the number of law pursuers while wanted. The companion discards samples older than five seconds. VISE does not currently expose a verified gang-attack or heist state to this add-on, so those activities are not labeled separately.

New builds use a version 4 fixed-layout shared-memory snapshot with a sequence counter, sample time, and bounded UTF-8 fields. It contains no pointers or raw game coordinates. The companion still accepts version 2 and legacy samples from older add-ons. Rebuild and install the add-on and companion together to receive the richer fields. [Sampler](../src/vise_gameplay.cpp) · [Shared sample format](../src/gameplay_activity.h)

## Build and compatibility

Pass the VISE SDK to `build.bat` to compile the add-on. See [Building and testing](https://github.com/Nagz06/LeonidaCord/blob/main/documentation/building-and-testing.md#build-variants) for the paths and outputs.

The add-on uses the VISE host ABI, script tick capability, and gameplay natives for GTA VI 1.0.2.1. When updating that combination, verify that VISE loads the plugin, movement states still match gameplay, and region boundaries still make sense.

The add-on targets the VISE 0.6.0 SDK and GTA VI 1.0.2.1 native profile. The version 4 rich snapshot is built alongside the companion; live gameplay behavior still depends on the matching VISE and game versions.

Vodka 0.7.0 gameplay support targets the Windows VISE layout with `vise_core.dll` beside `vodka.exe` and `.asi` add-ons in `plugins`. A live Discord capture from Vodka confirms the movement, nearest point, protagonist, and in-game clock fields. Other fields depend on the current game state and the natives returning valid data.

## Attribution

The add-on uses the VISE SDK and adapts VISE's approximate region boundaries from `plugins/vise-menu/src/leonida_landmarks.hpp`. [VISE](https://github.com/letilav0/VISE)

```text
MIT License

Copyright (c) 2026 letilav0

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
