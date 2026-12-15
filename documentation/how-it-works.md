# How LeonidaCord works

Vodka loads LeonidaCord's native mod when GTA VI starts. The mod starts the background companion and supplies the game process identity. The companion connects to Discord and publishes the session card. When VISE and the LeonidaCord VISE add-on are installed and `text = on`, gameplay samples enrich the card.

```mermaid
flowchart LR
    Vodka["Vodka launcher"] --> Game["GTA VI"]
    Game --> Mod["LeonidaCordVodka.dll"]
    Mod --> Companion["LeonidaCord companion"]
    Companion --> Discord["Discord Rich Presence"]
    Game --> VISE["VISE runtime"]
    VISE --> Addon["LeonidaCordVise.asi"]
    Addon --> Companion
```

The companion owns the Discord connection and timer. It reconnects when Discord restarts and clears the activity after the game session ends. The VISE add-on reads only the fields exposed by VISE; it does not implement a separate memory reader.

| Source | Responsibility |
| --- | --- |
| [`src/vodka_presence.cpp`](../src/vodka_presence.cpp) | Vodka process identity and Discord presence lifecycle |
| `src/vodka_mod.cpp` | Native Vodka mod entry point and companion launch |
| `src/vise_gameplay.cpp` | VISE gameplay sampling and rich snapshot transport |
| `src/vise_catalog.hpp` | Names for VISE vehicle, weapon, and location catalogs |
| [`installer/LeonidaCord.iss`](../installer/LeonidaCord.iss) | Complete Windows installer |
| [`installer/manage-vodka.ps1`](../installer/manage-vodka.ps1) | Install, repair, inspect, and remove Vodka integration files |
