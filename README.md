# <img src="documentation/images/Logo.png" alt="" width="48" height="48" align="middle"> LeonidaCord

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Maintained by **Nagz** (`@Nagz06`). This is a community fork of [Daimy's LeonidaCord](https://github.com/itzdaimy/LeonidaCord).

LeonidaCord shows Grand Theft Auto VI on your Discord profile when you play through LarpCity or Vodka on Windows. Set it up once, then use your usual launcher. Discord shows the game title, artwork, and how long you've been playing.

- Starts in the background and clears its activity when the game closes.
- Restores the same session timer if you restart Discord while playing.
- Lets you switch between two images in `leonidacord.ini`.
- With the optional VISE add-on, can show movement, nearest named point of interest, Jason or Lucia, wanted stars and pursuing police units, in-game time and weather, vehicle, weapon, and a generic active-mission status.

For example, the card can show **On foot near [nearest POI]** and **Playing as Jason | 14:45**. When the related data is available, the state can also include weather, weapon, wanted stars, police pursuers, vehicle, and mission status. These extra fields are conditional; gang attacks and heists are not identified separately.

## Discord preview

| Artwork options | Optional gameplay text |
| --- | --- |
| ![Discord activity with the default GTA VI cover artwork](documentation/images/showcase/cover1.png) | ![Discord activity showing Driving in Vice City](documentation/images/showcase/driving_vc.png) |
| ![Discord activity with the alternate VI logo artwork](documentation/images/showcase/cover2.png) | ![Discord activity showing Walking in Vice City](documentation/images/showcase/Jason_wanted_walking.png) |

## Requirements

- Windows x64 and the Discord desktop app.
- A working [LarpCity](https://github.com/larpcity/larp/releases) or [Vodka](https://github.com/skuza-oss/vodka/releases) installation. The LarpCity integration uses the stock `series-x.cmd` and `series-s.cmd` launchers. The Vodka integration uses the native mod loader in **v0.7.0**.
- For gameplay text, install the VISE **0.6.0** runtime for GTA VI **1.0.2.1**, then run the bundled LeonidaCord setup. The setup includes LeonidaCord's VISE add-on; it does not install VISE itself. See [VISE compatibility](documentation/VISE.md#build-and-compatibility).

## Install

1. Get a setup from [Nagz's releases](https://github.com/Nagz06/LeonidaCord/releases) when one is available, or [build it yourself](documentation/building-and-testing.md).
2. Close GTA VI and run setup. Select **Larp**, **Vodka**, or both. For Larp, choose the folder with `series-x.cmd` and `series-s.cmd`. For Vodka, choose the folder with `vodka.exe` and `vodka-launcher.exe`.
3. Open Discord and launch GTA VI as usual. In Vodka, leave native mods enabled and click **Play**. Make sure Discord's activity sharing is enabled if you want others to see your card.

| Setup | What it installs |
| --- | --- |
| `LeonidaCord-Setup.exe` | Rich Presence for both launchers, with LeonidaCord's VISE add-on. Install the VISE runtime separately for gameplay text. |
| `LeonidaCord-Basic-Setup.exe` | Rich Presence with the game title, artwork, and elapsed time. |

## Settings

Edit `leonidacord.ini` in the launcher folder you selected in Setup. Save the file and relaunch the game to apply changes.

```ini
; Discord artwork
image = cover
; image = cover2

; Gameplay text (requires the VISE runtime and LeonidaCord add-on)
text = on
```

Set `image = cover2` for the alternate artwork. Gameplay text is on in the supplied example. The RPC can share movement, speed, Jason or Lucia, wanted stars and pursuing police units, in-game time and weather, vehicle and weapon names, the nearest named VISE point of interest, and a generic active-mission status. Some fields appear only when the game and VISE provide them. Existing INI files keep their current `text` choice. Set `text = off` to hide gameplay details. [Configuration](documentation/configuration.md) · [Full INI example](installer/leonidacord.example.ini)

## Update or uninstall

Double-click `bin\leonidacord-doctor.exe` inside your LarpCity folder to check your setup, test Discord, repair LeonidaCord, or create a ZIP for a GitHub issue. Close GTA VI before testing Discord or repairing. See [Troubleshooting](documentation/troubleshooting.md#leonidacord-doctor).

Run setup again to update LeonidaCord, change launcher selections, repair Vodka, or move an integration to a new folder. To remove it, uninstall **LeonidaCord** from Windows **Installed apps**. Setup keeps your `leonidacord.ini` and your own launcher settings. See [Installer and uninstall](documentation/installer.md).

## Build from source

Use Windows x64 with CMake 3.21 or newer and Visual Studio's **Desktop development with C++** workload. Install Inno Setup 6 if you want to produce a setup executable.

```powershell
.\build.bat
```

An SDK-free build produces the companion and a standalone Discord test tool. Pass the VISE SDK folder to build the gameplay add-on and bundled setup. See [Building and testing](documentation/building-and-testing.md) for toolchain details and output paths.

## Documentation

| Page | What it covers |
| --- | --- |
| [How it works](documentation/how-it-works.md) | LarpCity and Vodka startup, session detection, and Discord IPC |
| [Configuration](documentation/configuration.md) | Artwork, gameplay text, and what the activity shares |
| [Installer and uninstall](documentation/installer.md) | File locations, updates, folder moves, and cleanup |
| [Gameplay text with VISE](documentation/VISE.md) | The optional add-on, detailed fields, compatibility, and limitations |
| [Building and testing](documentation/building-and-testing.md) | Build variants, the Discord test tool, and release checks |
| [Troubleshooting](documentation/troubleshooting.md) | Missing presence, artwork, gameplay text, and setup errors |
| [Changelog](CHANGELOG.md) | Changes by version |

See [Contributing](CONTRIBUTING.md) to report bugs or propose changes. Use [Security](SECURITY.md) for private vulnerability reports.

## License

LeonidaCord's original code is available under the [MIT License](LICENSE). See [Third-party notices](THIRD_PARTY_NOTICES.md) for VISE attribution and artwork.

LeonidaCord is an independent project. Grand Theft Auto VI, Discord, LarpCity, Vodka, and VISE are separate projects or products. Bring your own game and launcher installation.
