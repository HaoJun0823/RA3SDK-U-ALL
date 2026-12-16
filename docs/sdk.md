# Jiuli SDK

[简体中文](sdk.zh.md) · [Guide](README.md)

## Compile the first asset

Use a Windows copy of MODSDK-X with tools/BinaryAssetBuilder.exe, Schemas_EP1, SageXml_EP1, Art and builtmods containing the Static, Global and Audio manifests. Enable .NET Framework 3.5 for the x86 BAB plugin compiler. These dependencies stay on your computer.

```powershell
$env:CY_EP1_DIR = 'D:\Games\Uprising'
$env:RA3_SDK = 'D:\Tools\RA3 MODSDK-X'
python -B jiuli/tools/ep1_hash.py
python -B jiuli/tools/build_mod.py jiuli/examples/dynamics/mod.xml Dynamics
```

The [example](../jiuli/examples/dynamics/mod.xml) sets MaximumContacts to 2304. The build creates a new jiuli/builds/Dynamics_* directory with the BIG, mod SKU, Play.cmd, compiler log and asset list. Launch Play.cmd in the same environment to test the standalone mod. The three-window launcher uses a separate configuration. For another project, name its entry file mod.xml and choose a 1–15 character ASCII alphanumeric name beginning with a letter.

## What the builder changes

1. [build_mod.py](../jiuli/tools/build_mod.py) copies the compiler and EP1 schemas to a temporary directory. [registry.py](../jiuli/tools/registry.py) builds Jiuli.dll from [Probe.cs](../jiuli/Probe.cs) and changes the copy's XML plugin registration. The original compiler installation stays untouched.
2. BAB produces linked v6 streams. [sage_stream.py](../jiuli/tools/sage_stream.py) validates the stream lengths and converts the prefixes. The manifest header grows from 48 to 52 bytes. The 48-byte asset records retain their structure. The bin, relo and imp streams grow from four to eight header bytes. Prefix conversion leaves asset payloads unchanged.
3. [ep1_hash.py](../jiuli/tools/ep1_hash.py) derives the global hash and type mappings from installed EP1 manifests. It writes the type hash at record offset 8 and resolves references using the local package and the installed catalog. A reference consists of two little-endian 32-bit integers, type and instance. When an instance occurs under several types, the resolver checks the owner's official references. It uses occurrence order only if the two reference sequences agree. One explicit compatibility case maps B22F87C9 to F0F08712 when the alternative is 61D7EA40. Unresolved cases stop the build. See dependencies.csv when generated.
4. If the stream dependency list is empty, the converter adds static, global and audio. The packer writes four streams at the root, low and medium quality paths. It reads back all twelve entries. This checks the package structure. Visual or gameplay behavior still needs a test in Uprising.

## What the hashes mean

[FastHash](../jiuli/tools/fasthash_check.py) operates on bytes with 32-bit wraparound. The identifier cases here seed it with byte length. GameObject yields 942FFF2D. Preserve case for type and UI command names. Examine instance normalization separately. A type ID can remain stable while the binary layout hash changes. An identical hash alone cannot verify field offsets, imports or weak references.

The [checked catalog](../jiuli/tools/types.csv) compares the three SDK manifests with the installed game. Of 251 rows, 188 match, 53 differ and 10 appear only in the EP1 sample. The smaller historical comparison of 34 differences in 146 types used a different input set. Regeneration writes out/types.csv so changes are visible without rewriting the reference.

The ten added rows cover DynamicsSettings, AudioEventOverridable, two music conditions, two main-menu personality types, ScenarioManagerData, UIScenarioMapPreview, UIMouseTacticalRedAlertButton and YurikoHotKeys. Their adapters have different limits. [Audio](../jiuli/tools/audio_ep1.py) converts direct child nodes temporarily and restores the type, names and matching references. Personality art uses installed texture IDs. [Scenario data](../jiuli/tools/scenario.py) derives weak identifiers from ScenarioTemplates.xml and the installed StaticStream, then requires an exact re-encoding of the original data before accepting edits. Arbitrary new weak identifiers, complex inheritance and deeply nested includes remain experimental.

## Earlier tools

The [historical solution](../sdk/RA3SDK-U-Tools/RA3SDK_U.sln) preserves StringTrapper and TypeHashReader for inspection, the manifest and stream header fixers for format experiments, and the asset and type hash fixers for older workflows. Keep backups when using these utilities. Jiuli handles the complete compile, resolve and package path above.
