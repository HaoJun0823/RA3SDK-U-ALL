# Component provenance

> For the current preview see the [Alpha19 guide](alpha19.md). The notes below describe earlier implementations and test records.

[简体中文](components.zh.md) · [Guide](README.md)

The project uses [GPL-3.0-only](../LICENSE) for its own source, including the runtime, launcher, Jiuli tools and build scripts. The public ZIP carries the matching source. Existing authorship notices in the six historical C# projects are retained. Earlier materials are available from [HaoJun0823/RA3SDK-U](https://github.com/HaoJun0823/RA3SDK-U).

The sole tracked DLL is the maintainer-supplied Win32 [Ultimate ASI Loader v9.0.0](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v9.0.0), distributed under [ThirteenAG's MIT license](../third_party/ual/LICENSE). The build copies it unchanged as winmm.dll. Its version metadata identifies the product. The hash below identifies the supplied file. Upstream archive identity has not been established. Windows XP compatibility of the full preview is unverified. The runtime uses BCrypt and GetTickCount64, and preparation requires modern Python.

| Local input | SHA-256 |
| --- | --- |
| winmm.dll | `f8a9852c0a26e356b095661f6b85079f6f95098558f5c3453d9a96fc8cceb28e` |
| ra3_1.12.game, reference | `dc54c54aa40d48bf2605cd5616f01e19fb1b3859b9dbe03dfa6dc28e6921e4b0` |
| ra3ep1_1.0.game, required | `aba6a8825a744a78487837d78ad5992962257ce68404f639d600f11deea2580b` |

The games, official tools, XML libraries, campaign content and game-derived BIGs are supplied locally. No license for those inputs is granted here. The test package does not include Steam libraries, game executables, generated profiles or research logs. Install the preview in its own folder. Do not place this loader in a system folder.
