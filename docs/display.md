# Display18 local test

> For the current preview see the [Alpha19 guide](alpha19.md). The notes below describe earlier implementations and test records.

[中文](display.zh.md) · [Classic17](classic.md)

Start with Uprising-Window.cmd for an 800×600 window. Uprising-Centered1080.cmd centers a native-size client at (320,180) on a 2560×1440 display. Uprising-Desktop.cmd uses the primary monitor resolution. Hold Ctrl+Shift+F12 to request minimization from the launcher. An unresponsive game may ignore it.

The first test showed a black screen while stretching 1920×1080 to 2560×1440. This revision removes stretching, system cursor clipping and window subclassing. It still needs a live retest. The original UI layout shares pixel coordinates with mouse input.

F10 toggles scrolling. EP1 checks window mode at 0xA683FC and 0x97E449. The plugin adjusts only those queries, keeps native UI checks and snaps motion messages near the edge to the outer pixel. In Logs, CLIENT records geometry, EDGE_DIRECTION records pointer proximity and EDGE_NATIVE_BEGIN records entry into the native scroll constructor.

Uprising-60.cmd and Uprising-120.cmd are experimental. The Classic prefix selects the classic menu. The plugin samples the engine phase during extra calls at 0x64A5A9 while leaving logic updates in place. PACE records draw calls, elapsed milliseconds and the change in logic frames. Presentation rate, interpolation, game speed and synchronization still need live testing. Keep the staged game assets local.

## Small-window diagnostics

Uprising-Probe.cmd counts Direct3D 9 submissions in a framed 800×600 window. Uprising-Window60.cmd and Uprising-Window120.cmd use a borderless client of the same size with native scrolling and extra draws. The Classic variants select the classic menu.

Read PRESENT in the latest events.log under Logs. Multiply ok by 1000 and divide by ms to get accepted submissions per second. Apply the same calculation to logic to check the 15 Hz target during unpaused play. PRESENT_ERROR records device errors. A successful submission can contain a black image. EDGE_NATIVE_DELTA records changes in the scroll vector sent to the view. Verify camera movement on a map.

Run check-display.cmd from the source directory to exercise submission and device loss accounting with a hidden D3D9 window. It does not start EP1.

## Diagnosing a black screen

Run Uprising-Probe.cmd, Uprising-ProbeBorderless.cmd and Uprising-Probe60.cmd separately at 800×600. They progressively enable a framed window, borderless mode with native scrolling, then extra draws during gameplay. Spend about 30 seconds in the same scene.

Before Present the diagnostic profiles check a 32×18 sample of the back buffer every 2.5 seconds, up to 12 times. BACKBUFFER reports lit for points above luma 8 and peak for the highest luma. Only aggregates are logged. Repeated zeroes may indicate black frames or scene transitions. High values alongside successful submissions on a black display suggest investigating the output path. BACKBUFFER_UNAVAILABLE indicates unsupported sampling. Use profiles without Probe for frame measurements to avoid the extra GPU synchronization.

## UI aspect ratio and high DPI

Uprising-FitUI.cmd and Classic-FitUI.cmd choose a centered 16:9 client that fits the primary monitor. The FitUI60 variants also enable experimental drawing. A 2560×1440 screen uses the entire panel. A 3440×1440 screen leaves 440 pixels of desktop on each side. A 1280×1024 screen leaves 152 pixels above and below. Use Desktop to fill an ultrawide monitor.

The main_mouse.tac screen getters return 854 and 480. EP1 also uses 1024 and 768 in LoadVarFullScreenPosSize. The original UI assets use the engine resolution and native mouse coordinates. The plugin temporarily switches thread DPI context during window measurement and placement. The hidden window check covers seven layouts and the last input pixel. Menu hit testing, HUD placement and camera motion still require live testing.

## Classic menu startup failure

On 17 December 2026 a Classic launch exited with code 666 following a null read at 0x009F7A50. The stack included UI update return addresses 0x0096BEE4 and 0x00670D4A. The RA3 main menu imports libertySymbol, absent in EP1's fe_shared_mainMenuLib. Display18 now packages the RA3 1.12 library for Classic and checks APT imports for three quality levels. The Uprising profile keeps EP1's library. A live retest is required to confirm whether the missing symbol caused the crash.

The hidden window uses the plugin's scheduler and simple color fills. Two seconds per mode produced 120 and 240 accepted submissions on the test machine. This check does not run the simulation or establish gameplay speed or visual interpolation.
