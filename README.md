# LeonidaCord

LeonidaCord shows your Grand Theft Auto VI session on Discord when you launch the game with [Vodka](https://github.com/skuza-oss/vodka). The complete package includes the companion, Vodka integration, diagnostic tool, and VISE gameplay add-on.

## What Discord can show

- GTA VI artwork and elapsed session time.
- Jason or Lucia, wanted level, in-game time, weather, vehicle, and equipped weapon when VISE exposes the value.
- Current movement and the nearest known point of interest, with an approximate area when no POI is close enough.
- A mission-active indicator and the number of police pursuers when available.

Gameplay details require a compatible VISE installation and `text = on` in `leonidacord.ini`. Values depend on what the current VISE/game build exposes.

## Requirements

- Windows x64, Discord desktop, GTA VI, and [Vodka](https://github.com/skuza-oss/vodka/releases) v0.7.0 or newer.
- VISE installed in the same Vodka folder for gameplay details. VISE is a separate project and is not included.

## Install

Download the single complete `LeonidaCord-Setup.exe` from Releases, close GTA VI and Vodka, then run it. Select the folder containing `vodka.exe` and `vodka-launcher.exe`. Setup installs the companion and configures the Vodka mod. Launch GTA VI with Vodka.

To enable gameplay text, open `<Vodka>\leonidacord.ini` and set `text = on`, then restart the game. Setup adds a fully enabled example configuration for new installs. Existing settings are preserved.

### Manual placement

If the installer is unavailable, place the complete build files as follows:

| File | Destination |
| --- | --- |
| `LeonidaCord.exe`, `LeonidaCordPresence.exe` | `%LOCALAPPDATA%\Programs\LeonidaCord\` |
| `LeonidaCordVodka.dll` | `<Vodka>\mods\LeonidaCordVodka.dll` |
| `LeonidaCordVise.asi` | `<Vodka>\plugins\LeonidaCordVise.asi` |
| `leonidacord-doctor.exe` | `<Vodka>\bin\leonidacord-doctor.exe` |
| `LeonidaCordDiscord.lib`, `LeonidaCordSettings.lib`, `LeonidaCordVise.lib`, `LeonidaCordVise.exp` | Build/development artifacts; not needed to run LeonidaCord |

Create `<Vodka>\mods\LeonidaCordVodka.ini` with:

```ini
[LeonidaCord]
Companion=C:\Users\YourName\AppData\Local\Programs\LeonidaCord\LeonidaCord.exe
```

Replace `YourName` with your Windows account folder. The `Companion` value needs the full path; environment variables are not expanded. Copy `leonidacord.example.ini` to `<Vodka>\leonidacord.ini`. Install VISE separately in the Vodka directory. The companion executable and its supporting runtime files must remain together if provided by the build.

## Troubleshooting

Run `<Vodka>\bin\leonidacord-doctor.exe` for setup checks, repair, a Discord test, or a support report. See [Troubleshooting](documentation/troubleshooting.md).

## Documentation

- [Configuration](documentation/configuration.md)
- [VISE gameplay details](documentation/VISE.md)
- [How it works](documentation/how-it-works.md)
- [Building](documentation/building-and-testing.md)
- [Installer and manual placement](documentation/installer.md)

## Credits

LeonidaCord is an independent community project maintained by **Nagz** (@Nagz06), based on the original project by Daimy. Grand Theft Auto VI, Discord, Vodka, and VISE are separate projects or products. VISE attribution is documented in [documentation/VISE.md](documentation/VISE.md).
