# Troubleshooting

Run `<Vodka>\bin\leonidacord-doctor.exe` to check the Vodka integration, test the local Discord connection, repair managed files, or create a report ZIP for a GitHub issue.

| Symptom | What to check |
| --- | --- |
| No activity appears | Open Discord desktop and enable activity sharing. Launch GTA VI with Vodka and confirm LeonidaCord is enabled in Vodka Mods. |
| Activity shows the game but no gameplay details | Check `text = on` in `<Vodka>\leonidacord.ini`. Confirm VISE is installed in that Vodka folder and `LeonidaCordVise.asi` is in `plugins`. Gameplay values depend on VISE and game build support. |
| The Discord test fails | Open the Discord desktop app, close GTA VI and Vodka, then rerun the doctor test. |
| The companion does not start | Confirm `LeonidaCordVodka.dll` is in `<Vodka>\mods` and `mods\LeonidaCordVodka.ini` points to the companion executable. |
| Setup cannot update files | Close Vodka and GTA VI, then rerun the complete installer. Check the setup log for a file access error. |
| Artwork is unexpected | Edit the `image` option in `<Vodka>\leonidacord.ini`; supported keys are `cover` and `cover2`. |

The doctor report contains setup checks and recent companion events. Review it before attaching it to an issue; it does not include game memory or personal files.
