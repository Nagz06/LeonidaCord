# Building LeonidaCord

## Requirements

- Windows x64, CMake 3.21 or newer, Visual Studio with Desktop development with C++, MSVC, and a Windows SDK.
- The VISE SDK containing `include\vise_game.hpp`. The release build always includes the VISE add-on.
- Inno Setup 6 to package the single complete installer.

Run `build.bat` from the repository root. It builds Release for x64 and writes the complete package to `bin\build\Release`. If Inno Setup 6 is installed, it also creates `bin\LeonidaCord-Setup.exe`. The VISE runtime itself is installed separately by the user into Vodka.

## Build outputs

| File | Purpose / manual destination |
| --- | --- |
| `LeonidaCord.exe`, `LeonidaCordPresence.exe` | `%LOCALAPPDATA%\Programs\LeonidaCord\` |
| `LeonidaCordVodka.dll` | `<Vodka>\mods\` |
| `LeonidaCordVise.asi` | `<Vodka>\plugins\` |
| `leonidacord-doctor.exe` | `<Vodka>\bin\` |
| `LeonidaCordDiscord.lib`, `LeonidaCordSettings.lib`, `LeonidaCordVise.lib`, `LeonidaCordVise.exp` | Linker/development artifacts; not runtime files |

For manual installation also copy `installer\leonidacord.example.ini` to `<Vodka>\leonidacord.ini` and create `mods\LeonidaCordVodka.ini` with the companion path. Install VISE separately. See [the installation guide](installer.md#manual-installation).

## Package a release

The [Build workflow](../.github/workflows/build.yml) creates one complete Windows x64 installer and uploads it as an artifact. It uses the SDK headers from [VISE v0.6.0](https://github.com/letilav0/VISE/releases/tag/v0.6.0). The [Release workflow](../.github/workflows/release.yml) attaches that installer to the GitHub release and uses the matching section from `CHANGELOG.md` as release notes.

Update `AppVersion` in [`installer/LeonidaCord.iss`](../installer/LeonidaCord.iss), add a matching changelog heading, build the release, then tag the commit with the same version. The package includes the MIT license and third-party notices.
