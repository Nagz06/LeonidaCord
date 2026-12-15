# Changelog

## v1.0.7 (2026-12-15)

- Added a version 4 shared-memory snapshot for bounded gameplay text while preserving older VISE add-on compatibility.
- Added in-game clock, resolved weather, catalogued vehicle and weapon names, nearest named VISE point of interest, and police pursuer count during active wanted levels.
- Added VISE's generic active story-mission signal when the host exposes it.
- Kept Jason/Lucia, wanted level, movement, speed, and the five-region fallback; added INI switches and format tokens for the rich fields.
- Converted setup and documentation to Vodka only and made the complete VISE-enabled installer the sole release package.
- Added manual placement instructions for the complete build and identified linker artifacts that are not runtime files.

## v1.0.6 (2026-12-14)

- Added wanted levels up to six stars, Jason and Lucia, and vehicle speed in mph or km/h.
- Added skydiving, underwater diving, climbing, sprinting, and incapacitation labels.
- Added a detailed INI for selecting gameplay details, wording, layout, speed units and rounding, artwork, and elapsed time. Setup appends missing options while preserving existing choices.
- Added experimental session-card wording and layout settings.
- Added issue templates, support diagnostics, security policy, and contribution guidance.

## v1.0.5 (2026-12-13)

- Added automatic reconnection after Discord restarts and retained the original session timer.
- Added the standalone Discord test utility and the Doctor support tool.
- Expanded setup repair and uninstall handling for managed files.

## v1.0.4 (2026-12-12)

- Added configurable artwork, session duration display, and optional VISE gameplay text.
- Added a shared-memory channel between the gameplay add-on and companion.

## v1.0.3 (2026-12-12)

- Added the LeonidaCord VISE add-on and initial movement and approximate-region labels.

## v1.0.2 (2026-12-11)

- Added optional VISE activity text and preserved existing configuration during updates.

## v1.0.1 (2026-12-11, private build)

- Added the first gameplay activity line and setup-managed add-on lifecycle.

## v1.0.0 (2026-12-11, private build)

- Added the Discord Rich Presence companion, artwork selection, and per-user Windows setup.
