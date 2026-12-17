# Build and setup

> For the current preview see the [Alpha19 guide](alpha19.md). The notes below describe earlier implementations and test records.

[简体中文](build.zh.md) · [Guide](README.md)

## Choose a starting point

The release ZIP contains three Windows launchers, the x86 plugin, the loader and their project sources. The GitHub source archives require a build. Use a fresh writable folder so an old plugin cannot survive a rebuild. A short ASCII path avoids the original engine's filename limits.

For a source build install Visual Studio Build Tools with Desktop development with C++, x86 tools and the Windows SDK. The build locates Visual Studio with vswhere and uses the .NET Framework 4 x86 C# compiler. Python 3.10+ with its standard library is sufficient for the packaging scripts. Use a normal Python interpreter with assertions enabled.

In PowerShell at the repository root, run the following for a source build.

```powershell
.\build.cmd
python -B tools/check.py
```

The build runs a three-endpoint test without starting the games. The legacy solution in [sdk](../sdk/RA3SDK-U-Tools/RA3SDK_U.sln) is optional. Use Visual Studio with the older .NET Framework targeting packs to build its Release configuration. The original certificate bindings were removed from the project files.

## Supply local data

Close other copies of the preview. From either the built checkout or the extracted release, run the following with your actual game roots.

```powershell
.\prepare.cmd --ra3 "D:\Games\Red Alert 3" --ep1 "D:\Games\Uprising"
.\out\Start-ABC.cmd
```

Running prepare.cmd without arguments prompts for both folders. CY_RA3_DIR and CY_EP1_DIR are also supported. Each path points one level above Data. The English 1.12 and 1.0 SKU definitions must be present. Use installations matching the [component list](components.md).

Preparation verifies EP1, generates six local BIGs, compares them with [the reference hashes](../tools/alpha16.sha256) and stages three copies. It checks A–B–C and C–B–A startup using loopback only. A successful probe never launches the actual game.

Each launcher makes a private PairA, PairB or PairC folder under out. Only the staged executable's instance identifier changes. The launcher checks its hash, mounts 20 packages on the reference installation, copies cursors under the correct working directory and uses 800×600 windowed mode. Keep the three windows visible. To remove the preview, close them and remove the extracted folder. Keep any logs you need first.

## Rebuild the ZIP

From a clean Git checkout after build.cmd, run `python -B tools/package.py`. The packager uses Git's tracked paths plus a fixed list of build products. It verifies archive contents and writes a SHA-256 sidecar in dist. Never publish a copy of a prepared out directory.
