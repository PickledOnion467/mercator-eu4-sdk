# Project Mercator EU4 SDK

The EU4 data layer of [Mercator](https://github.com/PickledOnion467/mercator): readers for Europa Universalis IV's map, history, scripts, saves and mods, written in a Codex session on 25 November 2026. Mercator builds against the tag `pinned-cfcdf6b`. Licensed under the GNU GPL version 3 (see LICENSE). Unofficial; not affiliated with Paradox Interactive.

## Advanced compatibility tools

The optional Python launcher adapter accepts an ordered list of descriptor/payload pairs,
or reads enabled mod positions from the observed Paradox Launcher SQLite schema in read-only
mode. Workshop IDs resolve against explicitly supplied content directories. ZIP payloads
are staged into an isolated temporary directory, with path traversal, symlinks, duplicate
names and oversized archives rejected. The compiled C++ overlay sees the staged data through
the same interface as directory mods. Direct C++ archive mounting, unsupported launcher
schemas, automatic dependency enabling and Steam-library discovery remain outside this interface.

    python tools/launcher.py PREVIEW_EXE GAME_ROOT OUTPUT_DIRECTORY --scratch SCRATCH --layer DESCRIPTOR ZIP_OR_DIRECTORY
    python tools/launcher.py PREVIEW_EXE GAME_ROOT OUTPUT_DIRECTORY --scratch SCRATCH --launcher-db DATABASE --workshop WORKSHOP_APP_DIRECTORY

Append --list to inspect the resolved playset without generating a snapshot. Additional
explicit layers append after the playset and the C++ dependency checks still apply.
Anbennar Workshop item 1385440355 loaded at 1444 with 1,464 country tags, 271 regions,
eight modeled active wars and zero unmapped bitmap pixels. The Debug load took 16,907 ms
before rendering. The configured dimensions were 5632 by 2048. Its definition CSV contains
961 entries above the configured limit. They are counted and ignored by ID, and the bitmap
run confirms that no pixels became unmapped. This is a snapshot and preview check.
Game startup effects, all mod script semantics, and different-dimension total conversions
remain unverified.

The vanilla zero-active-war result follows the installed files. CrusadeOfVarna.txt removes
the remaining opposition on 1444-11-11, and HundredYearsWar.txt first adds participants
on 1447-05-22. The snapshot applies all dated changes up to and including the start date.
Explicit country history leaders and leaders nested under monarch/heir records are now
captured with type, pips and dates. This preserves definitions, including expired records.
It does not infer an active military roster or instantiate armies, fleets or mercenaries.

    eu4_definitions GAME_ROOT OUTPUT.tsv
    eu4_inventory GAME_ROOT INVENTORY.tsv
    python tools/compatibility_db.py INVENTORY.tsv DATABASE.sqlite RANKING.tsv
    python tools/compare_save.py COMPARE_EXE GAME_ROOT SAVE REPORT.tsv SCRATCH

The static catalog retains parsed documents and top-level declaration references in
contiguous vectors. Units are keyed by file stem. Nested groups remain navigable as
script nodes. The installed scan yielded 723 documents and 10,839 declarations.
Cross-reference validation currently checks building prerequisites only. The compatibility
database groups observed script occurrences by context and retains parent keys, source
locations and argument shape. Its editable verification table separates observed evidence
from verified semantics. The generated database is a fresh index and replaces the
specified database output. The ranking reflects occurrence counts for unassessed
context candidates and is not a list of verified missing engine commands.

The comparator reads an original uncompressed EU4txt save or its gamestate and meta members in a ZIP,
and compares selected province fields with a vanilla history snapshot at the save date.
It reports save date, player, country record count and province differences. Differences
can reflect play history, enabled mods, and SDK limitations. The tool does not treat them
as parity failures. Binary gamestate, extended metadata, economic or military state comparison,
and a complete gameplay reference database remain open.

The installed defines provide an initial reference for action base costs. At zero
modifiers and before any cost adjustment, the configured inputs are 600 monarch power
for advancement of technology and 100 administrative power for boosting stability.
The SDK does not evaluate eligibility, ahead-of-time penalties, institutions, stability
cost modifiers, or the final amount charged. The AE cap boundary cases below document
only the capped province development contribution, not total aggressive expansion.

## Mod overlays, international history, trade and saves

Use DataFiles with the vanilla directory and an ordered vector of enabled Mod descriptors.
The last enabled layer wins an exact relative filename conflict. A replace_path removes
matching lower-layer paths by directory component. Dependencies must be enabled earlier by
exact name. The SDK accepts explicit application-specific Workshop content directories and
the EU4 user-data directory. It does not read the launcher playset database or discover
Steam libraries automatically. Local descriptor archive fields are recognized and rejected
with an explicit diagnostic. Native ZIP mounting, full case and precedence parity with the
launcher, and total-conversion validation remain open.

Map, geography, country and province history, and English localization now take the same
overlay. Regular localization files apply in layer order followed by localisation/replace.
The launcher and the game can have additional localization rules. Duplicate definitions
with different filenames, nonstandard map filenames and DLC selection remain limitations.

    eu4_mods GAME_ROOT USER_DATA WORKSHOP_APP_DIRECTORY [ENABLED_MOD_NAME_OR_ID ...]
    eu4_trade GAME_ROOT OUTPUT.svg
    eu4_inventory GAME_ROOT OUTPUT.tsv

The scenario snapshot includes dated bilateral relations and active wars. Relations use
inclusive starts and exclusive ends as an SDK convention. War participant additions
and removals apply in chronological and source order. The local snapshot reports 171 modeled
relations, zero active wars under these rules and 15 international-history diagnostics.
HRE chronology, other nonbilateral records, battle outcomes, military formation deployment
and simulation remain outside the evaluator.

TradeNetwork stores node membership, locations, inland flags, directed CSR edges and path
province ranges. The installed data yielded 80 nodes and 159 routes. The SVG plots straight
connections between bitmap province centroids. It approximates routes at the map seam
and leaves out game control points, trade prices, trade power, and steering calculations.

The inventory reports declaration and context candidates with relative file and source line.
It scanned 834 installed files with zero parser errors. It is an index of observed source
keys, not a registry of engine built-ins. Context matching does not determine legal scopes,
trigger meaning, effect behavior or AI evaluation. Directories outside its scan list and
generated runtime scripts are outside coverage.

The installed defines describe AE_PROVINCE_CAP as a per-province development cap shared with
warscore costing. With the installed value of 30, inputs 29, 30 and 31 give capped inputs
29, 30 and 30. These are boundary cases for that cap only. They make no claim about peace
terms, multipliers, rounding, or total aggressive expansion. Full public formula research
and game-derived reference scenarios remain open.

The save API identifies EU4txt, EU4bin and ZIP containers. It parses uncompressed EU4txt
into the ordered script document. ZIP and binary are identified only. The archived Rust
[eu4save](https://github.com/rakaly/eu4save/blob/master/LICENSE.txt) project is MIT and has
moved into the MIT [Jomini](https://github.com/rakaly/jomini/blob/master/LICENSE.txt) repository.
They are candidates for optional compressed and binary reading. No external code was
incorporated. Binary token data and Ironman parity are outside the SDK.

## 1444 scenario and previews

Call load_scenario(root, 14441111) from mercator/eu4/scenario.hpp. The snapshot owns the map, date, both CSR graphs, province histories, countries and geography. Original province IDs index the province vectors and bitmap. Country records retain their original tags. The owner vector maps each original province ID to a compact country index. Zero denotes unassigned. Unresolved tags are reported separately.

Country records include exact definition RGB, base English names, relative flag paths, capitals, government and rank, primary culture, state religion, technology group, unit type, and selected monarch and heir fields. Unhandled top-level history commands for the selected date are reported per record. Examples include government reforms, estate setup, revolt blocks, provincial modifiers and tribal ownership. Succession, regencies, unions, and other gameplay initialization remain unevaluated.

Geography vectors indexed by province ID contain area, region, superregion, continent, climate and terrain indices. Their name tables reserve zero for unknown. Terrain uses explicit province overrides first and the most frequent mapped category otherwise. Tree-based terrain and game terrain parity remain unverified. Terrain and river rasters contain top-left row-major palette indices, one byte per pixel. River topology and crossing effects remain outside this loader.

Positions retain seven raw coordinate pairs. City, standing army and port accessors select slots 0, 1 and 3. For continuous bitmap coordinates use image Y = height minus raw Y, then floor for pixel lookup. This transform was tested on five city positions. Port attachment and other placement rules remain unverified.

Run the preview executable with a game root and an existing output directory, then convert the emitted PPM files using the standard-library-only converter.

    eu4_preview GAME_ROOT OUTPUT_DIRECTORY
    python tools/ppm_to_png.py OUTPUT_DIRECTORY/political.ppm political.png

Political interiors use exact definition RGB. Water, impassable and unowned land use fixed colors. Boundaries darken one side of a color or ownership change. Province IDs, cultures, religions and trade goods use a deterministic FNV-1a hash of the identifier. Development uses a ramp based on the sum of tax, production and manpower, clamped at 40.

Set the optional CMake cache variable EU4_TEST_ROOT for the installed 1444 CTest check. The local map had 974 tags, 889 areas, 93 regions, 25 superregions and eight continents, with zero unresolved owner tags. One measured Debug snapshot took 7,057 ms before rendering. The integration check samples Stockholm, Paris, London, Constantinople and Hanseong against the installation files and bitmap. It does not establish executable parity.

Independent C++20 map ingestion library. EU4 installation data is read at runtime and is not distributed here. On this system, configure and build in an MSVC x64 environment initialized by `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat`, using `cmake -G Ninja`. Run `eu4_map_check <EU4 installation directory> [preview.ppm]`.

Current coverage: 24-bit uncompressed province BMP, `definition.csv`, dimensions and sea/lake/wasteland lists from `default.map`. Pixels are contiguous row-major `uint16_t` IDs; province metadata is directly indexed by the original EU4 ID. This representation is suitable for a later adapter to Alice's generated containers.

Validated on the local installation: MSVC 19.51.36260, CMake 4.4.4, Windows SDK 10.0.26100.0; 5632×2048 pixels, 4942 configured province slots, zero unmapped pixels, ten duplicate RGB entries, 668 sea entries, 125 lake entries. The ten duplicate colors pair random new world definition IDs 3600–3609 with 3610–3619; the current loader resolves these to the first definition. How the proprietary game executable resolves them is unverified. Impassable provinces are declared in `map/climate.txt`, while `map/terrain.txt` defines an `impassable_mountains` terrain category. The previous zero wasteland result came from reading a nonexistent `wasteland` key in `default.map`. The baseline measured load time was 1506 ms and map vector capacity 23,108,216 bytes (excluding parser temporaries and process overhead). A PPM preview was emitted separately.

Remaining work includes full movement rules, historical command semantics, mods, saves and engine integration.

Geometry increment: bitmap edge sharing, including horizontal wrap, now produces a sorted contiguous CSR graph. A separate CSR graph contains candidate traversable natural connections between like land/sea categories and parsed special links from `adjacencies.csv`; lakes and `climate.txt` impassables are excluded. These are candidate connectivity rules, not a verified recreation of EU4 army/naval access rules. Province bounds and pixel centroids use top-left image coordinates. The random-new-world RGB pairs remain ambiguous and first-definition-wins is only an SDK policy.

Script/history increment: `script::parse` stores ordered nested statements in a contiguous node vector, preserving repeated keys and source lines. `load_province_history` evaluates base fields followed by dated blocks through the requested date (currently owner, controller, culture, religion, goods, tax, production, manpower, cores and claims). It is an independent SDK interface using original province IDs. The installed 1444-11-11 history scan found 3,923 province files and 2,472 owned provinces. Province 1 resolves to SWE, Swedish, Catholic, tax 6 after a 1436 tax increment; the 1444-11-12 increment is excluded. Measured full history parse times were 14,167 ms on a first run and 958 ms on a subsequent warm-cache run. The parser and snapshot evaluator do not yet cover every Clausewitz construct or gameplay modifier.

Research: [jomini](https://github.com/rakaly/jomini) is a Rust parser candidate; [eu4save](https://github.com/rakaly/eu4save) is a Rust save candidate; [cwtools](https://github.com/cwtools/cwtools) and [eu4-indexer](https://github.com/Golden-Pigeon/eu4-indexer) are F# tooling candidates. [eu-toolkit](https://github.com/lnxnb/eu-toolkit) and [PolybiusTools](https://github.com/Arzyel/PolybiusTools) are mod tooling references. License verification is pending; no third-party source code was incorporated.
