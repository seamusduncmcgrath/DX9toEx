# DX9toEx
A Direct3D 9 to Direct3D 9Ex translation wrapper for Windows games

## What does it do?
Older D3D9 games on Windows struggle with a lot of stuff, with some of the worst issues being crashes on Alt-Tabbing and issues with fullscreen/windowed mode and refresh rate. D3D9Ex fixes all of these, but hardly any game ever used it.

DX9toEx is a drop-in proxy DLL that upgrades a game's D3D9 calls to D3D9Ex — no patches, no hex edits, no configuration. Just drop it in and play.

## Features

- Stable Alt-Tab — no more crashing or hanging when switching away from a game
- Faster fullscreen/windowed transitions
- Correct refresh rate handling
- Zero configuration, works out of the box
- No game files modified — fully reversible by deleting the DLL

## Installation

1. Download `d3d9.dll` from the latest release.
2. Copy it into the game's folder (next to the game's `.exe`).
3. Launch the game as normal.

To uninstall, just delete the `d3d9.dll` from the game folder.

## Tested Games

| Game | Status | Notes |
|------|--------|-------|
| Dead Island GOTY | Working | No issues |
| Dead Island Riptide (2013)| Working | No issues |
| Call Of Juarez: Gunslinger | Working | No issues |
| Dishonored | Working | No issues |
| Goat Simulator | Working | No issues |
| Sanctum | Working | No issues |
| Borderlands 2 | Working | No issues |
| Assassin's Creed | Working | No issues |
| PayDay 2 | Major Issues | Broken LODs |
| Fallout: New Vegas | Major Issues | Missing textures |
| Elder Scrolls: Oblivion | Major Issues | Missing textures
| Far Cry 2 | Major Issues | Massive visual issues |
| Assassin's Creed II | Not Working | Crashes on startup (DXVK also crashes) |
| Dead Space | Not Working | Crashes on startup |
| Telltale's The Walking Dead | Not Working | Crashes on startup |



## FAQ

**Will this work with every D3D9 game?**
Not necessarily. Most games should work fine, but games that rely on specific D3D9 behaviour that differs in D3D9Ex may have issues. Check the tested games list above, and feel free to open an issue if you run into problems or add games you've tested.

**Does this affect performance?**
It shouldn't; it may reduce average FPS slightly, but it should reduce stuttering.

**Can I use this alongside other d3d9 wrappers (ReShade, ENB, dgVoodoo, etc.)?**
Generally, no, since they use the same proxy DLL approach. Some wrappers support chain-loading, check their documentation. Also keep in mind it might not like other d3d9 wrappers
