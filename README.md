# RA3SDK-U-ALL

[简体中文](README.zh.md) · [Download Alpha19.1](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha19.1) · [Documentation](docs/README.md)

**Alpha19.1** is a Windows preview for Red Alert 3 Uprising. Play the original single-player skirmish or test two- and three-player network rooms. Jiuli provides the mod tools and Chiyou provides the multiplayer runtime. Earlier tools and research remain in [HaoJun0823/RA3SDK-U](https://github.com/HaoJun0823/RA3SDK-U).

## Get started

1. Install the English editions of Red Alert 3 1.12 and Uprising 1.0, plus Python 3.10 or later available as `python`.
2. Download **RA3SDK-U-ALL-Alpha19.1.zip** from the [release page](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha19.1). Extract it to a new writable ASCII path such as `C:\RA3U`.
3. Run `prepare.cmd` and enter the installation folders in order. It builds local assets and verifies isolated game copies. Keep the prepared directory on your PC.
4. Open the **out** folder and choose one entry below. Close the running game before changing modes.

If an older preview left Skirmish in client mode, exit all Uprising windows and run **Repair-Skirmish.cmd** from the extracted folder. It backs up skirmish settings containing a Chiyou LAN seat.

| Entry | What to do |
| --- | --- |
| Start-Solo.cmd | Choose Skirmish, select an AI opponent and start. Uses the original Uprising game and UI with no LAN plugin. |
| Start-Versus.cmd or Versus-AB.cmd | Optional Uprising dropdown for one or two windows. Choose Versus → Skirmish for solo, Network for LAN. |
| Start-AB.cmd | Open two local windows. A creates a room and B joins. |
| Start-ABC.cmd | Open three local windows. Use a map with at least three starts. |
| LAN-A.cmd, LAN-B.cmd, LAN-C.cmd | Experimental private LAN. Configure the same LAN.txt on each PC and open one seat per PC. [Setup guide](docs/alpha19.md) |

With the dedicated LAN and local multiplayer scripts, **Skirmish opens the LAN lobby**. A creates the room and selects a map. Guests join and ready up, then A starts the countdown. All configured human players must be present. Keep every instance visible. Online matchmaking, map downloads and LAN AI slots are unavailable.

Two and three endpoints have passed local transport tests. Multi-PC gameplay is experimental. The preview uses ordinary windows and the original frame rate. [Display research](docs/display.md) is archived separately.

## Development

[Build from source](docs/build.md) · [Jiuli SDK example](docs/sdk.md) · [Runtime design](docs/runtime.md) · [Alpha19.1 changes and tests](docs/alpha19.md)

Project code uses [GNU GPL version 3 only](LICENSE). The Ultimate ASI Loader retains its [MIT license](third_party/ual/LICENSE). See [component provenance](docs/components.md). This is an independent community project. The games and EA compiler are separate prerequisites.
