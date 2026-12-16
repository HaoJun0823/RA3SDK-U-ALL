# RA3SDK-U-ALL

[简体中文](README.zh.md) · [Alpha16 public preview](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha16) · [Documentation](docs/README.md)

Build mods for **Red Alert 3 Uprising** and test a three-player skirmish on **one Windows PC**. This community project combines the **Jiuli** SDK tools with the **Chiyou** runtime. It is an experimental public preview.

Earlier tools and background material remain available in [HaoJun0823/RA3SDK-U](https://github.com/HaoJun0823/RA3SDK-U). That repository remains a separate project.

## Try a match

1. Install the English editions of Red Alert 3 1.12 and Uprising 1.0. Install Python 3.10 or later with the `python` command available.
2. Download **RA3SDK-U-ALL-Alpha16.zip** from the [preview release](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha16). Extract it to a short writable ASCII path such as `C:\RA3U`.
3. Run `prepare.cmd` and enter the two game folders when prompted. Preparation reads your local game files. Leave the original installations intact.
4. Open `out\Start-ABC.cmd`. In each window choose **Skirmish**. A creates a game on a map with at least three starting positions. B and C join and ready up. A starts the match.

Keep all three windows visible. All three participants are required. Cross-PC play, map downloads and online matchmaking are outside this preview. See [testing and troubleshooting](docs/testing.md) for known limitations.

## Build a mod or contribute

Start with the [Jiuli example](docs/sdk.md) or [build Chiyou from source](docs/build.md). The [runtime notes](docs/runtime.md) explain how room state reaches the simulation. The release includes the corresponding source. The two games and EA's compiler are separate prerequisites.

## License

Project code is licensed under [GNU GPL version 3 only](LICENSE). The bundled Ultimate ASI Loader retains its [MIT license](third_party/ual/LICENSE). See [component provenance](docs/components.md). This unofficial project is independent of Electronic Arts.
