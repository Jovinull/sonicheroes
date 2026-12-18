# Decompilation work tracking

This file records active ownership so parallel decompilation work does not overlap.

| Owner | Scope | Status |
| --- | --- | --- |
| Claude-02 2026-12-17 | movieD game code `.text 0xB4`–`0x87CC` and CRI pixel converters `0x5CC3C`–`0x604FC` | In progress: `movieD/movie_manager.cpp`, `movieD/moviePlaySub.cpp`, `movieD/adv_menu.cpp` and `movieD/adv_staffroll.cpp` (`0xB4`–`0x54C8`) complete and matching; `movieD/adv_window.cpp` (`0x54C8`–`0x87CC`) reconstructed, 21/22 functions exact (NonMatching); CRI pixel converters still open. |
| Codex 2026-10-12 | `rel/sp_dashpanel.cpp`, whole Stage 40 dash panel | Fourteen native bodies and owned data exact; corrected original boundaries and five module-local base aliases; full verification recorded in the PR |
| Codex 2026-10-13 | `game/enemy_voice.cpp`, GameCube-inferred controller-family unit | Native 11/11 bodies, five owned sections and 113 relocations exact; class-name pointers included, two native class labels corrected, no object permutation. All 18 artifact hashes and 204 tests pass; historical filename/boundary remains an explicit hypothesis. |
| Codex 2026-10-12 | `rel/o_s11_door.cpp`, complete Stage 11 door unit | Complete on `decomp/s11-door-20261012`: 15/15 functions, 5,408 code bytes, 636 owned data bytes and 353 relocations exact; all 18 artifact hashes and 187 tests pass; stacked on PR #623 |
| Codex 2026-10-12 | `game/calc_colli.cpp`, complete collision utility unit | Complete: all eight native instruction streams, owned data and 77 relocations exact after documented scalar-atom reordering; full verification recorded in the PR |
| Claude Code | AutoSaveD ADV units (PR #116 scope, taken over) | Complete: `adv_draw`, `adv_draw_constants`, `adv_window`, `adv_menu` ported from the matching AdvertiseD sources; all 18 hashes exact |
| Codex 2026-10-06 | `game/matrix.cpp`, recovered matrix API declarations and symbol names | Complete locally on `decomp/whole-tu-20261006`: 16 functions, all seven owned sections and 104 relocations exact; full G9SE8P release and 18 hashes pass; publication pending |
| Codex 2026-10-12 | `game/calc_movcolli.cpp`, complete moving-collision unit | Complete on `decomp/calc-movcolli-whole-20261012`: all three functions, 9,176 code bytes, 72 owned data/EH bytes and 103 relocations match directly from C++; no normalizer; full G9SE8P all-source/release verification, 204 tests and 18 artifact hashes |
| Codex 2026-10-07 | `game/miscs.cpp`, complete eleven-function utility unit | Complete on PR #557; eleven source bodies exact, six compiler scalar atoms reordered; native DOL and all 17 RELs byte-identical |
| Codex 2026-10-12 | `game/calc.cpp`, complete interpolation and matrix-rotation unit | All eight bodies compile natively; scoped optimization fixes `GetRotYXZ` and removes the ten-field instruction normalizer. All-source compilation, fresh main DOL plus 17 REL hashes, 196 tests and 64 post-processor checks pass; see `docs/calc-register-evidence.md`. |
| Codex 2026-10-06 | `game/octreeColli.cpp`, complete collision-query unit | Active on `decomp/octree-colli-20261006`; PR #562 ready: all nine native functions, owned sections and 103 relocations exact; native G9SE8P build, 18 hashes, 55 tests and policies pass |
| Codex 2026-10-06 | `game/octree.cpp`, complete octree and collision-list unit | Ready on `decomp/octree-20261006`; all ten functions and owned sections native-match, 37 relocations exact; full G9SE8P build, 18 hashes, 55 tests and policies pass |
| Codex 2026-10-13 | `game/light.cpp`, complete CLIGHT/RP_Light unit | Complete on `decomp/light-native-20261013`: 26/26 native functions, 7,732 code bytes, 676 owned non-text bytes and 263 relocations exact; register postprocessor removed; all 18 artifact hashes, 196 tests and policies pass |
| Codex 2026-10-06 | `game/gParam.cpp`, game parameter unit at `0x800663D0`–`0x80067050` | Active on `decomp/gparam-20261006`; complete: 27 functions and 191 relocations exact; native G9SE8P build, 18 hashes and 55 tests pass |
| Codex 2026-10-06 | `game/locateTable.cpp`, five functions and owned locator/timer tables | Active on `decomp/locate-table-20261006`; complete: five functions, owned data and 43 relocations exact; native G9SE8P build, 18 hashes and 55 tests pass |
| Codex 2026-10-07 | `game/enemy/e_database.cpp`, complete twelve-function enemy resource database | Complete on `decomp/e-database-20261007`; twelve source-exact methods, 2,380 text bytes, 67 exact relocations and all owned sections; all 18 native image hashes and 55 tests pass |
| Codex 2026-10-06 | `game/one.cpp`, complete ONEFILE archive unit | Complete on `decomp/one-20261006`; 25 GameCube bodies at `0x800BA7F8–0x800BCE78`, including two platform-specific methods; all 25 bodies source-exact, with 422 relocations and exception metadata exact; all 18 native image hashes and 55 tests pass |
| Codex 2026-10-06 | `game/misc.cpp`, `0x800D5844`–`0x800D7B18`, complete 30-function unit | Active on `decomp/misc-20261006`; complete candidate integrated; 26/30 functions exact, four geometry helpers pending; original object linked; G9SE8P build, 55 tests and 18 hashes pass |
| Codex 2026-10-06 | `game/material.cpp`, complete `DealMaterial` unit `0x80119588–0x80119FE8` | Reserved on `decomp/material-20261006`; Complete Matching C++; 29 bodies and owned sections exact, native DOL and all 17 RELs byte-identical; no object normalizer |
| Codex 2026-10-06 | `game/object.cpp`, complete object utility unit `0x8005BEC4–0x8005F490` | Complete on `decomp/object-20261006`; 79 bodies, 78 source-exact plus ten normalized register fields; native DOL and all 17 RELs byte-identical |
| Codex 2026-10-06 | `game/plugin/materialcolorchange.cpp`, complete material color change plugin | Complete C++ reconstruction; sixteen bodies and owned sections exact, byte-identical native DOL and all 17 RELs; no object normalizer |
| Codex 2026-10-06 | `game/vertical_colli.cpp`, complete three-function vertical collision unit | Complete on `decomp/vertical-colli-20261006`; three bodies and all owned sections exact, byte-identical native DOL and all 17 RELs |
| Codex 2026-10-07 | `game/game2pTable.cpp`, complete five-function two-player table unit | Complete on `decomp/game2p-table-20261007`; five bodies and four owned tables; 12-field documented register normalization, 18 hashes and 70 tests pass |
| Codex 2026-10-07 | `game/enemy/e_mtnpath.cpp`, complete ten-function enemy motion-path unit | Complete on `decomp/e-mtnpath-20261007`; all ten bodies source-exact, 70 relocations and all owned payloads match; 18 hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_utility_hierarchy.cpp`, complete three-function hierarchy utility unit | Complete on `decomp/e-utility-hierarchy-20261007`; all three bodies and owned sections source-exact; 16 relocations, 18 hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_utility_system.cpp`, complete two-function timer utility unit | Complete on `decomp/e-utility-system-20261007`; two functions and all 208 text bytes source-exact, two relocations, 18 hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_utility_render.cpp`, complete eight-function render utility | Complete on `decomp/e-utility-render-20261007`; all eight bodies and owned sections source-exact, 51 relocations, 18 hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_material.cpp`, complete six-function material-texture unit | Complete on `decomp/e-material-20261007`; all six bodies source-exact, 31 relocations, all owned payloads, 18 hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_communication.cpp`, complete enemy command and status unit | Complete on `decomp/e-communication-20261007`; all five functions, 19 relocations and owned sections source-exact; all 18 native hashes and 62 tests pass |
| Codex 2026-10-07 | `game/rankTable.cpp`, complete score/time/voice rank unit | Complete on `decomp/rank-table-20261007`; three functions, 1,340 text bytes, 1,500 data bytes and 41 relocations source-exact; all 18 hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_utility_rw.cpp`, complete recursive frame-search utility | Complete on `decomp/e-utility-rw-20261007`; two source-exact functions, all owned sections and 11 relocations; all 18 native hashes and 62 tests pass |
| Codex 2026-10-07 | `game/locateTable.cpp`, complete locator and timer unit | Complete on `decomp/locate-table-20261007`; five functions, all tables/DemoLocator and 43 relocations source-exact; all 18 native hashes and 62 tests pass |
| Codex 2026-10-07 | `game/storyTable.cpp`, complete story manager replacing provisional voice_sequence fragment | Complete on `decomp/story-table-20261007`; thirteen functions, all owned sections and 200 relocations source-exact; all 18 native hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_gadget.cpp`, complete enemy gadget base class and emitted virtual methods | Complete on `decomp/e-gadget-20261007`; fourteen bodies and all owned sections/41 relocations exact; eighteen artifact hashes and 69 tests pass |
| Codex 2026-10-07 | `game/enemy/e_utility_search.cpp`, complete five-body player search unit | Complete on `decomp/e-utility-search-20261007`; all five bodies and 29 relocations raw exact; eighteen artifact hashes and 62 tests pass; leading helper ownership explicitly inferred |
| Codex 2026-10-07 | `game/enemy/e_summon.cpp`, complete enemy summoning class | Complete on `decomp/e-summon-20261007`; all three surviving bodies/owned sections/41 relocations exact, duplicate helper discarded normally; eighteen artifact hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_scoreman.cpp`, complete enemy scoring manager | Complete on `decomp/e-scoreman-20261007`; twelve bodies/owned sections/77 relocations exact; normal duplicate-helper discard; eighteen artifact hashes and 62 tests pass |
| Codex 2026-10-07 | `game/enemy/e_powercore.cpp`, complete power-core manager and object unit | Complete on `decomp/e-powercore-20261007`; fourteen bodies and all owned storage exact, no normalizer; DOL and all 17 REL hashes pass |
| Codex 2026-10-07 | `game/enemy/e_iconman.cpp`, complete icon manager and mission-failure unit | Complete on `decomp/e-iconman-20261007`; seventeen bodies and owned storage exact, no normalizer; DOL and all 17 REL hashes pass; mission-failure ownership documented as GC inference |
| Codex 2026-10-07 | `game/enemy/e_motion.cpp`, complete enemy motion-control unit | Complete on `decomp/e-motion-20261007`; seven surviving bodies and all owned sections exact with documented three-field register normalization; DOL and all 17 REL hashes pass |
| Codex 2026-10-07 | `game/enemy/e_link.cpp`, complete enemy linking and manager unit | Complete on `decomp/e-link-20261007`; ten bodies / 2,904 bytes, 60 relocations and owned storage exact; no normalizer. Main DOL + 17 REL hashes and 62 tests pass. |
| Codex 2026-10-07 | `game/enemy/e_ringlaser.cpp`, complete enemy ring-laser unit | Complete on `decomp/e-ringlaser-20261007`; seven bodies / 1,812 bytes, 110 relocations and owned storage exact; no normalizer. Main DOL + 17 REL hashes and 62 tests pass. |
| Codex 2026-10-07 | `game/enemy/e_shockwave.cpp`, complete enemy shock-wave unit | Complete on `decomp/e-shockwave-20261007`; eight bodies / 2,780 bytes, 297 relocations and owned storage exact; no normalizer. Main DOL + 17 REL hashes and 62 tests pass. |
| Codex 2026-10-07 | `game/effect/eff_bomb.cpp`, complete bomb-effect unit | Complete on `decomp/eff-bomb-20261007`; nine bodies and owned storage exact after documented eight-field constructor register normalization; all eighteen outputs and 77 tests pass |
| Codex 2026-10-07 | `game/effect/eff_dush.cpp`, complete dash-effect unit | Complete on `decomp/eff-dush-20261007`; seven bodies and all owned sections exact from source, no normalizer; all eighteen outputs and 62 tests pass |
| Codex 2026-10-13 | `game/effect/eff_footprints.cpp`, complete footprint-effect unit | Complete on `decomp/footprints-native-20261013`: all seven native bodies and owned storage exact; register postprocessor removed; all-source/release builds, all eighteen output hashes, 189 tests and policies pass |
| Codex 2026-10-07 | `game/player/player_search.cpp`, complete player search unit | Complete on `decomp/player-search-20261007`; four bodies, four owned sections and 32 relocations raw exact; all 18 target hashes and 62 tests pass; no object normalizer |
| Codex 2026-10-07 | `game/player/player_barrier.cpp`, complete player barrier unit | Complete on `decomp/player-barrier-20261007`; seven definitions, six raw-exact bodies, eight owned ranges and 132 relocations; all 18 hashes and 62 tests pass; no object normalizer |
| Codex 2026-10-07 | `game/effect/eff_crash3d.cpp`, complete crash effect unit | Complete on `decomp/eff-crash3d-20261007`; 26 definitions, 21 survivors, 504 relocations and seven owned ranges; guarded existing-pool order correction, all 18 output hashes and 76 tests pass; awaiting PR review |
| Codex 2026-10-07 | `game/effect/eff_ball.cpp`, complete ball effect unit | Complete on `decomp/eff-ball-20261007`; eleven definitions/survivors, eight owned ranges and 176 relocations match from C++ source; all 18 output hashes and 62 tests pass; awaiting PR review |
| Codex 2026-10-07 | `game/effect/eff_brim.cpp`, complete brim/fly-jump effect unit | Complete on `decomp/eff-brim-20261007`; 35 ordinary definitions plus six header accessors, 38 survivors, nine ranges/625 relocations; existing pool/EH atom normalization, all 18 output hashes and 82 tests pass; awaiting PR review |
| Codex 2026-10-07 | `game/effect/eff_rocketaxel.cpp`, complete rocket effect unit | Complete on `decomp/eff-rocketaxel-20261007`; 21 definitions, 17 survivors, eight ranges/375 relocations match from C++ source; all 18 output hashes and 62 tests pass; awaiting PR review |
| Codex 2026-10-07 | `game/effect/eff_thunderbomb.cpp`, complete thunder-bomb effect unit | Complete on `decomp/eff-thunderbomb-20261007`; 18 definitions, 10 survivors, eight ranges/185 relocations match from C++ source; all 18 output hashes and 62 tests pass; awaiting PR review |
| Codex 2026-10-06 | `game/setObj.cpp`, complete set-object base unit | Complete on `decomp/setobj-20261006`; nine bodies and all owned sections exact; byte-identical native DOL, no object normalizer |
| Codex 2026-10-06 | `game/c_colli_react.cpp`, complete collision reactor unit | Complete Matching C++ reconstruction; 42 bodies, all owned sections and linked image exact with documented single-inline-atom normalization; PR preparation |
| Codex 2026-10-12 | `game/scanpath.cpp`, complete path scanning/manager unit | All sixteen surviving bodies compile natively with scoped optimization for `CalcPNNPntParam`; removed the four-field instruction normalizer. Fresh main DOL plus all 17 REL hashes, all-source compilation, 198 tests and 64 post-processor checks pass; see `docs/scanpath-unit-evidence.md`. |
| Codex 2026-10-12 | `game/pathctrl.cpp`, complete CLASS_PATH control unit | Complete on `decomp/pathctrl-20261012`; eight native bodies, all owned data and 110 relocations exact after existing scalar atom order correction; 100% code/data report, all 18 artifact hashes and 195 tests pass |
| Codex 2026-10-06 | `game/message.cpp`, complete GameCube font/message unit | In progress on `decomp/message-20261006`; complete: nine surviving functions, eight owned sections and 141 relocations exact; native G9SE8P build, 18 hashes and 55 tests pass |
| Codex 2026-10-06 | `game/mobject.cpp`, complete GameCube module support and default world/camera unit | Complete native object on `decomp/mobject-20261006`: 11/11 functions, owned data and 147 relocations exact; depends on linker metadata fix PR #550; full G9SE8P native-source release/all-source build, 55 tests and all 18 hashes pass |
| Claude Code | GX graphics library | Active; reserved |
| Codex | `game/cri/axrna.c` | Attempted; no net improvement after source-form and compiler-flag trials |
| Codex | `game/cri/svm.c` | Attempted; BSS layout identified, but no net object improvement |
| Codex | `game/cri/rnares.c` | Attempted; aggregate evidence retained, no text improvement without synthetic layout code |
| Codex | `game/rw_gcn_raster.c` | Complete for now; PR #497 took the unit 17.8% -> 28.4% matched (30/47 functions). What is left is register allocation, not structure |
| Claude Code | `game/rw_gcn_core.c` | Active; reserved |
| Codex | `game/skyfs_adx.c` (`0x80013038`–`0x80014154`) | Complete; `pr-skyfs-adx` |
| Codex | `game/Peripheral.cpp` (`0x80014154`–`0x80015AC0`) | Complete; `pr-peripheral` (stacked on `pr-skyfs-adx`) |
| Codex | `game/main.cpp` (`0x80015AC0`–`0x80016514`) | Complete; `pr-game-main-cpp` |
| Codex agents | `game/Task.cpp` (`0x80016514`–`0x800189A4`) | Complete; `pr-game-task-cpp` |
| Codex | `game/Memory.cpp` (`0x800189A4`–`0x80018C0C`) | Complete native emission; `decomp/memory-native-20261013` |
| Codex | `game/action.cpp` (begins `0x80018C0C`) | Complete; `pr-game-action-cpp` |
| Ares | `main/game/ares_800421b4.cpp` | Active; `ares/tu-main-game-ares_800421b4` |
| Ares | `actionstage`, `debug`, `e_pawn`, `e_spboss`, `eff_firedunk`, `newcamera`, `particlecore` onboarding workspaces | Active; reserved |
| Claude | Stage TU (exact file pending handoff) | Active; all stage TUs temporarily reserved to avoid overlap |
| Codex rapid lane 2 | `game/dAnim.cpp` (`0x800A7AE0`–`0x800A80E0`) | Active; `pr-game-danim-cpp` |
| Codex rapid lane 3 | `game/Endian.cpp` (`0x8004BECC`–`0x8004C160`) | Complete; `pr-game-endian-cpp` |
| Codex rapid lane 1 | RenderWare skeleton (`0x80011C20`–`0x8001234C`) | Complete; `pr-game-skeleton-cpp` |
| Codex rapid lane 3 | `game/GetSpParam.cpp` (`0x80130BC0`–`0x80130DF0`) | Complete; `pr-game-get-sp-param-cpp` |
| Codex rapid lane 1 | `game/hAnim.cpp` (`0x800BCE78`–`0x800BD1E8`) | Complete; `pr-game-hanim-cpp` |
| Codex rapid lane 3 | `game/moviePlay.cpp` (`0x801390A4`–`0x801391D0`) | Complete; `pr-game-movie-play-cpp` |
| Codex root lane | `game/SpAdvStgFailed.cpp` (`0x8013B76C`–`0x8013BC78`) | Complete; `pr-game-sp-adv-stg-failed-cpp` |
| Codex rapid lane 1 | `game/perf_ps.cpp` (provisional `0x8001EDE0`–`0x8001EECC`) | Active; branch pending |
| Codex | `rel/o_invoke_colli.cpp` (`TObjSetInvokeColli`, nine stage overlays) | Complete; `pr-stage-common-o-invoke-colli-cpp` |
| Claude-02 2026-12-17 | movieD CRI CFT/GC `.text 0x5CC3C`–`0x604FC` (`movieD/cri/cft.c`, `movieD/cri/cft_coladj.c`) | In progress (NonMatching): both units split and reconstructed in part; two paired-single kernels (`fn_17_5E158`, `fn_17_5E728`) stay unreconstructed because they need inline assembly |

The unified `advertiseD` reconstruction is complete on `pr-advertised`; do not
open the superseded per-function or per-file advertise branches.

## Completed on `pr-advertised`

| Scope | Verification |
|---|---|
| Complete `advertiseD` overlay | 434/434 source functions; all 21 source objects `Matching`; exact REL and DOL hashes |
| Linked sections and relocations | Exact retail section sizes and byte-identical `.text`, `.rodata`, and `.data` layout |
| `adv_title.cpp` | 30/30 functions; exact source order, code, owned data, and linked ranges |
| `adv_player.cpp` | 21/21 functions; exact code, data, symbol order, and relocation targets |
| `adv_story.cpp`, `adv_story_tail.cpp` | 33/33 functions; exact object split, code, data, and symbol addresses |
| `adv_challenge.cpp` | 78/78 functions and exact owned sections |
| Remaining code and data objects | All functions and owned sections report 100% |

`pr-skyfs-adx` supersedes `pr-module-loader` and the artificial
`state_set.cpp`, `dvd_status.cpp`, `module_loader.cpp`, `state_accessor.cpp`,
and `dlfs.c` splits.  The PS2 beta DWARF proves those ranges are one original
`skyfs_adx.c` translation unit.

`pr-peripheral` uses the PS2 beta DWARF to restore the original
`Peripheral.cpp` boundary and evidence-backed controller/demo names. It is
temporarily based on `pr-skyfs-adx` because the preceding TU owns the
`lbl_8042C0DC` small-data symbol required by the retail link.

`pr-game-main-cpp` reconstructs all three functions and every owned section.
The PS2 beta DWARF positively identifies the original source as C++, and the
following `Task.cpp` method order fixes the end of `main.cpp` at
`TMainTask::Reset` (`0x80016514`). The complete object and all 18 linked
artifacts are exact.

The complete `Task.cpp` end is fixed at `0x800189A4`: PS2 beta DWARF places
`THeapCtrl::Free` and every following heap method in `Memory.cpp`. All 34
`Task.cpp` functions and every owned section are byte-perfect.
The source retains the C++ classes, virtual tables, global constructor, and
exception metadata identified by the PS2 beta DWARF and independently
correlated against the GameCube object.

The complete `action.cpp` reconstruction matches all 61 functions across its
five retail split objects. `ACTION::Loop` keeps the original 4,964-byte size and
uses a function-scope iterator aggregate with `opt_lifetimes off`; indexed task
loops preserve CodeWarrior's target `r29` cursor and `r30` counter/score
coloring without assembly or post-link code patches. The post-compile helper
restores the retail split symbols, redirects compiler-generated switch-table
references to the existing retail data slice, and removes CodeWarrior's
duplicate weak `BitFlag` destructor atom. It does not alter the instruction
bytes of any of the 61 retail functions. Four one-line continuation wrappers
compile the same source into the five original retail object fragments; this
preserves the original linker inputs while keeping one authoritative
`action.cpp` implementation.

## Coordination rules

- Use C++ for game-owned code unless positive evidence establishes C.
- A file is complete only when all code and owned data report 100% in objdiff.
- Do not add assembly implementations.
- Do not run overlapping work without reserving the exact scope in this file.

## Completed: native LSC family correction

The coordinated `game/cri/lsc_err.c`, `lsc.c`, `lsc_ini.c` and
`lsc_svr.c` correction covers all 26 functions at
`0x8021F410–0x80220544`, with inferred original source boundaries and
complete owned storage. All 44 meaningful symbols and 150 relocations match,
without synthetic padding, per-function pragmas or an instruction patcher.
All-source and source-linked G9SE8P release builds, 54 tests, both policies
and all eighteen artifact hashes pass. See
[the detailed audit](cri-lsc-native-audit.md). No subset of this boundary
correction is claimed separately.

## 2026-09-25 completed-branch consolidation

Codex root owns `integrate-cri-complete-20260925`, based on upstream main
`4243c6c`. It consolidates the nine already-completed CRI changes behind
PRs #515–#523 into fourteen complete units. The older error-reporter partial
is superseded by LSC's `lsc_err.c`; the stacked LSC ancestors are included
once. Partial raster, GCCI, MFCI and RenderWare worktrees remain untouched.
The integration also propagates the recovered adapter callback type through
AXRNA and corrects ten private SVM constant bindings after a reference audit.
See [the integration proof](cri-integration-20260925.md) for exact scope,
duplicate handling, all-target verification and limits. This entry supersedes
older completed-unit publication statuses above; it does not claim an upstream
merge until the remote accepts it.

`decomp/antenna-native-20261013` reconstructs the Stage13 antenna class and
emits all twelve functions in native target order. It removes factory-word
patching and code reordering, retaining only guarded data/symbol normalization.
The full configured code and data extents remain covered, including explicitly
uncertain residual zero storage; see [evidence](antenna-unit-evidence.md).
`decomp/blinklight-native-20261013` restores the Stage13 blink-light class and
its native particle/clump methods. All thirteen functions emit in target order
without instruction patches. Full configured code/data ranges remain covered;
uncertain zero tails are retained as opaque residual storage. The remaining
normalizer is limited to guarded data/symbol operations. See
[blink-light evidence](blinklight-unit-evidence.md).
