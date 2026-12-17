# Classic17 local experiment

> For the current preview see the [Alpha19 guide](alpha19.md). The notes below describe earlier implementations and test records.

[简体中文](classic.zh.md) · [Guide](README.md)

This experiment uses the local Alpha16 checkout plus six previously built campaign packages. It has not been published. The public Alpha16 ZIP is unchanged. The classic configuration reads local game assets and is tied to this computer.

## Entry points

| Script | Behavior |
| --- | --- |
| Classic-Desktop.cmd | Launch A at primary display resolution, borderless |
| Classic-Window.cmd | Launch A in an 800×600 borderless window |
| Classic-ABC.cmd | Launch all three roles with the classic menu |
| Uprising-Desktop.cmd | Use the Uprising menu at desktop resolution |
| Uprising-ABC.cmd | Use the Alpha16 menu and windowed LAN route |

Classic mode uses RA3's original six top-level menu groups. Versus has Skirmish, Online and Network. The local Network route retains the three-slot LAN setup. The Online route opens an offline lobby preview. Its game list is empty, and the create and join commands have no network backend. Career statistics are queried through the original component. The preview adds no invented statistics or simulated players.

[The UI generator](../tools/classic.py) checks all 27 mission map paths, all 27 briefing streams and the video and audio keys for 30 primary films. Three alternate ending identifiers have no verified matching media. The menu uses the merged 1.12 UI. The underlying Chiyou loader still expects EP1 1.0. The campaign mod supplies three RA3 factions, leaving the separate Uprising launch route available. Both local installations contain six PC tutorial maps. The presence of the AI commander map does not prove that EP1 enumerates the lesson.

## Rebuild with local inputs

Use the [Alpha16 prerequisites](build.md). Set CY_RA3_DIR and CY_EP1_DIR to the installation roots. Build and prepare the runtime, then copy the six generated BIGs from out/Assets into a fresh local destination's Assets subdirectory. Supply the local CYClassic SKU with the matching mod.xml and the existing CYMaps, Films00, Films01, CYNames and CYText files. Those inputs are outside the public checkout. Keep both the input and output paths short and ASCII.

```powershell
python -B tools/classic.py --out ..\Classic17 --story "D:\Local\classic\CYClassic_1.0.skudef"
python -B tools/stage_classic.py --out ..\Classic17
```

The second command checks launches without starting a match. Do not redistribute a staged folder. It contains locally generated game data and copies of installation files.

## Test boundaries

The menu, film playback, tutorial enumeration, statistics and scrolling require a live check. F10 toggles the five-pixel edge zone. Moving outside the window, losing focus, holding a modifier or clicking either mouse button releases any synthetic arrow keys. The cursor is not globally confined. At high DPI check that the visible edge and the reported client size coincide.

The display-timing review found shared timing state near the simulation and message loop. A game-speed change could invalidate lockstep. No 60 or 120 FPS override is enabled. A future test must compare presentation timestamps with elapsed simulation time on all three windows. The existing 16 ms input timer measures neither rendering speed nor simulation rate.