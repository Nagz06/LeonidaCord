# Installer and manual installation

Run the single complete `LeonidaCord-Setup.exe`, select the folder containing `vodka.exe` and `vodka-launcher.exe`, then finish setup. Close Vodka and GTA VI before installing, repairing, moving, or uninstalling.

Setup installs the companion in `%LOCALAPPDATA%\Programs\LeonidaCord`, the Vodka mod in `<Vodka>\mods`, the VISE add-on in `<Vodka>\plugins`, and the doctor in `<Vodka>\bin`. It creates or updates `<Vodka>\leonidacord.ini` while preserving existing user choices. VISE itself must be installed separately.

## Manual installation

Copy the runtime files from the complete build to these locations:

| File | Location |
| --- | --- |
| `LeonidaCord.exe`, `LeonidaCordPresence.exe` | `%LOCALAPPDATA%\Programs\LeonidaCord\` |
| `LeonidaCordVodka.dll` | `<Vodka>\mods\` |
| `LeonidaCordVise.asi` | `<Vodka>\plugins\` |
| `leonidacord-doctor.exe` | `<Vodka>\bin\` |

Create `<Vodka>\mods\LeonidaCordVodka.ini`:

```ini
[LeonidaCord]
Companion=C:\Users\YourName\AppData\Local\Programs\LeonidaCord\LeonidaCord.exe
```

Replace `YourName` with your Windows account folder; enter the full path because environment variables are not expanded. Copy `leonidacord.example.ini` to `<Vodka>\leonidacord.ini`; install VISE separately to the same Vodka folder. The `.lib` and `.exp` outputs are for development and are not needed at runtime.

## Repair and uninstall

The doctor can repair the files managed by setup. Setup can also update or move the integration to another Vodka folder. Uninstall removes only managed files that still match the installed copy, and leaves modified files in place. The configuration file is preserved.
