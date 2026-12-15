# Configuration

Edit `leonidacord.ini` beside LarpCity's `options.ini` or beside `vodka.exe`. Save as UTF-8 and relaunch the game after editing. When you reinstall, Setup preserves the existing file and appends missing options with explanations under `LeonidaCord settings added by Setup`. Most added options are commented out so you can enable individual overrides. The full example is also in the LeonidaCord install folder as `leonidacord.example.ini`. [Full INI example](../installer/leonidacord.example.ini)

## Common options

| Setting | Values and defaults |
| --- | --- |
| `image` | `cover` by default, `cover2` for the alternate image, or `off` to hide the artwork. |
| `game_profile` | `off` by default. Set to `on` to try the GTA VI catalog ID for Discord's built-in Game Profile. |
| `timer` | `on` by default. Set to `off` to hide elapsed time. |
| `text` | `on` in the supplied example and new setup INI. Set to `off` to hide gameplay details. Requires the [VISE add-on and runtime](VISE.md). |
| `show_location`, `show_wanted`, `show_character`, `show_speed`, `show_time`, `show_weather`, `show_vehicle`, `show_weapon`, `show_mission`, `show_pursuers` | Each defaults to `on` when gameplay text is enabled. Set any to `off` to hide that information. |
| `speed_unit` | `mph` by default. Use `kmh` for km/h. |
| `speed_min` | Minimum speed to display, in the chosen unit, before rounding. Whole numbers from 0 to 100. Defaults to 5. |
| `speed_step` | Round to the nearest multiple in the chosen unit. Whole numbers from 1 to 25. Defaults to 5. |

Keys and values are case-sensitive. `;` and `#` start comments, including after a value. The last active entry for a key wins. Omitted settings and invalid numbers or switches use their defaults.

## Customize the text

With the supplied settings, the two Discord fields can show **Cruising at 45 mph near [nearest POI]** and **Playing as Lucia | Fleeing · 3 stars | 14:45 | Sunny | Sultan | Pistol | On a mission | Pursued by 4 units**. Values depend on current gameplay and VISE data. Change `details_format` and `state_format` to put fragments on either field. An empty field value hides that field.

| Token | What it inserts |
| --- | --- |
| `{activity}` | Movement or transition label, including vehicle speed when available. |
| `{location}` | The nearest named POI or a fallback region phrase with a leading space. Use `{activity}{location}` to join them. |
| `{wanted}` | A wanted label when the player has one to six stars. |
| `{character}` | A label for Jason or Lucia when the game identifies them. |
| `{context}` | Available protagonist, wanted level, clock, weather, vehicle, weapon, mission, and pursuer labels joined by `context_separator`. |
| `{speed}`, `{unit}` | The rounded vehicle speed number and `mph` or `km/h`. |
| `{clock}` | In-game time as `HH:MM`. |
| `{weather}` | Resolved in-game weather label. |
| `{vehicle}` | Localized name of the occupied vehicle when the game returns one. |
| `{weapon}` | Localized name of the equipped weapon when the game returns one. |
| `{mission}` | Configurable mission status when VISE's story flow reports an active mission. |
| `{pursuers}` | Number of police pursuers when the player has a wanted level. |

Unavailable tokens expand to empty text. `{context}` conditionally joins the available character, wanted, clock, weather, vehicle, weapon, mission, and pursuer values using `context_separator`. The supplied layout avoids leftover separators by putting that join inside `{context}`. Use the example's `label_*`, `location_*`, and `speed_format` options to change the wording. A line needs at least two characters and is shortened if it exceeds 128 UTF-8 bytes.

For example, to show speed in km/h, keep the location and wanted level, and hide character identity:

```ini
text = on
speed_unit = kmh
show_character = off
details_format = {activity}{location}
state_format = {wanted}
```

## What Discord receives

Discord receives the game title and any enabled artwork, timer, and formatted gameplay fields. Loading, cutscenes, and incapacitation use generic labels. The VISE add-on sends the nearest named catalog point when available, falling back to an approximate region. It sends a place name, not raw player coordinates. Discord's activity sharing settings control who can see your activity. [Gameplay text](VISE.md) · [Discord IPC](how-it-works.md#discord-ipc)

## Where the artwork comes from

`cover` and `cover2` are artwork keys on LeonidaCord's Discord application (`1580938487501168728`). Discord resolves the selected key when it renders the card.

A fork with its own artwork can register its own Discord application, upload the assets there, and update the application ID in [`src/larp_presence.cpp`](../src/larp_presence.cpp) and the companion mutex in [`installer/LeonidaCord.iss`](../installer/LeonidaCord.iss). Use an independent installer AppId and install directory if the fork needs to install alongside LeonidaCord. [Testing a custom asset key](building-and-testing.md#test-discord-without-the-game)

## Discord Game Profile

Set `game_profile = on` and relaunch to try Discord's GTA VI catalog ID. Depending on the client, the game title or icon can open Discord's built-in Game Profile. Discord chooses the artwork in this mode. If Discord rejects the catalog activity, LeonidaCord uses its own application and your `image` setting for the rest of the session. [Discord Game Profile overview](https://discord.com/blog/discord-update-june-25-2026-changelog)
