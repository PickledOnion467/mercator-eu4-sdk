# Project Mercator EU4 SDK

Independent C++20 map ingestion library. EU4 installation data is read at runtime and is not distributed here. On this system, configure and build in an MSVC x64 environment initialized by `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat`, using `cmake -G Ninja`. Run `eu4_map_check <EU4 installation directory> [preview.ppm]`.

Current coverage: 24-bit uncompressed province BMP, `definition.csv`, dimensions and sea/lake/wasteland lists from `default.map`. Pixels are contiguous row-major `uint16_t` IDs; province metadata is directly indexed by the original EU4 ID. This representation is suitable for a later adapter to Alice's generated containers.

Validated on the local installation: MSVC 19.51.36260, CMake 4.4.4, Windows SDK 10.0.26100.0; 5632×2048 pixels, 4942 configured province slots, zero unmapped pixels, ten duplicate RGB entries, 668 sea entries, 125 lake entries, 0 entries in the currently parsed `wasteland` key. Measured load time was 1506 ms and map vector capacity 23,108,216 bytes (excluding parser temporaries and process overhead). A PPM preview was emitted separately. Duplicate definitions and wasteland semantics require further investigation.

Remaining work: adjacency types, terrain, rivers, positions, regional hierarchy, history, mods, scripts, saves, viewer and integration. No gameplay behavior is implied by parsing support.

Research: [jomini](https://github.com/rakaly/jomini) is a Rust parser candidate; [eu4save](https://github.com/rakaly/eu4save) is a Rust save candidate; [cwtools](https://github.com/cwtools/cwtools) and [eu4-indexer](https://github.com/Golden-Pigeon/eu4-indexer) are F# tooling candidates. [eu-toolkit](https://github.com/lnxnb/eu-toolkit) and [PolybiusTools](https://github.com/Arzyel/PolybiusTools) are mod tooling references. License verification is pending; no third-party source code was incorporated.
