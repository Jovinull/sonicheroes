# Source-language migration audit

This file records decisions and validation results for the C/C++ migration.
It contains only the minimum symbolic facts needed for review. It must not
contain proprietary executables, extracted code or complete symbol dumps.

The GameCube build `G9SE8P` is authoritative. PS2 metadata is used only as a
cross-platform classification lead and every completed batch must preserve the
GameCube artifacts.

## Baseline

The initial configured-command audit found 134 game-owned sources:

- 115 compiled as C++ through `.c` plus `-lang=c++`;
- 19 compiled as C;
- 9 of those C sources were initially pending stronger language evidence;
- no approved `-inline deferred` source.

Those nine initial decisions are now closed: `game/main.c` has positive C
source evidence and the other eight are explicitly recorded as reviewed C ABI
boundaries whose historical file language remains unresolved. The current
policy therefore has no `pending_c_evidence` entry.

The coordinated `advertiseD` reconstruction has now replaced all 30 of its
legacy C++/`.c` fragments. AutoSaveD is no longer protected: PR #116 was
abandoned and its scope was taken over (see "AutoSaveD ADV units taken over
from PR #116" below). Three legacy C++/`.c` fragments remain in its queue and
no protected C-mode fragment is left.

### Integrated-link invariant

A 100% object diff is necessary but not sufficient for integration. Object
comparison can correlate relocations by target address while two reconstructed
objects still spell the same external ELF symbol differently. A completed
batch must therefore run `ninja progress`, which links the DOL and every REL
and verifies all 18 hashes through `build/G9SE8P/ok`; `all_source` or a green
per-function diff alone is not the completion gate.

Post-compile rename targets for externally visible symbols must use the current
canonical name in `config/G9SE8P/symbols.txt`. The combined C++ batch exposed
stale address-label aliases for the `TObject` constructor, destructor and
delete routine, RenderWare callbacks, `RsGlobal`, pathname helpers and endian
converter. Replacing those aliases changed only source or ELF symbol names,
not instructions; every matching source object remained complete in objdiff.

## Completed batches

### Octree collision queries

`game/octreeColli.cpp` reconstructs all nine surviving bodies in the inferred
GameCube range `0x800546F4`–`0x800569BC`, replacing six address-named fragments
and adding neighbor traversal, axis-Y collision and line collision. The complete
unit is `Matching` and release builds link its native C++ object. The former
two sphere-query instruction postprocessors are no longer configured.

Local PS2 PAL metadata (`SLES_519.50`, CCC v2.2, commit
`c025ca94735d75cd366b29a10f924010ce43353d`, `stdump symbols --section .debug dwarf`)
identifies `octreeColli.cpp` as C++ and its `OCTREE` member interfaces, including
`GetNextNeighborNode`, `MakeIntersectionNodeListWithSmallSphere` and the
polygon-query methods. Independent GameCube correlation uses the shared
0x18C-byte class layout, child and neighbor traversal, packed polygon indices,
flag buffers and triangle-collision calls. Several PS2 helpers are inlined on
GameCube. The next GameCube routine accesses gameplay globals and allocates
objects rather than belonging to this query family; the whole-unit boundary
remains an inference. Only minimal symbolic facts are recorded.

The source uses shared octree types, native member calls and inline flag/index
methods. Flag clearing advances through an active block while clearing it and
skips 64 words only for an inactive block. The inherited fragment source had
advanced again after an active block; the old patchers' branch retargets had
corrected that behavior in object code. The C++ now expresses it directly.
The stationary sphere query inlines the recovered small-sphere list helper.
The recursive query retains a full-width neighbor index for node addressing
and narrows only the flag-helper argument. Neighbor traversal computes X/Z and
preserves the retail uninitialized Y store in its optional output. Successful
line/axis queries calculate movement from the updated endpoint, preserving the
retail reuse of copied coordinates.

Reverse source definitions with `-inline deferred` reproduce the correlated
PS2/GameCube function sequence and numeric-pool order. A control build of the
same final source with automatic inlining emits line collision first and
surface pruning last. Only the capsule subroutine and recursive small-sphere
routine compare at 100%; the other functions range from 99.841774% to
99.985756%. Exception sections compare at
60.000004%/62.222225% and the literal pool at 33.333336%. Deferred emission makes
all nine functions and all owned sections exact, without extra helper bodies,
assembly or postprocessing.

Independent ELF comparison verifies 8,904 text bytes, 104 exception bytes,
108 exception-index bytes, 16 child-mask bytes and 24 numeric-pool bytes;
all nine function offsets/sizes, all native global definitions and 103
normalized relocations match. Section types, sizes and alignment agree;
`.sdata2` has the usual DTK alloc-only versus Metrowerks alloc/write flag
difference. G9SE8P, the sole supported release target, passed the native
all-source/link/report build, all 18 artifact hashes, 55 automated tests and
both policy checkers. The final linker input was confirmed to select native
`octreeColli.o`. Runtime and physical-hardware validation were not performed.

### Octree and collision-list translation unit

`game/octree.cpp` replaces nine address-named fragments and reconstructs the
remaining center-position routine, covering all ten surviving functions at
`0x80053FB8`–`0x800546F4`. The GameCube whole-unit boundary is inferred from
the correlated function sequence, shared class layouts and constant pool.
Local PS2 PAL metadata (`SLES_519.50`, CCC v2.2, commit
`c025ca94735d75cd366b29a10f924010ce43353d`, `stdump symbols --section .debug dwarf`)
identifies `octree.cpp` as C++ and associates `OCTREE`, `ColliPolyLinearList`
and the mini-list routines with it. The 0x18C-byte OCTREE layout and the
constructor's header copies, flag-buffer allocation, tree traversal and list
operations independently correlate with GameCube. Only these symbolic facts
are recorded; no PS2 code or full metadata dump is included.

Shared layouts and C++ interfaces live in `include/game/octree.h`. Constructors
and destructors compile natively, with `Clear` inlined into the list destructor.
The center-position helper writes only X and Z, preserving Y; construction
retains the root-length mantissa truncation and allocation-failure early returns.
Existing fragment callers retain their ABI while using canonical C++ symbol
names. The former traversal fragment's conversion-bias postprocessor is no
longer configured: the whole unit naturally owns the shared numeric literals.
Its legacy tool and regression tests remain available.

Reverse definition order with `-inline deferred` reproduces retail function,
exception and literal emission. With ordinary automatic inlining, the center,
traversal and constructor compare at 99.84375%, 99.91071% and 99.87069%; exception
sections compare at 33.333336%/31.111113% and the literal pool at 70.83333%.
Deferred emission makes all ten functions and all owned sections exact, without
extra compiler helpers, assembly or postprocessing. Independent ELF comparison
verifies 1,852 text bytes, 72 exception bytes, 108 exception-index bytes,
24 literal bytes, all function offsets/sizes and 37 normalized relocations.
Section types, sizes and alignment agree; `.sdata2` has the usual DTK alloc-only
versus Metrowerks alloc/write flag difference.

The sole supported release target, G9SE8P, passed the full all-source, link and
report build with the native octree object linked. All 18 artifact hashes,
55 automated tests and both policy checkers passed. No runtime or physical
hardware validation was performed.

### Light translation unit

`game/light.cpp` reconstructs the 26 surviving functions at GameCube
`0x80052184`–`0x80053FB8`, including both `RP_Light` constructors, allocation,
world attachment, light properties, regular-table selection, loading and cleanup.
The inferred unit owns 7,732 retail text bytes, 232 exception-table bytes,
276 exception-index bytes, 144 data bytes, eight small-data bytes and 16
small-constant bytes. The adjoining constructor-registration and octree routines
are outside this boundary.

PS2 PAL `SLES_519.50` DWARF metadata identifies `light.cpp` as C++ and supplies
`CLIGHT`, `RP_Light`, `RP_LightInfo`, and `REGLIGHT_STRUCT` names and layouts.
Only symbolic metadata was consulted from that executable. GameCube instructions
corroborate the 0x40-byte light allocation, manager field offsets, 0x30-byte
special-light records, 0x34-byte regular records, methods and file format string.
`CLIGHT::SetRadius` and `CLIGHT::SetPosition` names are inferred from their
GameCube behavior and corresponding `RP_Light` methods, rather than asserted
as surviving PS2 manager symbols. SDK structures here are explicitly partial,
pointer-only views; they are never allocated using those partial sizes.

The loader retains defaults outside the available first 16 entries, copies at
most 832 bytes, and preserves the executable's ignored file-read return value.
Regular-light creation checks allocation of the wrapper rather than its SDK
light; second-wrapper allocation failure destroys the first. Restore-all passes
cached worlds directly, while individual restore requires a non-null cached
world. Cleanup does not invent pointer resets absent from the executable.

Deferred inlining with reverse definition order emits exactly the 26 retail
function symbols in retail order, without extra out-of-line helper functions.
Automatic emission kept definition order instead. This justifies the scoped
deferred policy entry; it does not establish matching instruction bytes.
Data pooling is disabled because retail addresses the individual globals.

The whole-unit source produces all 26 exact bodies. A local file-size state and
an explicit default-destination check reproduce the loader allocation while
preserving the later assignment pointer. The local aggregate is a source
reconstruction choice, not a recovered metadata declaration. Calculations,
access order and compiler settings remain unchanged. The register postprocessor
has been removed; see `light-register-evidence.md` for the raw-object audit.

All 26 export offsets and sizes, 263 native relocations, 232 exception-table
bytes, 276 exception-index bytes, eight small-data bytes and 16 small-constant
bytes agree. All 141 authored data bytes agree; retail includes three natural
trailing alignment bytes. The compiler's conventional writable `.sdata2` flag
is unchanged. No object bytes require postprocessing.

Recovered function-scope pointer locals reproduce color and position copies.
Angle updates preserve input arguments across rotation calls. Null destinations
select the manager table in the inlined load/assign paths.

The native G9SE8P main DOL and all seventeen RELs build with all eighteen
retail hashes passing. All-source compilation, progress/report generation,
196 automated tests, both policy checks and formatting pass. No runtime or
physical-hardware validation was performed.

### GameCube ARAM pool translation unit

`game/aram_pool.cpp` reconstructs the seven-function GameCube range
`0x800D0624`–`0x800D0B08`: two synchronous transfers, their completion callback,
release, allocation, cleanup and initialization. The three contiguous small
BSS objects are the reserved base, list head, and volatile completion flag.
This is an inferred whole-unit boundary from the shared allocation lifecycle,
callback and data family: it follows `link.cpp` and ends before unrelated
scalar interpolation routines. Exception entries corroborate the individual
ranges, not an original source-file boundary. The four trailing small-BSS bytes
are linker alignment.

The source follows the project's C++ default. Native allocation/deletion
paths exhibit the inlined constructor/destructor pattern reproduced by the
local class. `aram_pool.cpp` and `AramAllocation` are descriptive names;
original file/class names are unknown, and no PS2 metadata is asserted for
these GameCube-specific ARAM operations. Exported functions retain their
address names. Existing SDK headers supply AR/ARQ interfaces; the OS declarations
are included with C linkage. No shared-header change is needed.

The class stores next/previous links, address and size. The head is a zero-size
sentinel whose previous pointer initially points to itself. Removing a final
node updates that pointer; cleanup follows it exactly as in the executable.
Allocation rounds stored
sizes to 32 bytes, while the final capacity check uses the original requested
size, matching the executable. Cleanup releases nodes and calls ARFree without
resetting the stored base. Transfer code preserves the retail cache operations
and volatile callback wait. Ordinary automatic inlining produces the complete
object without extra helper bodies, deferred emission or postprocessing.

Independent ELF comparison verifies all four allocated sections, including
bytes, sizes, types, flags and alignment: 1,252 text bytes, 48 exception-table
bytes, 72 exception-index bytes and 12 small-BSS bytes. All seven function
symbols and 50 normalized relocations match. The sole supported release target,
G9SE8P, passed full native all-source/link/report builds, all 18 artifact hashes,
55 automated tests and both policy checkers. Runtime and physical-hardware
behavior have not been tested.

### Invincibility-effect translation unit

`game/eff_muteki.cpp` reconstructs all twelve surviving functions at GameCube
`0x800CF5E4`–`0x800D03A0`. Local PS2 PAL metadata (`SLES_519.50`, CCC v2.2,
commit `c025ca94735d75cd366b29a10f924010ce43353d`, `stdump symbols --section
.debug dwarf`) identifies `effect/eff_muteki.cpp` as `C_PLUS_PLUS` and
corroborates `EffMuteki`, `EffMutekiManager`, `TObjPlayerMuteki`, their layouts,
methods, and the static ribbon factory `Create`. The following list operations
belong to the separately reconstructed `link.cpp`.

Deferred emission permits the factory, manager updates, and destruction paths
to inline later definitions before emitting the retail function order. With
automatic emission, the factory compared at 83.80198% and manager update at
99.00944%; deferred emission makes both exact after canonical symbol naming.
The position-copy helper uses scalar float loads, and the drawing loop uses
the metadata-corroborated float UV pointer and indexed position array. The
existing single-flag dispatch retains the retail conditional/unconditional
branch pair. No new object or instruction postprocessor is used.

All owned bytes match: 3,516 text, 176 exception table, 132 exception index,
272 data, 15 small data, 8 small BSS, and 76 constants. All 180 normalized
relocations match. The link map marks seven unused out-of-line helpers (796
text bytes and their exception metadata) as discarded; an additional 40-byte
inline TObject delete duplicate resolves to the existing Task definition.
These are ordinary compiler emissions, not dummy functions. The constant
section's final four bytes and small-data final byte are linker alignment.
The compiler's writable constant-section flag differs from the reference;
bytes, placement and final artifacts match.

Native vtables and allocation calls now use canonical names for five TObject
virtual methods and THeapCtrl allocation/free. Existing callers and four
existing metadata rename maps use the same names. The symbol updates are
mechanical; touched source files retain repository formatting. Updating the
legacy `autosaveD/task_runtime.c` caller also migrates it to `.cpp`, retaining
its existing reviewed C++ classification and removing only the redundant
language flag. This is not a new claim of historical source-file identity.
Its complete text remains 100% in objdiff. The protected AutoSaveD paths are
unchanged.

The sole supported release target, G9SE8P, passed the full native all-source,
link and report builds, all 18 artifact hashes, 55 automated tests, and both
policy checkers. The first packaging passes exposed stale allocator names in
two shared spring includes; both were updated and all consumers rebuilt.
Runtime and physical-hardware behavior have not been tested.

### CLASS_LINK translation unit

`game/link.cpp` reconstructs the complete six-method unit at GameCube
`0x800D03A0`–`0x800D0624`. Local PS2 PAL metadata (`SLES_519.50`, CCC v2.2,
commit `c025ca94735d75cd366b29a10f924010ce43353d`, `stdump symbols --section
.debug dwarf`) identifies `link.cpp` as `C_PLUS_PLUS`, the `CLASS_LINK` and
`CLASS_LINK_MANAGER` layouts, their constructors/destructors and both link
operations. `link.h` metadata corroborates the pointer accessors. The six
methods occur in the same order in the GameCube build. They form a separate
unit from the preceding invincibility effect and following ARAM operations.

Ordinary automatic inlining reproduces the unlink operation inside both
destructors. Its two function-scope temporary pointers and inline accessors
reproduce the native register allocation. No deferred override, assembly or
object postprocessor is required. The head's previous pointer stores the tail;
the list is otherwise terminated by a null next pointer. Destruction unlinks
members without destroying their payloads, and leaves `pData` untouched.

Independent ELF comparison verifies all three allocated sections, including
section types/flags/alignment: 644 text bytes, 16 exception-table bytes and
24 exception-index bytes. All six function symbols and all six normalized
relocations match. The sole supported release target, G9SE8P, passed the full
`all_source`, `progress` and report builds, all 18 artifact hashes, 55 tests,
and both policy checkers. Runtime/hardware behavior has not been tested.

### EffWink translation unit

`game/eff_wink.cpp` reconstructs all ten surviving methods at GameCube
`0x800CF070`–`0x800CF5E4`. Local PS2 PAL metadata (`SLES_519.50`, CCC v2.2,
commit `c025ca94735d75cd366b29a10f924010ce43353d`, `stdump symbols --section
.debug dwarf`) identifies `effect/eff_wink.cpp` as `C_PLUS_PLUS`, the `EffWink`
class, its 0x28-byte member layout and the corresponding ten method names.
The GameCube methods follow the same API sequence. The following empty
function is referenced by another class's vtable, so it is excluded.

The unit uses deferred emission: constructor, destructor, update, setters,
getter and synchronization definitions emit in reverse order. This also lets
`Exec` inline the later `SetMode` definition. With automatic inlining, `Exec`
compares at 97.85577%, exception metadata at 87.5%/30%, and constants at
57.692307%; deferred emission makes every method and all owned sections exact.
The header's two simple mode getters inline naturally. No instruction or
object postprocessor is used for this unit.

Independent ELF comparison verifies 1,396 text bytes, 48 exception-table
bytes, 72 exception-index bytes, 28 constant bytes and all 41 normalized
relocations. The compiler marks `.sdata2` writable while the split reference
marks it read-only; section bytes and eight-byte alignment are identical.
The four bytes after the final float are linker alignment, excluded from the
owned range rather than represented by a dummy object. Existing AdvertiseD
references use the recovered method symbols without changing their ABI.

Validation passed for the sole supported release target, G9SE8P: full
`all_source`, `progress` and report builds, all 18 artifact hashes, 55 automated
tests and both policy checkers. Compilation and matching do not establish
runtime or physical-hardware validation.

### CRI RNARES translation unit

`game/cri/rnares.c` retains a reviewed vendor C ABI boundary and compiles with
`-lang=c++`. The original source language remains unproved. No RNARES counterpart
was found in the inspected PS2 PAL symbol table; the GameCube-specific ARAM API
and the GameCube object provide the evidence for this reconstruction.

Five independent scalar globals followed by 32 twelve-byte resource handles
reproduce CodeWarrior's native pooled BSS accesses. C mode emits these objects
in first-reference order, placing the handle array first. C++ mode preserves
declaration order, matching the reference count, external-allocation flag,
handle count, ARAM size, ARAM address, and handle array at offsets 0, 4, 8, 12,
16, and 20. These names describe observed accesses; they are not recovered
historical names. A prefix structure suppresses native pooling and fails to
reproduce the shared base addressing.

The supported full boundary is `.text` `0x80224CD0`–`0x80225100`, encompassing
six functions. The size getter, address getter, and handle destroy routine
precede create, finish, and initialize. AXRNA calls even the tiny accessors out
of line; RNARES finish instead inlines the same null-check-and-clear destroy
operation. The contiguous API family follows AXRNA's error-callback adapter.
Together these observations support moving the three accessors from the prior
AXRNA carve into RNARES. This is a strong GameCube-supported inference, not a
source-file marker or direct debug-metadata proof.

All six functions, 1,072 bytes of text, 79 bytes of read-only data, and 404
bytes of BSS match. The BSS pool anchor and first scalar have the same address;
all 18 relocations have identical offsets, types, and resolved destinations.
The one read-only byte and four BSS bytes before the following raster unit are
linker alignment, excluded from the owned ranges rather than emitted as dummy
objects. No additional helper, padding object, assembly, or instruction
postprocessor is used. The initialization loop's signed index, unsigned
`0x2000U` byte stride, and pointer increment in the loop update reproduce its
native induction variables and register allocation.

Validation passed for the sole configured release target, `G9SE8P`:
`ninja all_source progress build/G9SE8P/report.json`, all 54 policy/postprocessor
unit tests, both policy checkers, and all 18 artifact hashes. The link uses the
reconstructed RNARES object. Independent ELF comparison also verifies every
allocated section's type, flags, alignment, size and bytes, all 14 sized
function/data symbols, and all 18 resolved relocations. The adjacent raster
target object remains byte-identical. These checks do not establish runtime
or hardware validation.

### AdvertiseD overlay

PR #125 replaces the legacy AdvertiseD fragments with 21 C++ source objects
covering the complete overlay. Its retained `prolog.c` stays in the reviewed C
ABI-boundary category.

Language and boundary evidence:

- the correlated PS2 prototype retains the AdvertiseD class, method and source
  names used to reconstruct the logical C++ units;
- GameCube constructors, destructors, vtables and exception metadata
  independently establish C++ for the class-owned code;
- the GameCube REL remains the authority for every boundary, instruction,
  relocation and owned data range.

Validation:

- all 434 reconstructed source functions and all 21 source objects match;
- the linked AdvertiseD REL is byte-identical to retail;
- `adv_2p.cpp` and `adv_draw.cpp` retain their reviewed
  `-inline deferred,noauto` modes because natural emission does not reproduce
  the target order and data layout;
- all 30 obsolete AdvertiseD paths and the completed protected
  `anim_handle.c` entry were removed from the language-policy debt lists.

### Spring translation unit

`rel/o_spring.cpp` reconstructs the complete shared retail translation unit.
The implementation includes are organizational only; the build has one source
command, one compiler object and one contiguous split in each of the thirteen
stage modules that share this revision. Stage40D contains a different revision
and remains outside this claim.

Language evidence:

- the corresponding PS2 symbol metadata retains an `o_spring.cpp` source
  marker;
- the same metadata identifies the `TObjSpring` constructor, destructor,
  methods and vtable as C++ symbols;
- the GameCube constructor, destructor, methods, two-base vtable layout and
  adjustor thunk independently establish the same C++ object family;
- the contiguous GameCube range fixes the complete unit at `.text`
  `0x88C`–`0x18A4`, including all thirteen functions.

Validation:

- `.text`, `.ctors`, `.rodata` and `.data` all match byte-for-byte, including
  every relocation;
- `-inline auto` emits the transform helper before `springExec`, while
  `-inline deferred,auto` emits the retail `springExec`-then-helper order. The
  PS2 `o_spring.cpp` marker, class relationships and contiguous GameCube object
  establish that these routines belong to one natural source family rather
  than unrelated fragments, and deferred mode reproduces the complete retail
  function and section order;
- ordinary multiple-inheritance C++ emits the retail eight-byte secondary-base
  adjustor. The post-compile normalizer removes only the compiler-only
  standalone forwarding method and duplicate class vtable, then retargets and
  names that generated adjustor; it does not add or replace instructions;
- the unreferenced transform helper is explicitly retained by each affected
  module's linker configuration;
- the complete build relinked all thirteen affected stage modules;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- the language-policy check passes with `rel/o_spring.cpp` recorded as an
  approved deferred source.

### Stage11 key object

`rel/e_s11_key_stage11.cpp` reconstructs `TObjS11Key`, the Stage 11 goal key.

Language evidence:

- the corresponding PS2 symbol metadata names `TObjS11Key` and its C++ method
  family (`SearchCage`, `Disappear`, `CheckTouchedByLeader`, `TDisp`, `Disp`,
  `Exec`, `GetWaitAngY`, `GetWaitPosY`, `SetPosition`, destructor, `TObject*`
  constructor) plus the `initObj`/`endObj`/`startObj` lifecycle functions, in
  the same order as the GameCube text;
- the GameCube two-base vtable, constructor and destructor independently
  establish the same C++ object family.

Validation:

- `Exec` inlines `SetPosition`, `GetWaitPosY`, `GetWaitAngY` and
  `CheckTouchedByLeader`, all of which retail emits after it, and
  `startObjS11Key` inlines the constructor emitted before it. Under
  `-inline auto` MWCC neither inlines a body defined after its caller nor emits
  functions out of definition order, so no source order reproduces both the
  retail inlining and the PS2/GameCube method order. `-inline deferred,auto`
  inlines across the whole unit and emits in reverse definition order; with the
  methods defined from the lifecycle functions back to `SearchCage` it
  reproduces every function, relocation and owned section;
- the inlined, otherwise unreferenced method bodies are retained by the
  module's linker configuration;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts.

### Stage11 mask object

`rel/e_mask_stage11.cpp` reconstructs `TObjMask`. The PS2 symbol metadata names
the class and its C++ method family (`DestroyClump`, `CloneClump`,
`SetParameter`, `Exec`, `SetPosition`, destructor, `TObject*` constructor,
`EditOnChange`, `initObj`/`endObj`/`startObj`), and the GameCube two-base
vtable and adjustor thunk establish the same C++ class. `Exec` inlines
`SetPosition` and `CloneClump` inlines `GetHierarchy`, both emitted after their
callers, and the compiler-generated vtable must sit between the named data and
the string literals; `-inline deferred,auto` with reverse definition order
reproduces every function, relocation and owned section, and all 18 hashes.
`rel/o_s12_celestial_sphere.cpp` (`TObjS12Celestial`, PS2 method family
`DestroyClump`, `CloneClump(int)`, `SetPosition`, `SetParameter`, `Disp`,
`Exec`, destructor, constructor) needs the same mode for the same vtable
placement, and matches the same way. So does
`rel/e_capture_collision_stage11.cpp` (`TObjCaptureCollision`, PS2 family
`KillMyself`, `TDisp`, `Exec`, `SetParameter`, `ResetVariable`, destructor,
constructor, `CreateInstance`, `EditOnChange`).

### Chao constructor

`rel/chao_ctor.cpp` reconstructs `TObjChao::TObjChao` with the three helpers the
thirteen stage modules keep after it. The PS2 symbols order the family as the
constructor followed by the local `SetHierarchyForSkinAtomic`,
`GetHierarchy` and `GetChildFrameHierarchy`, then `EditOnChange`, and the
GameCube modules have the same four functions in the same order. The
constructor inlines `GetHierarchy` (and `SearchCage`/`SetPosition`, kept as
inline definitions in `rel/chao_methods.inc`) although `GetHierarchy` is
emitted after it, which only deferred inlining does; `-inline deferred,auto`
with the helpers defined first reproduces all four functions, relocations and
owned sections in the 13 modules (exato EXACT), and all 18 hashes. The
helpers are named `chao*` rather than file-static so the otherwise
unreferenced `GetHierarchy` copy can be kept with `force_active` in every
module (a static symbol cannot be force-activated by name).

### Pawn strategy

`rel/pawn_strategy.cpp` reconstructs `TEnemyPawn_Strategy` apart from its 27
`StrategyMode_*` members (`rel/pawn_strategy_modes.cpp`). The PS2 symbols name
the class, a `TEnemyStrategy<TObjEnemyPawn>`, and order its members as the
strategy modes, `SetUpFirst`, `IsReqChangeMode`, `ExecStrategyMode`, the
destructor and the constructor, with `FuncTbl` as its data; the eleven pawn
modules keep the same order on GameCube, followed by the template base's
destructor and the startup copy of `FuncTbl`. The unit owns the member pointer
constants, `FuncTbl`, the strategy's vtable (its key function is
`IsReqChangeMode`), the three jump tables of `SetUpFirst` and
`IsReqChangeMode`, and the base's vtable. Retail has the vtable before the jump
tables; without deferred inlining the compiler emits it after them, while with
`-inline deferred` it comes first and the functions are emitted in reverse
definition order, so the source defines them last to first. With
`#pragma pool_data off` the startup copy addresses each constant by its own
symbol as in the retail. All seven functions, their relocations and the owned
`.ctors` and `.data` match in all eleven modules (exato EXACT), and all 18
hashes match.

### Searcher target

`rel/searcher_target.cpp` reconstructs three `TObjEnemySearcher` members the
PS2 symbols name and order: `GetMachineGunAttackAngle`, `GetTargetAngle` and
`GetTargetVec`, the same order in the eight searcher modules on GameCube.
`GetTargetAngle` contains `GetTargetVec`'s code inline (its return value copied
from the inline's temporary), while `GetTargetVec` comes after it, so the file
was built with deferred inlining; with `-inline deferred` the functions are
emitted in reverse definition order and the source defines them last to
first. `GetTargetVec` has no other caller and is kept by `force_active`. All
three functions match in all eight modules (exato EXACT), and all 18 hashes
match.

### Searcher wander modes

`rel/searcher_md_wander.cpp` reconstructs `TObjEnemySearcher::EnemyMD_WanderWithAttack`
and `EnemyMD_Wander`, named and ordered by the PS2 symbols, in the eight
searcher modules. `EnemyMD_WanderWithAttack` ends with `EnemyMD_Wander`'s code
inline although `EnemyMD_Wander` comes after it, as in `rel/searcher_target.cpp`,
so the unit uses `-inline deferred` and defines the functions last to first.
Both match in all eight modules (exato EXACT), and all 18 hashes match.

### Searcher walk modes

`rel/searcher_md_walk.cpp` reconstructs `TObjEnemySearcher::EnemyMD_Turn`,
`EnemyMD_WalkWithAttack`, `EnemyMD_Walk`, `EnemyMD_Wait` and `EnemyMD_Idle`,
named and ordered by the PS2 symbols, in the eight searcher modules.
`EnemyMD_Walk` copies structures and inlines three earlier members; without
deferred inlining the compiler emits such a function after the ones defined
after it, while the retail keeps the PS2 order, as `-inline deferred` does with
the functions defined last to first. All five match in all eight modules
(exato EXACT), and all 18 hashes match.

### Searcher machine gun gadget modes

`rel/gadget_mgun_fire.cpp` reconstructs `TEnemyGadgetMGun::Fire`, `SetUpFire`,
`StandBy` and `NoAction`, named and ordered by the PS2 symbols, in the eight
searcher modules. `Fire` and `StandBy` copy structures and `StandBy` uses the
`nVariable::Limit` template; without deferred inlining the compiler emits such
functions after the ones defined after them, while the retail keeps the PS2
order, as `-inline deferred` does with the functions defined last to first.
All four match in all eight modules (exato EXACT), and all 18 hashes match.

### Searcher shot gadget modes

`rel/gadget_shot_fire.cpp` reconstructs `TEnemyGadgetShot::Fire`, `StandBy`
and `NoAction`, named and ordered by the PS2 symbols, in the eight searcher
modules. Like `rel/gadget_mgun_fire.cpp`, `Fire` and `StandBy` copy structures
(and `StandBy` uses `nVariable::Limit`), so only `-inline deferred`, with the
functions defined last to first, keeps the retail order. All three match in
all eight modules (exato EXACT), and all 18 hashes match.

### Tri-spring and switch fragments

Migrated 13 `rel/tri_spring_*`, `rel/switch_*` and
`rel/push_pull_switch_register.cpp` paths.

Language evidence:

- the corresponding PS2 metadata retains `o_3spring.cpp` and `o_switch.cpp`
  source markers;
- it identifies `TObj3Spring`, `TObjTriSpring`, `TObjSwitch` and
  `TObjSwitchPushPull` constructors, destructors, methods and vtables;
- the GameCube fragments implement those object/vtable families and were
  already compiled with `-lang=c++`.

Validation:

- all 13 configured commands remained C++ with the object-level language
  overrides removed;
- the complete build relinked the affected stage modules;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### Dashpanel and set-collision fragments

Migrated five `rel/dashpanel_*` and `rel/set_collision_*` paths.

Language evidence:

- the corresponding PS2 metadata retains `o_dashpanel.cpp` and
  `o_set_collision.cpp` source markers;
- it identifies `TObjDashpanel` and `TObjSetCollision` constructors,
  destructors, methods and vtables;
- the GameCube fragments implement those object/vtable families and were
  already compiled with `-lang=c++`.

Validation:

- all five configured commands remained C++ with the object-level language
  overrides removed;
- the complete build relinked the affected stage modules;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### Object registration fragments

Migrated 14 `rel/*_register` paths for propeller, light/invoke collision,
cannon, ironball, jump panel, checkpoint, container, weight, lens-flare and
goal-ring families.

Language evidence:

- the local PS2 metadata retains the corresponding C++ unit markers,
  including `o_propeller.cpp`, `o_light_colli.cpp`, `o_invoke_colli.cpp`,
  `o_weight.cpp`, `o_weight_ext.cpp`, `ef_lensflare.cpp` and
  `o_goalring.cpp`;
- the same metadata identifies the associated `TObj*` class, constructor,
  method, class-record and vtable families;
- the GameCube fragments register those same object families, contain C++
  linkage declarations and were already compiled with `-lang=c++`.

Validation:

- all 14 configured commands remained C++ with the object-level language
  overrides removed;
- the complete build relinked every affected stage module;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### Object asset fragments

Migrated 13 `rel/*_assets` paths for pawn, item box, pole, case, roll door,
signal, dash ring, reel, laser fence, big rings, cage, target and fan
families.

Language evidence:

- local PS2 metadata retains the corresponding C++ unit markers
  (`e_pawn.cpp` and the relevant `o_*.cpp` units);
- it also identifies the associated constructors, methods, class records and
  vtables, including `TObjEnemyPawn`, `TObjItembox`, `TObjDashring`,
  `TObjLaserfence`, `TObjBigrings` and the remaining object families;
- the GameCube fragments provide data/factory portions of those same families
  and were already compiled with `-lang=c++`.

Validation:

- all 13 configured commands remained C++ without per-object language
  overrides;
- the complete build relinked every affected stage module;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### System and sample fragments

Migrated the 12 object/registration fragments for system objects 1-4 and
sample objects 1-2.

Language evidence:

- local PS2 metadata retains `o_system1.cpp` through `o_system4.cpp`,
  `o_sample.cpp` and `o_sample2.cpp` unit markers;
- it identifies the matching `TObjSystem1` through `TObjSystem4`,
  `TObjSample` and `TObjSample2` class-record/vtable families;
- the GameCube fragments split those same six units into object and
  registration portions, all already compiled with `-lang=c++`.

Validation:

- all 12 configured commands remained C++ without per-object language
  overrides;
- the complete build relinked every affected stage module;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### Shared object-family fragments

Migrated ten small `rel/obj_*` and `rel/scroll_ring_*` fragments.

Language evidence:

- these are artificial GameCube split fragments located inside already
  identified C++ object-family runs, not standalone C translation units;
- their neighboring runs correspond to local PS2 C++ markers such as
  `o_sample.cpp`, `o_switch.cpp`, `o_set_collision.cpp`, `o_ironball.cpp`,
  `o_dashpanel.cpp` and `o_ring.cpp`;
- the PS2 metadata also retains the matching `TObject` and `TObjScrollRing`
  class/vtable families;
- the GameCube fragments require C++ linkage or language features (including
  inheritance and a virtual call) and were already compiled with `-lang=c++`.

Validation:

- all ten configured commands remained C++ without per-object language
  overrides;
- the complete build relinked every affected stage module;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### RenderWare platform callback fragments

Migrated `game/object_dispatch.cpp`, `game/path.cpp`, `game/time.cpp` and
`game/task_create.cpp`. These remain separate reconstruction fragments because
the GameCube evidence establishes each function range but not the original
translation-unit boundaries.

Language evidence:

- their implementations correlate with the RenderWare platform callbacks
  `psPathnameDestroy`, `psPathnameCreate`, `psTimer` and
  `psCameraShowRaster`;
- the corresponding PS2 callbacks retain C linkage in the same platform-code
  run as the private C++-mangled `TimerHandler__Fi`, establishing C++ compiler
  mode with a C ABI for that counterpart;
- the GameCube fragments now express that distinction with `.cpp` paths and
  explicit `extern "C"` boundaries rather than treating an unmangled symbol as
  proof of C source.

Validation:

- controlled C and C++ compiles produced identical `.text` for three fragments;
- the pathname-create fragment required only the explicit `void *` conversion
  that C++ requires;
- the complete build relinked `main.dol` and all modules;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### Game endian-conversion translation unit

Reconstructed `game/Endian.cpp` (`.text` `0x8004BECC`–`0x8004C160`) as C++.

Language and boundary evidence:

- the PS2 debug symbols independently retain the neighboring
  `TEndianCnv::ConvAnyParameter`, `TEndianCnv::ps2uNtoHS` and
  `TEndianCnv::ps2uNtoHL` C++ conversion family;
- the five-function GameCube conversion run terminates in its own static
  initializer and corresponding `.ctors` word at `0x802398D0`; the preceding
  object's initializer ends immediately before `0x8004BECC`, establishing
  both ends of the object independently of instruction similarity.

Validation:

- all six functions, 660 bytes of `.text`, and the four-byte `.ctors` section
  match exactly in objdiff;
- the fresh build linked every configured artifact;
- `config/G9SE8P/build.sha1` verified all 18 artifacts;
- the language-policy check passed with the source compiled in C++ mode.

### GameCube platform heap

Migrated `game/heap.cpp` while preserving explicit C linkage for the public
memory boundary and C++ linkage for its private helpers.

Language evidence:

- the GameCube unit provides the same memory-function boundary represented on
  PS2 by `psGetMemoryFunctions`, `Free_BW` and `MAlloc_BW`;
- those PS2 public entries retain C linkage, while their neighboring private
  allocator helpers are C++-mangled;
- a controlled GameCube C++ compile preserved all function code;
- CodeWarrior C++ declaration-order `.sbss` emission reproduces the target
  variable order directly. The former C reconstruction declared the variables
  in reverse to compensate for C first-reference emission.

Validation:

- all eleven functions, exception records, relocations and 32 bytes of `.sbss`
  match the GameCube target;
- the complete build relinked `main.dol` and all modules;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts;
- progress totals remained unchanged.

### GameCube platform main

`game/main.c` remains a confirmed C source. This is a platform-specific
decision based on the matching target, not an inference from its unmangled
entry points.

Evidence and validation:

- the natural C reconstruction matches all seven functions, exception records,
  relocations and the unit-owned 16-byte `.bss`;
- a direct C++ compile makes `main` eight bytes larger;
- C++ with the public C ABI and equivalent typed structures restores the exact
  size but changes six instructions through register allocation;
- the PS2 platform startup run is C++-compiled, demonstrating why its language
  cannot be copied blindly to a platform-specific GameCube unit;
- the reviewed C form keeps all 18 configured artifact hashes exact without a
  deferred-inline override or register-forcing workaround.

### Game-owned main loop

Added `game/main/main.cpp`, corresponding to the original game-owned
`main.cpp` rather than the unrelated GameCube platform entry point above.
The extra directory prevents the two basenames from resolving to the same
build object.

Language evidence:

- local PS2 beta DWARF identifies the correlated unit as `main.cpp`;
- the same metadata identifies `MAIN::Init()` and signed
  `MAIN::Loop()` methods and the local `MOBJECT_RETURN` enum;
- the GameCube functions reproduce those method relationships and call the
  neighboring `TMainTask` class constructor.

Validation:

- all three functions, exception records, relocations, strings, jump table,
  small data and small BSS match the GameCube target;
- CodeWarrior's four writable-string definitions use staging names so their
  declaration order remains original without triggering a local-address-base
  optimization absent from the target; a post-compile symbol-only rename
  restores the retail labels;
- the complete build relinked the DOL and all modules;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts and the DOL
  retained SHA-1 `9214426b8a3fb1d6fe3dcff09bcc1a959e1e04a8`.

### RenderWare skeleton

Added `game/skeleton.cpp` for the complete GameCube RenderWare skeleton range,
including camera sizing, initialization and shutdown, pathname forwarding,
event dispatch, raster presentation and error reporting.

Language evidence:

- the corresponding PS2 symbols retain the same `RsInitialize`,
  `RsRwInitialize`, `RsRwTerminate`, `RsEventHandler`,
  `RsCameraShowRaster` and `RsErrorMessage` interface;
- that PS2 platform-code run uses C linkage for the public RenderWare
  callbacks alongside a private C++-mangled timer handler;
- the GameCube unit is therefore reconstructed in C++ mode with explicit C
  linkage at the RenderWare boundary, consistent with the adjacent callback
  fragments.

Validation:

- all ten functions in `.text` `0x80011C20` through `0x8001234C` match
  byte-for-byte;
- the complete `extab`, `extabindex`, `.data`, `.bss` and `.sdata` sections
  and their relocations match;
- the complete build relinked `main.dol` and all modules;
- `config/G9SE8P/build.sha1` verified all 18 configured artifacts.

### HAnim helpers

Added `game/hAnim.cpp` for the complete HAnim helper unit, including hierarchy
node lookup, animation-key conversion, skin hierarchy attachment and
recursive frame discovery.

Language evidence:

- the PS2 beta symbols identify the same ordered run as methods of
  `HAnimClass`, followed by its constructor, destructor and
  `__sinit_hAnim.cpp`;
- the GameCube unit contains the corresponding C++-mangled class methods,
  global-object destructor registration and `.ctors` entry;
- the source is therefore reconstructed as C++ rather than relying on a
  C-path/C++-mode exception.

Validation:

- all eleven functions in `.text` `0x800BCE78` through `0x800BD1E8` match
  byte-for-byte;
- the complete `extab`, `extabindex`, `.ctors`, `.bss`, `.sbss` and
  `.sdata2` sections and their relocations match;
- the four-byte linker-alignment gap following the unit's 12-byte destructor
  record is explicitly excluded from its `.bss` object;
- the language-policy check and all independent object-level gates pass;
- a clean full link currently stops in pre-existing upstream code:
  `dvd.c` references the missing `__DVDIsBlockInWaitingQueue`, while the
  in-progress GX sources reference the unconfigured `__gxVerif`; this unit
  introduces neither reference.

### Reviewed C ABI and middleware boundaries

The policy distinguishes positive C source evidence from an existing boundary
that is reviewed in C mode but cannot be assigned a historical file language
honestly. `game/main.c` is the sole `confirmed_c_sources` entry. The following
eight paths are instead `reviewed_c_boundary_sources`:

- `advertiseD/prolog.c`
- `autosaveD/prolog.c`
- `movieD/prolog.c`
- `rel/prolog.c`
- `movieD/cri/sfxahn.c`
- `movieD/cri/sfxcnv.c`
- `movieD/cri/sfxset.c`
- `movieD/cri/sud.c`

GameCube validation:

- all eight compile in the configured C mode and match their owned GameCube
  code, data and relocations;
- the four module prologs were also compiled as C++ inside an explicit
  `extern "C"` boundary in an isolated output directory;
- for every prolog, `.text`, owned `.data`, relocation entries and functional
  symbols were identical to the C object; only the local ELF `STT_FILE` source
  marker changed;
- therefore the linked GameCube binary cannot distinguish C source from C++
  source with C linkage for those prologs.

Cross-platform validation used only local symbol metadata from the North
American retail PS2 executable and `stdump` v2.1:

- `stdump identify` found `.symtab` but no `.mdebug`/DWARF source-file table,
  and `stdump files` returned no file records;
- the PS2 overlay exposes mangled prolog names for the advertise, autosave and
  movie modules, establishing C++ linkage for those PS2 counterparts but not
  for the platform-specific GameCube entry stubs;
- the SFX/SUD symbols expose a C ABI and correlate the middleware families, but
  without a source-file/language record they do not prove a historical `.c`
  filename.

The result is intentionally conservative. These paths remain matching C ABI
boundaries and are not silently relabeled as historically confirmed C. A new
entry in this category still requires a reviewed rationale and complete
GameCube validation; the category is not a general escape hatch for new C
files.

## Remaining queue

After the GameCube platform-main decision:

- 3 legacy `.c` paths still compile as C++, all in `autosaveD`
  (`line_count.c`, `task_callback_setters.c`, `task_object.c`);
- no protected area or protected C-mode source remains;
- no C-compiled game source is silently unclassified: one has positive C
  evidence and eight are explicitly reviewed C ABI boundaries that do not
  claim a historical source extension;
- `movieD/cri/sfx.c` is a reviewed C-path/C++-compiler-mode exception, not a
  migration candidate;
- the reviewed deferred-inline modes are `game/skyfs_adx.c`,
  `game/modeswitch.cpp`, `game/e_paralysis.cpp`, `advertiseD/adv_2p.cpp`,
  `advertiseD/adv_draw.cpp`, `rel/e_s11_key_stage11.cpp`,
  `rel/e_mask_stage11.cpp`, `rel/o_s12_celestial_sphere.cpp`,
  `rel/e_capture_collision_stage11.cpp` and the CRI ADX core units listed under
  "CRI ADX core library units".

### Reviewed inline exceptions

`game/skyfs_adx.c` needs `-inline deferred`: correlated PS2 metadata establishes
the unified translation-unit order, and the controlled GameCube comparison
shows that ordinary auto inlining changes accessor emission and call sites.
The deferred form reproduces all 19 functions, relocations and owned sections.

`advertiseD/adv_2p.cpp` and `advertiseD/adv_draw.cpp` need the combined
`deferred,noauto` mode to preserve their reviewed function emission and linked
data layout. Both remain exact as part of the complete AdvertiseD object and
REL validation. The policy treats comma-separated inline modes as exact tokens
and rejects unreviewed deferred use.

`game/modeswitch.cpp` also keeps an object-level `-inline deferred` override.
The PS2 beta debug symbols identify the original C++ source and its
`MODESWITCH` constructor, destructor, and setter. Declaring those three
functions in constructor/destructor/setter order under ordinary
`-inline auto` emits the exception records in that same order, while the
GameCube object records setter/destructor/constructor. Deferred emission
reverses the source order and reproduces the target `.text`, `extab`, and
`extabindex`, including every function and exception-table relocation. Its
initializer arrays must remain writable at the same time: const qualification
under deferred emission moves them to `.rodata`, whereas the writable
declarations reproduce the target `.data` byte-for-byte.

The GameCube class layout is 0x44 bytes: 0x2C byte flags followed by six words.
The constructor's two copies and the GameCube main-task layout establish this;
the PS2 metadata's 0x28 flag bytes describe that platform's smaller class.
The corrected members and `sizeof` copies preserve every instruction and all
18 normalized relocations. The setter retains the retail boundary-index quirk:
index 0x2C addresses the last four flag bytes, while word indices begin at 0x2D.
A compile-time size check prevents reintroducing the undersized class. The full
supported G9SE8P release/all-source build, 54 policy tests, both policy checks and
all eighteen artifact hashes pass; this is not runtime/hardware validation.


`game/e_paralysis.cpp` keeps an object-level `-inline deferred` override for the
same reason. The PS2 beta debug symbols name the original translation unit and
its `TEnemyParalysis` and `sParalysisParam` methods, and the GameCube vtable,
constructor/destructor cleanup records, `TEnemyParalysis` string, private
resource data and static initializer establish the retail unit boundary
independently. Deferred emission reproduces the PS2 method order in the
GameCube object and preserves the retail constructor and destructor exception
metadata. All ten functions and every owned section match byte for byte.

The following sources are classified in `protected_cpp_c_sources` without
changing their source, split or object configuration:

- `autosaveD/menu_selectors.c`
- `autosaveD/table.c`
- `autosaveD/widget_rendering.c`
- `autosaveD/window_input.c`

Language evidence:

- the correlated PS2 metadata retains C++-mangled constructors, destructors and
  methods for `ADV_MENU`, `ADV_WINDOW` and `sADV_WINDOW_PARAM`;
- it retains the `ADV_WINDOW` vtable and class record;
- the methods cover the selection, lifecycle, update and rendering behavior
  reconstructed by these four GameCube fragments;
- `table.c` already identifies its deleting-destructor-shaped function and its
  call to CodeWarrior C++ `operator delete`.

These facts prove that the corresponding code belongs to C++ class
implementations; the current matching C fragments do not prove original C
source. PR #116 is an active draft reconstructing the same AutoSaveD classes.
Migration must be coordinated with its owner, reviewed against the final class
layout and accepted only after the GameCube object diffs and all 18 artifact
hashes remain exact.

### AutoSaveD draft inline audit

PR #116 commit `e78d889` was compiled in an isolated temporary tree against
the proposed GameCube splits. This is evidence for revising the draft, not
approval to edit or integrate the protected area:

- `ADV_MENU.cpp` needs both halves of one `-inline noauto,deferred` override.
  `noauto` preserves the out-of-line `Commit` calls and matching function
  bodies; `deferred` emits the 13 functions in the target order. Twelve
  functions match exactly, while `UpdateQUAD2` remains four bytes short and
  97.273% matching.
- `ADV_WINDOW.cpp` needs `deferred` to reproduce its 147-byte `.data` and put
  the vtable at offset `0x4C`; `noauto` independently preserves the matching
  call structure. The draft still duplicates six functions owned by
  `ADV_WINDOW_DISP.cpp`, omits the 140-byte parameter assignment operator,
  emits 24 rather than 40 bytes of `.bss`, and has incomplete rodata and
  `InitializeCore`.
- The six implemented `ADV_WINDOW_DISP.cpp` functions need `noauto` for their
  bodies and `deferred` for target order. The proposed unit remains incomplete:
  it supplies 1,260 of 5,228 text bytes and 8 of 680 rodata bytes.
- `autosaveD/prolog.c` needs no override. Inherited auto reproduces all 196
  text bytes and all 72 data bytes exactly. Deferred reverses `_prolog`,
  `_epilog` and `_unresolved`, producing a different raw text section even
  though a per-symbol diff can still report each body as matching.

No AutoSaveD path is added to `deferred_sources` until the draft removes its
blanket and duplicate overrides, completes the proposed logical units, records
their final boundaries and relocation results, and preserves all artifacts.

### AutoSaveD draft header provenance

The public-header comparison for PR #116 commit `e78d889` resolved the
provenance question with reproducible CC0 sources:

- 15 RenderWare headers are exact blobs from BFBB commit
  `ea82f4f521ab87b035728d64ab60c08a40aac2e6`; `rwcore.h` adds the local
  `rsglobal.h` include, and `rsglobal.h` is a small project-specific
  declaration;
- the MSL headers correlate with SMS commit
  `b1cfdf687911c5bcc51a5e3715f132600ab32272`; `stdarg.h`, `stddef.h` and
  `fdlibm.h` add only source comments, while `float.h` and `math.h` also adapt
  include or declaration scope;
- BFBB, SMS and the lm-decomp repository named by the `fdlibm.h` comment all
  declare CC0-1.0.

Before the draft leaves draft status, replace the informal `rwsdk/README.md`
wording with a pinned attribution table and identify those local adaptations.
No binary, SDK archive or extracted proprietary source is needed.

### Protected C++ dry run

The four AutoSaveD C-mode paths with direct C++ evidence were also compiled in C++ mode
in an isolated temporary output directory. No protected source, split or
configuration was changed.

| current fragment | C++-mode result | integration consequence |
| --- | --- | --- |
| `autosaveD/menu_selectors.c` | raw `.text` is identical; all 53 relocation types and offsets are retained | absorb into the reconstructed `ADV_MENU` logical unit rather than preserve C-shaped free functions |
| `autosaveD/table.c` | raw `.text` is identical; its one relocation is retained | absorb into `ADV_MENU`; the current pre-mangled `__dl__FPv` placeholder is double-mangled by a naive C++ compile |
| `autosaveD/window_input.c` | raw `.text` is identical; all 11 relocation types and offsets are retained | absorb into the reconstructed `ADV_WINDOW` logical unit and resolve its member/external ABI names together |
| `autosaveD/widget_rendering.c` | does not compile as C++ because the C-only `fn_2_25A8()` non-prototype is called with both three and four arguments | reconstruct the typed member/overload interface in `ADV_WINDOW_DISP`, then repeat the object and relocation comparison |

The matching raw instructions show that four bodies do not need semantic
rewrites merely to enter C++ mode. They do not make a mechanical flag switch
safe: C++ changes the free-function and external symbol names, and wrapping
everything in `extern "C"` would preserve the current C-shaped reconstruction
instead of expressing the evidenced classes. The protected logical-unit
reconstruction must establish the final member names, boundaries and C ABI
edges before the paths are renamed.

### Protected integration plan

The 12 remaining `legacy_cpp_c_sources` already compile as C++. Cross-platform
metadata retains the C++ unit marker `as_overlay.cpp`, plus the `TAutoSave`,
`ADV_WINDOW`, `ADV_MENU`, `TAS_EMBLEM`, `TAS_CONG` and `TAS_SAVE` class
families. This establishes the module language, but not every original
GameCube translation-unit boundary: many current paths are artificial matching
fragments.

Complete the protected migration in this order:

1. Integrate the reconstructed logical AutoSaveD units from PR #116 after its
   language flags, target diffs and header provenance pass review. Remove every
   absorbed path from the two debt lists in the same change.
2. Re-audit the remaining AutoSaveD list after that integration. Rename only
   fragments that remain independent; merge fragments only where class, data
   and ordering evidence establishes one logical unit.

Each completed batch must leave no stale policy entry, no `.c` path compiled as
C++ outside a reviewed vendor exception, and no newly introduced C-mode game
source. The final checkpoint is an empty `legacy_cpp_c_sources`,
`protected_cpp_c_sources` and `pending_c_evidence`, together with a clean
language-policy check and all 18 artifact hashes exact.

Until the AutoSaveD owner coordinates integration, the checker permits this
debt only under `autosaveD/`. A legacy C++/`.c` entry anywhere else is a policy
error.

### GetSpParam

Added `game/GetSpParam.cpp` as a C++ translation unit.

Language and boundary evidence:

- local PS2 debug metadata retains the `GetSpParam.cpp` source marker and the
  `GetSpParam` constructor, destructor and method family;
- the correlated GameCube range has the same ordered 11-method family,
  destructor and static initializer;
- the GameCube object requires C++ exception metadata and global construction.

Validation:

- all 13 functions and the complete `.text`, exception, constructor, BSS and
  floating-constant sections match the GameCube target byte-for-byte;
- the complete build relinked and verified all 18 configured artifacts;
- the language-policy check passes without an exception.

### `game/dAnim.cpp`

`game/dAnim.cpp` and its constructor emission fragment are C++.

Evidence and rationale:

- the PS2 beta metadata retains the `dAnim.cpp` source marker together with
  `DAnimClass` methods, its constructor and its destructor;
- the GameCube run has the same method sequence and RenderWare morph-animation
  calls, followed by the `DAnimClass` global-object initializer;
- both configured C++ objects match their complete text and owned section
  ranges byte-for-byte.

The four-byte constructor is compiled as a separate reconstruction object.
Keeping its empty definition visible in the body object suppresses a constructor
call in the static initializer, while emitting the definition separately
preserves the original constructor-after-initializer text order.

### `game/eventCore.cpp`

`game/eventCore.cpp` is C++.

Evidence and rationale:

- the PS2 beta metadata retains the `eventCore.cpp` source marker,
  `EventVoiceList::GetTopVoiceOffset(int)` and the class-owned
  `eventVoiceTopList` table;
- the GameCube function performs the same event-number lookup against the
  corresponding 64-entry table;
- the configured C++ object matches its complete text and read-only-data ranges
  byte-for-byte.

### `game/SeqFlagCtrl.cpp`

`game/SeqFlagCtrl.cpp` is C++.

Evidence and rationale:

- the PS2 beta metadata retains the `SeqFlagCtrl.cpp` source marker, the
  `TQuestSeqCtrl::CheckSequenceVars(int)` and
  `TQuestSeqCtrl::SetSequenceVars(int)` methods, and the class-owned `seqVars`
  array;
- the GameCube pair performs the same bounded bit lookup and update against the
  corresponding 128-byte array;
- the configured C++ object matches its complete text and uninitialized-data
  ranges byte-for-byte.

### `game/expasm.cpp`

`game/expasm.cpp` is C++.

Evidence and rationale:

- the PS2 beta metadata retains the `expasm.cpp` source marker and
  `Expand2(void*, void*)` symbol;
- the GameCube function is the corresponding bitstream decompressor, including
  the same literal-byte, short-back-reference and long-back-reference forms;
- the configured C++ object matches its complete text range byte-for-byte.

The shared `game/expasm.h` declaration returns `s32`: PS2 symbolic metadata
identifies a signed integer result, and the GameCube body returns the difference
between the destination cursor and its starting address. The resource loader
uses that byte count as the second word of its memory-stream descriptor, after
the buffer pointer. Its previous pointer-return declaration and two-pointer
array concealed these roles. Both source files now include the same C++ API,
and the descriptor explicitly stores a pointer and an unsigned byte length.
The complete 476-byte decompressor text and 2,216-byte caller-unit text remain
exact (the caller retains its existing register postprocessor unchanged).
G9SE8P all-source build, link/report, 55 tests, both policies and all 18 linked
artifact hashes pass; no runtime or hardware validation is claimed.

### Movie playback controller

Added `game/moviePlay.cpp` as a C++ translation unit.

Language and boundary evidence:

- local PS2 debug metadata retains the `moviePlay.cpp` marker, the
  `MOVIE_PLAY` method family, `MovieLists` static member and `MoviePlay`
  instance;
- the correlated GameCube range has the same ordered conversion, loop, end and
  initialization methods and the same 29-entry movie table;
- the mangled member functions and static member require C++ linkage.

Validation:

- all five GameCube-emitted functions and every owned code, exception and data
  section match byte-for-byte;
- the complete build relinked and verified all 18 configured artifacts;
- the language-policy check passes without an exception.
### CRI SFX compiler-mode exception

`movieD/cri/sfx.c` remains a `.c` source and retains `-lang=c++`.

Evidence and rationale:

- it is part of the CRI SFX vendor middleware boundary and sits beside the
  C-compiled `sfxahn.c`, `sfxcnv.c` and `sfxset.c` units;
- its externally visible API retains C linkage;
- the matching GameCube object requires CodeWarrior C++ declaration-order
  `.bss` emission; C mode emits those declarations in first-reference order;
- renaming a vendor C-path source without positive C++ source evidence would
  overstate what the binary match proves.

The policy therefore tracks it in `c_sources_compiled_as_cpp`. New game-owned
sources may not use this exception as an escape hatch.

### CRI CFT/GC reviewed C boundary units

`movieD/cri/cft.c` (`.text 0x5CC3C`–`0x5EE48`) and
`movieD/cri/cft_coladj.c` (`.text 0x5EE48`–`0x604FC`) are reviewed C boundary
sources. Both are `NonMatching`.

Evidence and rationale:

- CORROBORATED: the first unit's `.rodata` opens with the CRI version string
  `"\nCRI CFT/GC Ver.1.29 Build:May  9 2003 15:17:25\n"`. The PS2 `MOVIE.BIN`
  build has the matching `cft_ver_str` object, and its CFT and SFX objects
  carry the `__gnu_compiled_c` marker, so the vendor library is C;
- the callers are the C-compiled `sfx.c`, `sfxahn.c` and `sfxcnv.c` units,
  which declare these functions with C linkage;
- VERIFIED: the unit boundary is at `0x5EE48`. Each unit owns its own literal
  pool, and `255.0f` appears in both pools. The first unit owns `.bss`
  `0x1CD40`–`0x1E148` and `.data` `0x24530`; the second owns `.bss`
  `0x1E148`, `.data` `0x24538`–`0x24580` and the colour matrices;
- the second file name is descriptive: the unit builds the PS2
  `CFT_Make*ColAdjTbl` family of tables, and the original name is UNKNOWN.

Reconstruction status (default CRI flags, `-str readonly -use_lmw_stmw on`):

- `cft.c` `.rodata` (literal pool and version string) is exact, and 12/21
  functions are exact (the empty functions and the version accessor). The
  table builders `fn_17_5CC3C`, `fn_17_5D4D0`, `fn_17_5EC08` and `fn_17_5ED04`
  are close: the remaining gaps are register allocation and unfolded loop
  guards;
- `fn_17_5E158` and `fn_17_5E728` use `ps_add`/`ps_merge*` and set `GQR4` with
  `mtspr`, which C cannot express with this compiler. They are left
  unreconstructed rather than written as transcribed assembly;
- HYPOTHESIS: the cache-control tilers (`fn_17_5D75C`, `fn_17_5DA88`,
  `fn_17_5DEAC`) may also have used inline assembly for `dcbz`/`dcbt`. The C
  reconstruction uses the `__dcbz`/`__dcbt` intrinsics and does not yet
  reproduce the retail store sequence;
- `cft_coladj.c` `.data` and `.bss` are exact. The colour-adjust table
  builders and the Z-format converter are reconstructed in part; the matrix
  helpers (`fn_17_5FCA4`, `fn_17_5FE10`, `fn_17_5FF98`) and the remaining
  converters are still open.

### CRI SVM compiler-mode exception and complete unit

`game/cri/svm.c` retains the reviewed CRI C ABI boundary and uses
`-lang=c++`, following the same vendor exception as SFX. This does not claim
that the unavailable original source had a C++ extension.

The GameCube unit covers `.text` `0x802218A8`–`0x80222A14`, `.rodata`
`0x8023FFC0`–`0x80240168`, and `.bss` `0x80427CB0`–`0x80427F78`.
Its SVM/GC version string, diagnostic strings, callback tables, and private
state correlate all 27 functions within the existing CRI middleware boundary.
The following MFCI unit begins at those adjacent section boundaries.

Minimal cross-platform evidence from a legally held PAL PS2 build:

- ELF symbols name the individual `svm_init_level`, `svm_lock_level`, and
  `svm_locking_type` globals, the `svm_tas_fptr` callback, and distinct
  lock/unlock/error callbacks and server tables.
- GameCube initialization, nested locking, callback dispatch, and test-and-set
  accesses independently identify those same roles. The scalar state is not
  an aggregate containing every subsequent global.
- PS2 also names `svm_reset_variable` and `SVM_ExecSvrFunc`; shared inline
  reset and dispatch helpers reproduce the repeated GameCube expansions.
- These facts support names, source structure, and the middleware boundary;
  they do not establish the historical source language. Only filtered symbol
  metadata was inspected, with no imported code or published symbol dump.

CodeWarrior C mode allocates tentative globals in first-reference order.
C++ mode retains declaration order and pools their addresses, reproducing the
observed independent callback/table bases and every scalar offset. The prior
synthetic ordering function and out-of-bounds state overlays are removed.
The 32-byte unreferenced BSS object and final read-only word remain explicit
owned data, without inventing a purpose for them. Symbol sizes now distinguish
the scalar state, callback tables, diagnostic strings, and version pointer;
alignment bytes remain compiler-generated.

All 27 functions and all three owned sections match natively, including
relocations, with no object postprocessor or extra emitted function. The
original callback-registration upper-bound test compares the callback ID,
not the server type; this behavior is retained.

Validation passed for G9SE8P, the only configured release target: all-source
compilation, the complete linked build, 54 checker tests, both policy checks,
and all 18 artifact hashes. Independent ELF comparison also verifies identical
allocated section bytes/layout, all 117 normalized relocations, and all 27
function offsets/sizes with no extras. PAL and Japanese builds remain planned,
not configured. Compilation does not establish runtime or hardware validation.

Update this file after every migration batch. A path leaves the queue only
after its configured command, GameCube objdiff and final artifact hashes pass.

### Game Task translation unit

`game/Task.cpp` is reconstructed as C++.

Evidence and rationale:

- PS2 beta DWARF positively identifies the original translation unit as
  `Task.cpp` and supplies the `TMainTask`, `TObject`, heap, task-list, and sleep
  flag names;
- the GameCube virtual-table order, constructor record, exception tables, and
  mangled member symbols independently establish C++ classes and linkage;
- the retail GameCube object and the following PS2 `Memory.cpp` method order fix
  the boundary at `0x80016514`–`0x800189A4`;
- all 34 functions and every owned section match byte-for-byte in objdiff.

CodeWarrior must see mutually recursive inline and destructor bodies before
their retail call sites, but then emits their out-of-line copies in dependency
order. The post-compile normalizer moves those already-matching function and
exception-record units into the retail order and restores split symbol names;
it does not synthesize or alter instructions.

### Game memory translation unit

`game/Memory.cpp` is reconstructed as C++.

PS2 beta DWARF positively identifies `Memory.cpp`, the `THeapCtrl` and `sHeap`
types, all member fields, and all six methods. The contiguous GameCube method
order fixes the original boundary at `0x800189A4`–`0x80018C0C`. All six
functions and every owned section match byte-for-byte in objdiff.

The unit now uses `-inline auto,deferred` with reversed ordinary definitions.
This keeps the deleting operator visible during destructor compilation and
natively emits all six methods and both exception sections in the target
order. All 616 code bytes, 80 exception bytes, the four-byte `TaskHeap`
pointer, and 14 relocations match without
a post-compile layout or symbol fixer. `TaskHeap` is reassigned from the
adjacent task split using cross-platform metadata and data-order evidence;
the following four bytes remain an alignment gap. The constructor, destructor, and
allocation operators retain their native C++ symbols; the adjacent task unit
uses those names without changing its code or owned data. See
[memory-unit evidence](memory-unit-evidence.md) for ownership and validation.

### Game action translation unit

`game/action.cpp` is reconstructed as C++.

The GameCube object directly establishes the language through its mangled
`ACTION` and `FADESCREEN` member symbols, virtual calls, static initializer and
exception metadata. The preceding `Memory.cpp` boundary and the contiguous
retail symbols fix this unit at `0x80018C0C`–`0x8001D764`. All 61 functions
across the five retail split objects match byte-for-byte in objdiff.

`ACTION::Loop` needs `opt_lifetimes off` and a function-scope iterator aggregate
to reproduce CodeWarrior's original register interference graph. Its task loops
remain ordinary indexed C++ and compile to the retail pointer walks. The
post-compile helper restores split symbols, uses the existing retail
switch-table data, and removes a duplicate weak inline-destructor atom that
GC/1.3.2 emits only because the reconstructed unit is compiled in isolation.
It does not alter the instruction bytes of any retail function.

The five entries in `splits.txt` are build fragments of this one C++ source,
not evidence for five original translation units. The four continuation files
contain only an include of `action.cpp`; their purpose is to preserve the
retail object boundaries required by the MetroWerks linker.

### `game/SpAdvStgFailed.cpp`

The PS2 beta debug symbols identify the `SpAdvStgFailed` class, its
`StartFadeOut`, `Disp`, `Exec`, constructor, destructor, and `GoStageFailed`
family. The GameCube virtual table independently fixes the class relationship
and method ordering. The contiguous resource table, resource globals, exception
records, and seven-function code range establish the code object's owned
sections.

The 112-byte animation workspace at `0x80303EC8` is deliberately emitted by the
data-only build fragment `game/SpAdvStgFailed_bss.cpp`. A controlled GameCube
compile showed that the code object emits regular BSS after `hAnim.cpp`'s BSS,
while the retail workspace precedes it. Assigning both the code and workspace
to `SpAdvStgFailed.cpp` therefore creates a linker-order cycle; correlated PS2
names identify the data, but do not override this GameCube ownership evidence.

All seven functions and every assigned section, including the separate BSS
fragment, match byte-for-byte. GC/1.3.2 emits a duplicate weak copy of
`TObject::operator delete` when this reconstruction is compiled independently;
the post-compile normalizer removes that compiler-only atom and leaves
exception cleanup bound to the existing retail `TObject` delete routine. It
does not alter any retail function instruction bytes.

### CRI AXRNA compiler-mode exception

`game/cri/axrna.c` retains its reviewed vendor C boundary and explicitly uses
the existing GC/1.3.2 compiler in C++ mode. The AXRNA 1.02 banner, CRI stream
interfaces, adapter calls and GameCube AX/ARAM interfaces identify the module.
No correlated PS2 source marker establishes the historical language of this
GameCube-specific implementation; C linkage and compiler mode are separate
conclusions.

The seven private BSS objects are a reference count, aligned-buffer pointer,
two-word configuration, scalar configuration, 32-word workspace, 4,160-byte
buffer and sixteen 232-byte handles. Native C mode orders this storage by first
reference. Native C++ mode emits the required declaration-order pool, without
an unused ordering function or a postprocessor. The exception follows the
already reviewed CRI SFX vendor-boundary policy rather than asserting C++
source from a byte match. The signed `long` clamp/volume temporaries are 32-bit
target values; their recovered code generation does not establish an original
CRI typedef spelling.

The nineteen-function boundary is `0x80223500` through `0x80224CD0`, ending
with the error-callback setter. The following size/address getters and handle
destructor are grouped with RNARES's allocator, shutdown and initialization
by their GameCube data and call relationships. This is an inferred source
boundary, not direct filename metadata. AXRNA owns 500 bytes of `.rodata`,
128 bytes of `.data` and 8,020 bytes of `.bss`; the four bytes before the next
rodata/BSS units are linker alignment, not synthetic source padding. Internal
data names and local bindings record their recovered private roles, not
historical symbol spellings.

Chunk copies use CodeWarrior's `__memcpy` intrinsic for the actual eight-byte
descriptor operation. It emits only the native loads/stores, with no runtime
helper. Typed channel-array access and `slot * 2 + channel` let the compiler
derive the original constructor induction variables. The AX sample-rate
record contains the seven halfwords consumed by its native callee, and ARQ
request/callback declarations agree with the existing ARQ implementation.

The rate conversion uses a typed inline record-filling helper, with an explicit
signed-to-unsigned conversion for the adjusted rate. Signed 32-bit `long`
constants preserve the normal-rate calculation's native scheduling. This
replaces the inherited per-function `opt_loop_invariants off` override; the
completed unit needs no such optimization override or artificial barrier.

Initialization deliberately reads the version-banner pointer before testing
the reference count, even when already initialized. The value is subsequently
discarded. Independent native LSC and SJ initializers likewise load their
version anchors before initialization checks. The volatile pointer models this
observable read; the original qualifier and source spelling remain unknown.
It is not inferred to be mutable hardware state.

Validation covers all nineteen functions, all four allocated sections (bytes,
type, flags and alignment), 33 sized symbols and 166 resolved relocations.
The source-linked `G9SE8P` release/all-source build, 54 automated policy tests,
both policy checkers and all eighteen artifact hashes pass. This is build and
binary verification, not runtime or physical-hardware testing.

### CRI SJ family boundary correction

The previous `game/cri/sjrbf.c` fragment combined the preceding ring-buffer
implementation's error callback, SJUNI initialization state, and shared SJ
utilities. The corrected boundaries are inferred from GameCube code/data
relationships, with limited corroborating PS2 symbol metadata; no SJ source
filename marker was found. A shared version banner alone is not treated as
evidence to merge the neighboring SJCRS and SJMEM objects.

- `game/cri/sjrbf.c`, `0x80220BF0`–`0x80221574`: seventeen ring-buffer
  functions, including the error callback installed by its creator. Its
  256-entry, 64-byte object pool, reference count, UUID and vtable identify
  this implementation. PS2 `sjrbf_obj` is likewise 16,384 bytes; the SJRBF
  API and private data names corroborate these roles. The callback's error
  string belongs here.
- `game/cri/sjuni.c`, `0x80221574`–`0x80221610`: two surviving GameCube
  initialization functions, owning a separate reference count and 3,072-byte
  workspace. PS2 `sjuni_init_cnt` and `sjuni_obj` corroborate these objects.
  GameCube references to this state occur only in these two functions; the
  preceding ring-buffer vtable and pool are not SJUNI's. This does not
  reconstruct or claim the presence of the other PS2 SJUNI methods.
- `game/cri/sj.c`, `0x80221610`–`0x802218A8`: three shared tag-search,
  chunk-split and error-dispatch functions. The search owns the 448-byte
  hexadecimal lookup table, corroborated by `sj_hexstr_to_val_tbl` in PS2
  metadata. Both SJMEM and SJRBF call the error dispatcher.

The reviewed vendor C boundaries remain distinct from historical source
language. SJRBF uses the existing GC/1.3.2 compiler in C++ mode: native C
emits the object pool before the reference count, whereas C++ emits the
declaration-order storage required by the GameCube references. The removed
postprocessor had silently rewritten those symbol offsets. This is a
compiler-mode exception, not proof of original C++ source. SJUNI and the
shared SJ utilities retain C compilation.

Natural buffer-address association and record-pointer advancement replace
the instruction-reordering patches. The availability query uses explicit
integer success/failure returns; implicit C++ Boolean conversion produces a
different mask. No instruction patch, artificial storage pad, unused ordering
helper or per-function optimization override remains in these three units.
The four-byte gaps after SJRBF rodata and the two BSS groups are linker
alignment, not owned source objects. The initializer's version-anchor read is
observable in the native object; its historical qualifier remains unknown.

The shared creator contract takes a buffer pointer, which the implementation
stores and uses for byte-address arithmetic. The initial correction retained
`void*` chunk addresses; the subsequent SJMEM audit below supplies positive
signed-byte type evidence. The corresponding
AXRNA integer-address-to-pointer conversion preserves its complete native
object, including all nineteen functions and 166 relocations.

All twenty-two functions and all allocated sections are native-exact. The
independent audit compares section bytes, size, type, flags and alignment,
32 sized symbols and 79 normalized relocations across the three objects.
The source-linked G9SE8P release/all-source build, 54 automated tests, both
policy checks and all eighteen artifact hashes pass. Neighboring SJMEM and
SJCRS target objects are unchanged and their configured builds remain exact.
This is binary/build verification, not runtime or hardware testing.

### CRI SJMEM native reconstruction audit

The thirteen-function run `0x802205DC`–`0x80220BF0` is the memory-backed
stream implementation. Its creator installs the final error callback at
`0x80220BC8`; the UUID, twelve-slot vtable, reference count and 32-entry,
36-byte object pool belong to this same family. Limited PS2 symbols
corroborate `sjmem_uuid` (16 bytes), `sjmem_vtbl` (48 bytes), `sjmem_obj`
(1,152 bytes) and `sjmem_init_cnt`. No direct SJMEM source filename marker
has been established, so the boundary and historical language remain inferred.

The GameCube references require the reference count before the object pool.
Native C mode instead emits the pool at its first use, before the counter;
the prior object patcher rewrote the resulting BSS symbol offsets. As with
SJRBF, GC/1.3.2 C++ mode supplies declaration-order private BSS without
changing the vendor C boundary. The four-byte gaps after the 28-byte rodata
and 1,156-byte BSS regions are linker alignment, not synthetic source objects.

A narrow local PS2 `SLES_519.50` DWARF query with `stdump symbols --section
.debug dwarf` identifies `SJCK` at DIE `0x45bb75`: size eight, `data` at
offset zero with `pointer_to,signed_char`, and `len` at offset four with
`signed_integer`. `SJ_OBJ` at DIE `0x45b819` has size four and a vtable
pointer at offset zero. These are type facts only, not source or code
recovered from that platform. They support `CriChunk.addr` as `s8*` and
`size` as `s32`; historical GameCube qualifiers are not independently proven.
The corrected address type compiles throughout the source set and preserves
all allocated sections, 32 sized symbols and 79 normalized relocations of
the completed SJRBF, SJUNI and shared utility objects.

UngetChunk saves the original position and chunk length, computes a working
rewind value with compound subtraction, and selects that value only when the
original position-minus-length is positive. Both the condition and the
computed result participate in the stored position; there is no dead read,
empty condition or unused assignment. The compiler merges the repeated
subtraction. This expression shape is a reconstruction inference, not proven
historical source. Simplifying it to a direct ternary, or testing only the
working value, changes the native operand allocation or load ordering. Two
search candidates requiring empty conditions were rejected, not incorporated.

All thirteen functions now match natively. The independent whole-object
audit compares every allocated section's bytes, size, type, flags and
alignment: `.text` 1,556 bytes, `.rodata` 28, `.data` 48 and `.bss` 1,156.
All eighteen sized function/object symbols and 43 normalized relocations
match, with no extra emitted helper or import. The old instruction/symbol
postprocessor and synthetic storage pads are removed. The completed three
neighboring SJ units also pass their complete section/symbol/relocation audit.

The source-linked G9SE8P release and all-source builds, 54 automated tests,
both policy checks and all eighteen artifact hashes pass. The linker input
query selects the reconstructed SJMEM source object. The only configured
release target is G9SE8P; this is not runtime or physical-hardware validation.

### Complete native LSC family correction

The old error fragment and API slice are reconstructed as four coordinated
LSC source groups, collectively covering all 26 surviving functions and their
owned data. Independent state/constant atoms, public-call relationships and
minimal correlated PS2 symbol ordering support the inferred boundaries; no
source-file marker was found. All four remain reviewed CRI C boundaries,
compiled as ordinary C with the existing default auto-inlining settings.
No compiler/language exception or instruction postprocessor is introduced.

The complete allocated sections, 44 meaningful symbols and 150 normalized
relocations match. Undefined imports and defined zero-sized function/object
symbols are audited too. The source-linked release, all-source build,
54 tests, both policy checks and all eighteen hashes pass. See
[the LSC audit](cri-lsc-native-audit.md) for exact ownership, source-shape
inferences, observable banner read, shared type evidence and residual boundary
uncertainty.

### CRI ADX core library units

The CRI ADX core (ADXT/GC 8.84, ADXF/GC 7.07, SKG/GC 0.63, ADXGC 1.21,
ADXGCSDK 05Sep2002Patch2, CVFS/GC 2.33) is middleware compiled from CRI's C
sources. Its units are reviewed C boundaries: the exported API is plain C
linkage and the correlated PS2 symbol metadata carries no source-file record,
so no historical extension is claimed.

The library was built with deferred inlining. Three independent observations
agree for every unit that uses it: the GameCube text order is the exact
reverse of the per-file function order in the PS2 symbol metadata; the
string pools follow the GameCube (emission) order; and the uninitialised
private `.bss` objects appear in reverse declaration order. Ordinary
`-inline auto` reproduces none of these without invented helper code, while
`-inline deferred` reproduces the complete owned sections. Units that do not
depend on emission order keep the default CRI flags.

- `game/cri/cri_cvfs.c`: CVFS, 12 surviving functions, owned `.rodata` and
  `.bss`, `-inline deferred`. The GCCI read callback directly above it
  belongs to `game/cri/gcci.c`, whose lower bound moves down by four bytes.
- `game/cri/adx_mgc.c`, `game/cri/adx_sugc.c`, `game/cri/adx_gc.c` and
  `game/cri/adx_rnaa.c`: the ADXGC 1.21 thread manager, the ADXGCSDK DVD
  file-system glue, the sampling-rate switch and the nineteen ADXRNA wrappers
  over AXRNA, `-inline deferred`. Each opens with its own banner or follows
  the object order of the later CRI GameCube link map; all owned data is
  referenced only from inside the unit.
- `game/cri/adx_stmc.c`, `game/cri/adx_tlk.c`, `game/cri/adx_tlk2.c` and
  `game/cri/adx_xpnd.c` use `-inline deferred`; `game/cri/adx_tsvr.c` keeps
  the default CRI flags because its seven functions do not depend on emission
  order. `adx_tlk.c` keeps eighteen linker-stripped API entry points as short
  parameter-checking bodies: their messages survive in the retail string pool
  interleaved with compiler-generated floating-point constants, which only
  literal emission order reproduces. They are named from the PS2 symbol
  metadata and do not reach the linked executable.
- `game/cri/adx_inis.c`, `adx_amp.c`, `adx_crs.c`, `adx_errs.c`,
  `adx_fsvr.c`, `adx_insh.c`, `adx_lsc.c`, `adx_sfa.c` and `adx_dcd3.c` (all under
  `game/cri/`): ADXT initialisation, amplitude meter, critical section, error
  reporting, file server, SFA header insertion, seamless-entry API and SFA
  stubs and the stereo-as-mono decode switch, `-inline deferred`. `adx_lsc.c` keeps the linker-stripped
  `ADXT_StartFnameLp` (a PS2 symbol) because its inlined calls fix the order
  of the unit's string pool.
- `game/cri/adx_sje.c`: the ADX encoder (ADXSJE), sixteen functions,
  `-inline deferred`. The older 8.84 encoder has no CINF chunk and inlines
  the header writer, which is why `adxsje_output_header` is 0x13E8 bytes.


### CRI Sofdec player API unit (movieD)

`movieD/cri/mwply_api.c` (`.text` 0x59804-0x5ACFC, `.rodata` 0x2C40-0x3250 of
movieD) is the Sofdec player API: the `mwPly*`/`mwSfd*` entry points and the
`MWSFD_*` handle accessors. It is a reviewed C boundary like the CRI ADX units
above (plain C linkage, no PS2 source-file record) and uses `-inline deferred`
for the same three reasons: its GameCube text order is the exact reverse of the
PS2 order of the same 55 functions (two empty GameCube-only functions end the
unit); its string pool follows the GameCube
(emission) order, with the strings of inlined `mwPlyGetSfdHn` placed where the
first caller is emitted; and the early API functions inline
`MWSFD_IsEnableHndl` and `mwPlyGetSfdHn`, which come later in the PS2 order.
With `-inline auto` the inlining and emission order are lost. The owned
`.rodata` is byte-identical (retail adds seven bytes of alignment padding after
it). The unit stays `NonMatching`: 54 of 57 functions are word-exact, and
`mwPlyAttachM2v` (an unreachable error call left in place), `mwPlySetReloadTime`
(one register) and `mwPlySetBpicSkip` (two scheduled words) still differ.

### CRI Sofdec handle creation unit (movieD)

`src/movieD/cri/mwsfcre.c` owns movieD `.text 0x54694--0x57E84`, `.rodata
0x22B0--0x2798`, `.data 0x243D0--0x24528` and `.bss 0x1BA78--0x1BAA0`: handle
creation and destruction (`mwPlyCreateSofdec`, `mwSfdDestroy`), the
per-handle allocator (`MWSFD_Malloc`, `MWSFD_Free`), the work-size
calculators and the handle interface table. It is C for the same reason as
the other CRI Sofdec units (CRI C middleware; the PS2 build carries the same
unmangled names in the reverse order). The unit stays `NonMatching`: 35 of 40
functions are word-exact, and the remaining differences (an unfolded loop
test and two inlining decisions) are listed in the source.

### CRI Sofdec SFX and tag unit (movieD)

`src/movieD/cri/mwsfsfx.c` owns movieD `.text 0x528D4--0x54694` and `.rodata
0x1AF8--0x22B0`: the `MWSFSFX_*`, `MWSFTAG_*`, `mwPlyFx*` and SFX-related
`MWSFD_*` functions that connect the player to the SFX frame converter and
read the add-info tags. It is C for the same reason as the other CRI Sofdec
units (CRI C middleware, unmangled names that the PS2 build carries in the
reverse order). The unit stays `NonMatching` until its two register-allocation
differences are resolved.

## CRI Sofdec resource and seamless-entry hook units (movieD)

`src/movieD/cri/mwsfrsc.c` owns movieD `.text 0x5160C--0x5163C`
(`mwPlySwitchToIdle`, the empty `mwPlySaveRsc`/`mwPlyRestoreRsc` and two
unnamed empty functions) and `src/movieD/cri/mwsfsee.c` owns `.text
0x528C8--0x528D4` (the empty `MWSFSEE_*` hooks). Both are C for the same reason
as the other CRI Sofdec units (CRI C middleware, unmangled names that the PS2
build carries in the reverse order). Both units are `Matching`.

## CRI Sofdec stream unit (movieD)

`src/movieD/cri/mwsfstm.c` owns movieD `.text 0x52530--0x528C8`: the
`MWSTM_*` wrappers around the ADX stream (`ADXSTM_*`) in `main.dol`. It is C
for the same reason as the other CRI Sofdec units (CRI C middleware, unmangled
names that the PS2 build carries in the reverse order). The unit stays
`NonMatching` until `MWSTM_SeekSct` (a two-register swap) is exact.

## CRI Sofdec server-manager unit (movieD)

`src/movieD/cri/mwsfsvm.c` owns movieD `.text 0x520A4--0x52530` and `.bss
0x1B968--0x1BA78`: the `MWSFSVM_*` wrappers around the ADX server manager in
`main.dol`, `mwPlyEntryErrFn` and `mwl_callErrCb`. It is C for the same reason
as the other CRI Sofdec units (CRI C middleware, unmangled names that the PS2
build carries in the reverse order). The unit is `Matching`.

## CRI Sofdec seamless-loop unit (movieD)

`src/movieD/cri/mwsflsc.c` owns movieD `.text 0x5163C--0x520A4`, `.rodata
0x1808--0x1AF8` and `.bss 0x1B848--0x1B968`: seamless and loop playback
through LSC (`mwPlyEntryFname`, `mwPlyStartSeamless`, `mwPlyStartFnameLp`,
`mwPlyStartAfsLp`, `mwPlyLinkStm`) and the `MWSFLSC_*` wrappers. It is C for
the same reason as the other CRI Sofdec units (CRI C middleware, unmangled
names that the PS2 build carries in the reverse order). The unit is
`Matching`.

## CRI Sofdec audio-output unit (movieD)

`src/movieD/cri/mwsfrna.c` owns movieD `.text 0x5157C--0x5160C`: the four
`MWSFRNA_*` volume and pan wrappers around SFD. It is C for the same reason as
the other CRI Sofdec units (CRI C middleware, unmangled names that the PS2
build carries in the reverse order). The unit is `Matching`.

## CRI Sofdec ADX audio transfer unit (movieD)

`src/movieD/cri/sfadxt.c` owns movieD `.text 0x2F120--0x31248`, the
`SFD_tr_ad_adxt` transfer table, the leading-silence block and the constants
in `.rodata 0xDF0--0xE58`, and `.bss 0x6A50--0x6A78` (the last player state,
the last player error and the player creation parameters set by
`SFD_SetAdxtPara`). It creates the ADXT player of a Sofdec handle, copies the
demultiplexed ADX stream into its stream joint, aligns the start of the audio
with the video and reports the audio time. The PS2 build carries the same 59
unmangled function names in this order and relocations that name the same
callees. It is C for the same reason as the other CRI Sofdec units. 57 of 59
functions match; `SFADXT_Create` differs in register assignment and
`sfadxt_AdjustSync` in register assignment and one register move, so the unit
stays `NonMatching`.

## CRI Sofdec application audio output unit (movieD)

`src/movieD/cri/sfaoap.c` owns movieD `.text 0x31248--0x31994` and the
`SFD_tr_ao_auto_p` transfer table in `.rodata 0xE58--0xE90`: the handle
output pan and volume entry points (`SFD_SetOutPan` and the others) and the
audio output module that hands decoded audio to an application interface
(`SFAOAP_*`). It forwards the playback controls to the audio transfer module
and keeps the prepared and terminated flags of its input buffer. The PS2
build carries the same 23 unmangled function names in this order and
relocations that name the same callees. It is C for the same reason as the
other CRI Sofdec units. All 23 functions match.

## CRI Sofdec buffer unit (movieD)

`src/movieD/cri/sfbuf.c` owns movieD `.text 0x31994--0x3417C`: the eight
buffers of a Sofdec handle (three stream joint ring buffers, two video frame
buffers, two audio ring buffers and the user output buffer), their creation
from the handle parameters (`SFBUF_InitHn`) and the read/write interface the
transfer modules use. The PS2 build carries the same 52 unmangled function
names in this order and relocations that name the same callees. It is C for
the same reason as the other CRI Sofdec units. 46 of 52 functions match; the
others differ in register assignment or load scheduling, so the unit stays
`NonMatching`.

## CRI Sofdec memory input unit (movieD)

`src/movieD/cri/sfmem.c` owns movieD `.text 0x374A4--0x375C0` and the
`SFD_tr_in_mem` transfer table in `.rodata 0x1040--0x1078`: the input module
of a handle that plays a stream already in memory, which forwards the write
interface to its output ring buffer and marks that buffer prepared. The PS2
build carries the same 14 unmangled function names in this order and
relocations that name the same callees. It is C for the same reason as the
other CRI Sofdec units. All 14 functions match.

## CRI Sofdec MPEG system demultiplexer unit (movieD)

`src/movieD/cri/sfmps.c` owns movieD `.text 0x375C0--0x3A270`, the
`SFD_tr_sd_mps` transfer table and the per-packet-type copy table in
`.rodata 0x1078--0x10C0`, and the library work area in `.bss 0x7F50--0x9768`.
It is the system-stream transfer module: it decodes MPEG pack, system and
packet headers through the `MPS_*` parser, routes each packet to the audio,
video, private-stream or user output ring buffers, handles end codes and
concatenated playback, and records the stream headers that seeking replays.
The PS2 build carries the same 58 unmangled function names in this order, the
`sfmps_CopyPketFn` and `sfmps_libwork` object names, and relocations that name
the same callees. `MPS_SetErrFn` takes the parser handle as its first argument
(VERIFIED from the retail callee, which tests and stores through `r3`). It is
C for the same reason as the other CRI Sofdec units. 51 of 58 functions match.
`sfmps_ChkFatal` (and `SFMPS_Init`, which inlines it) keep an unfolded compare
of two constants that no tested source form reproduces without
`-opt nopropagation`, which degrades other functions of the unit; the inlined
copies of `sfmps_IsPrepEnd` and `sfmps_CopyUsrSj` in `sfmps_ChkPrepFlg`,
`sfmps_ProcPrep` and `sfmps_CopyPrvate` differ in register choice or in how
the inlined result is tested; `sfmps_CopyVideo` lacks one `clrlwi`; and
`sfmps_DecodeOneUnit` differs only in register assignment.

## CRI SFX Z-buffer and SUD accessor units (movieD)

`src/movieD/cri/sfxzmv.c` owns movieD `.text 0xEAC0--0x10AF4`, `.rodata
0x8A0--0x958` and the library work area in `.bss 0x630--0x860`: the SFXZ
module that reads the ZMHDR/ZMVFRM groups of the SFX information tag and
builds the 16- and 32-bit depth conversion tables of a Z movie.
`src/movieD/cri/sfxsud.c` owns `.text 0x10AF4--0x10BAC`: the SFX accessors of
the picture user data (SUD). The PS2 build carries the same 27 `SFXZ_*` and
`sfxzmv_*` names and the `SFXSUD_*`/`SFX_*` accessors in the reverse of the
GameCube order (CORROBORATED); the PS2 `SFX_GetTypeInterlace` accessor has no
GameCube counterpart. They are C for the same reason as the other CRI SFX
units (`sfxahn.c`, `sfxcnv.c`, `sfxset.c`). `sfxsud.c` matches in full.
`sfxzmv.c` matches 16 of 27 functions; the table builders keep the entry test
of each fully unrolled constant-bound loop (`li r0,0; cmpwi r0,9`), the same
unfolded constant compare as `sfmps_ChkFatal`, which no tested compiler
version, optimization level or loop form reproduces, and `.rodata` lacks two
trailing doubles (0.5 and 3.0) that no reconstructed function uses. The
retail `sfxzmv_MakeOrgZ32TblByCCIR` carries its own copy of the depth-range
table code rather than calling `sfxzmv_MakeOrgZ32TblByDirect`, which keeps it
out of line in `sfxzmv_MakeOrgZ32Tbl` (VERIFIED by the retail call graph).
`SFXZ_GetZfrmRange` stores both fallback values of a missing ZMFDATA group to
the minimum, and `SFXZ_MakeCnvZ16Tbl`/`SFXZ_MakeCnvZ32Tbl` clear only
`sizeof` the table pointer; both are retail behavior.

## CRI MPEG system stream parser and memory copy units (movieD)

Five units own the CRI MPS parser that `sfmps.c` drives and the `MEM_*` copy
helpers that precede it, movieD `.text 0x11FE4--0x13DEC`:

- `src/movieD/cri/mem.c` (`.text 0x11FE4--0x120E4`): the eight `MEM_Copy*`
  wrappers around `memcpy`.
- `src/movieD/cri/mpsdec.c` (`.text 0x120E4--0x13114`): `MPS_DecHd` and the
  pack, system and packet header decoders, which read the header fields with
  a 32-bit big-endian bit reader, and `MPS_SetPketLenField`.
- `src/movieD/cri/mpsdel.c` (`.text 0x13114--0x13244`, `.data
  0x236A8--0x236E0`): `MPS_CheckDelim`, which classifies a start code.
- `src/movieD/cri/mpsget.c` (`.text 0x13244--0x13498`): the header getters.
- `src/movieD/cri/mpslib.c` (`.text 0x13498--0x13DEC`, `.rodata
  0xA30--0xA68`, `.bss 0x4E78--0x4E88`): the library work area, handle pool,
  error callback and the `CRI MPS/GC Ver.1.669` version string.

The PS2 build carries the same unmangled `MEM_*`, `MPS_*`, `MPSDEC_*`,
`MPSDEL_*`, `MPSGET_*`, `MPSLIB_*`, `mpsdec_*` and `mpslib_*` function names
in the reverse of the GameCube order (CORROBORATED); it has no data names, so
`mpslib_libwork`, `mpslib_vstr` and `mpslib_hn` and the bit-reader macros are
inferred. They are C for the same reason as the CRI Sofdec units (CRI C
middleware with unmangled names). `mem.c`, `mpsdel.c` and `mpsget.c` match in
full. `mpslib.c` matches 18 of 19 functions: `MPS_Init` lacks two dead
branches that retail keeps after the inlined handle-pool loop. `mpsdec.c`
matches 7 of 8 functions: `mpsdec_DecSysHd` differs only in register
assignment, and the first two-bit read of `mpsdec_DecPackHd` uses constant
shifts, which suggests per-width bit-reader macros (HYPOTHESIS).

## CRI MPV start code and error units (movieD)

`src/movieD/cri/mpvdel.c` owns movieD `.text 0x17230--0x175CC`: the MPEG video
start code classifier and the forward, backward and copying start code
searches (`MPV_CheckDelim`, `MPV_BsearchDelim`, `MPV_SearchDelim`,
`MPV_CopyStm`). `src/movieD/cri/mpverr.c` owns `.text 0x178B8--0x17AE8` and
the library error information `mpverrinf` in `.bss 0x4F28--0x4F40`
(`MPVERR_*`, `MPV_SetErrFunc`, `MPV_GetErrInf`, `mpverr_SetCodeSub`). The PS2
build carries the same unmangled names in the reverse of the GameCube order
(CORROBORATED); the error codes (`0xFF0302xx`) and the handle offsets are
VERIFIED from the retail code; `mpverrinf` is the PS2 object name and the unit
names are inferred. They are C for the same reason as the CRI Sofdec units.
Both match in full; `MPV_CopyStm`, `MPV_GetErrInf` and `mpverr_SetCodeSub`
have no caller in the module and are added to the movieD `force_active` list.
`MPV_CheckDelim` keeps one return through a result variable; with a return per
branch the configured compiler turns the last test into a branch-free select
and inlines the function into the searches.

## CRI MPV empty B picture unit (movieD)

`src/movieD/cri/mpvemp.c` owns movieD `.text 0x175CC--0x178B8` and the
macroblock address increment code table in `.data 0x236E0--0x23728`. The PS2
build places `MPV_IsEmptyBpic` alone between the `mpvdel` and `mpverr`
functions, and on the GameCube it follows the reversed `mpvdel` functions
instead of preceding them, so it is a unit of its own (CORROBORATED). The PS2
build names the table `mpvemp_mbai`, which gives the file name. The table
values are the MPEG-1/2 `macroblock_address_increment` codes (VERIFIED against
the retail data). It is C for the same reason as the CRI Sofdec units and
matches in full. Its bit reader is the one of `mpsdec.c`; the variable-length
read keeps a signed length and advances the position before the shift, as the
retail code does.

## CRI MPV picture decoding and information units (movieD)

`src/movieD/cri/mpvfrm.c` owns movieD `.text 0x17AE8--0x17F70`
(`MPV_DecodeFrm`, `MPV_SkipFrm`, `MPVFRM_Init`, `MPV_DecodeFrmSj`,
`MPV_SkipFrmSj`) and `src/movieD/cri/mpvinf.c` owns `.text 0x17F70--0x18188`
(`MPV_GetPicAtr`, `MPV_GetBitRate`, `MPV_GetVbvBufSiz`, `MPV_GetLinkFlg`).
The PS2 build carries the same unmangled names; each group appears there in
the reverse of its GameCube order, while the two groups keep their relative
order, so they are separate units (CORROBORATED). The error codes and the
handle offsets are VERIFIED from the retail code; the `mpvinf` file name is
inferred and the GameCube decoder core they call (`.text 0x18188--0x18A04`
and others) has no PS2 counterpart and keeps its address names. They are C
for the same reason as the CRI Sofdec units. `mpvinf.c` matches in full.
`mpvfrm.c` stays NonMatching: `MPV_DecodeFrm` and `MPVFRM_Init` match, while
`MPV_DecodeFrmSj`, `MPV_SkipFrm` and `MPV_SkipFrmSj` differ only in register
assignment (retail gives the handle `r31`, ahead of the locals); declaration
order, handle copies, loop forms, optimization levels and compiler versions
1.1 to 2.7 did not reproduce it.

## CRI MPV macroblock layer unit (movieD)

`src/movieD/cri/mpvdec.c` owns movieD `.text 0x13DEC--0x17230`, the bit
masks, zigzag scan, default intra quantiser matrix and table in
`.rodata 0xA68--0xB30` and the motion compensation function table and the
scan and matrix in the inverse DCT order in `.bss 0x4E88--0x4F28`. It
decodes the slice data of I, P, B and D pictures (macroblock addresses,
types, quantiser scales, motion vectors and coded block patterns), calls the
coefficient decoders and the inverse DCT, predicts macroblocks from the
reference pictures and writes them to the picture and output buffers. The
PS2 build decodes with its IPU and has no counterpart, so the functions,
tables and the file name keep address or inferred names (HYPOTHESIS); the
bit stream syntax follows ISO/IEC 11172-2 and the offsets, flags and table
layouts are VERIFIED from the retail code. It is C for the same reason as
the CRI Sofdec units. 25 of 39 functions match; the others differ in
register assignment, instruction scheduling and two loop guards that the
configured compiler folds, so the unit stays `NonMatching`.

## CRI MPV header decoding unit (movieD)

`src/movieD/cri/mpvhdec.c` owns movieD `.text 0x18188--0x1A94C` and the
decoder function tables and user data keywords in `.rodata 0xB30--0xC58`. It
moves a stream joint to the next start code and decodes the sequence, GOP,
picture, extension and user data headers in front of a picture: picture
size, rates and time code, picture type and motion vector ranges, the
quantiser matrices, the decoder functions selected from them and the user
data copied to the stream joints and buffer of the handle. The PS2 build
carries the same unmangled names in the reverse of the GameCube order (its
`MPVHDEC_Init` has no GameCube code) and the
`MPV_DecodePicAtrSj` stream joint calls (CORROBORATED); the header layouts
follow ISO/IEC 11172-2 and 13818-2 and the offsets and error codes are
VERIFIED from the retail code. The functions below `MPV_GoNextDelimSj`
(`0x18188--0x188B0`) are defined after it, where the PS2 build places
`mpvhdec_RecoverSj`: the search for the next start code of a mask that the
picture and slice loops inline takes that name (HYPOTHESIS), and the slice
loop, the slice header decoder and the lane move helper are GameCube-only
and keep address names, as do `fn_17_19818`, `fn_17_198BC` and
`fn_17_198EC`. The table and `MpvObj` member names are inferred. It is C for
the same reason as the CRI Sofdec units. 13 of 23 functions match; the
others differ in register assignment (mostly in the bit reader) and in the
copies of `mpvhdec_RecoverSj` inlined into its callers, so the unit stays
`NonMatching`.

## CRI MPV library management unit (movieD)

`src/movieD/cri/mpvlib.c` owns movieD `.text 0x1A94C--0x1BE48`, the version
string, the default conditions and the `mpvlib_siz_*` sizes in `.rodata
0xC58--0xD00` and `.bss 0x4F40--0x53B8`. It initializes the MPV library over
the caller's work area (a pool of 0x2000-byte handles followed by the decoder
work area that may be locked in the data cache), builds the 0-255 clip table,
creates and destroys handles and holds the decoding conditions. The PS2 build
carries the same unmangled function names in the reverse of the GameCube
order (its `MPV_MoveChunk` has no GameCube code) and the `mpvlib_use_lc`,
`mpv_clip_0_255_tbl`, `mpv_clip_0_255_base`, `mpvlib_cond_dfl`,
`mpvlib_iix`, `mpvlib_oix` and `mpvlib_siz_*` object names (CORROBORATED;
the places of the unreferenced `mpvlib_iix` and `mpvlib_oix` words are a
HYPOTHESIS). The
error codes, sizes and offsets are VERIFIED from the retail code; the other
object names and `fn_17_1ACE8` (GameCube only) are inferred or keep address
names. The two motion compensation functions at `0x1BE48` and `0x1BF78` are
reached through the decoder function tables and belong to the next unit. It is
C for the same reason as the CRI Sofdec units. The cache operations use inline
assembly: `dcbi` and `dcbz_l` have no intrinsic in the configured compiler,
and HID2 is read through `r0` into a stack variable as the retail code does.
22 of 26 functions match. `mpvlib_InitClip0255` and the copy inlined into
`mpvlib_InitClip` keep the `li r0, 0; cmpwi r0, N` guards in front of their
constant loops, which `-opt nopropagation` reproduces, but that option breaks
the folded size checks of `mpvlib_ChkFatal`; `mpvlib_InitWork` and
`MPV_Destroy` differ only in register assignment and scheduling. The unit
stays `NonMatching`.

## CRI Sofdec MPEG video transfer unit (movieD)

`src/movieD/cri/sfmpv.c` owns movieD `.text 0x3A270--0x41164`, the
`SFD_tr_vd_mpv` transfer table, the rounded frame rates and the two
drop-frame time code tables in `.rodata 0x10C0--0x1160`, and `.bss
0x9768--0x1B7F8` (the decoder parameters set by `SFD_SetMpvPara` and the
decoder library work area). It is the video transfer module: it scans the
video ring buffer for MPEG delimiters, decodes headers and pictures through
the GameCube MPV decoder, skips late, defective or unwanted pictures,
rebuilds time codes from PTS or from the previous picture, splits the frame
buffer area into frames and hands decoded frames to the output side. The PS2
build carries the same unmangled function names in this order (its
`sfmpv_ChangePicUd`, `sfmpv_CopyPicUsrInf`, `sfmpv_PeekNextPicUd` and
`sfmpv_GetVfrmDataFromFrmInf` have no GameCube code), the
`sfmpv_fps_round`, `sfmpv_conv_29_97` and `sfmpv_conv_59_94` object names,
and relocations that name the same callees. The two empty functions called by
`mwPlyAttachM2v` and `mwPlyDetachM2v` keep address names (UNKNOWN). It is C
for the same reason as the other CRI Sofdec units. 46 of 100 functions match.
Several functions keep pointer locals (`addi rX, sfd, offset`) and unfolded
constant compares that the configured compiler folds, the same gap as
`sfmps_ChkFatal`. `SFMPV_ExecServer` and `SFMPV_GetRead` call
`sfmpv_ExecServerSub` and `sfmpv_SetFrmInf`, which this source inlines; an
explicit `-inline level=` option reproduces both calls (HYPOTHESIS for the
cause) but changes `sftst.c` away from its retail code, so it is not used. The
other differences are register assignment, scheduling and the unrolled frame
count loop of `sfmpv_ChkBufSiz`, so the unit stays `NonMatching`.

## CRI Sofdec MPEG video frame pool unit (movieD)

`src/movieD/cri/sfmpvf.c` owns movieD `.text 0x41164--0x415E0`: the frame
pool of the MPEG video transfer module, which allocates decoded picture
frames, moves them through the standby, reference and drawing states, and
picks the next frame to present in time order (`SFMPVF_HoldFrm`,
`SFMPVF_IsNextFrmReady`). The PS2 build carries the same unmangled function
names in this order; its `SFMPVF_SearchFrmObj` and `SFMPVF_SearchVfrmData`
have no GameCube code. The retail callers in the video transfer and playback
units call the frame count, readiness and termination functions at these
addresses. It is C for the same reason as the other CRI Sofdec units. All 13
functions match; `sfmpvf_IsChkFirst` is inlined into every caller and is kept
by the movieD `force_active` list.

## CRI Sofdec concatenated playback unit (movieD)

`src/movieD/cri/sfcon.c` owns movieD `.text 0x3417C--0x345BC`: the
concatenated-playback switch (`SFD_SetConcatPlay`), the end-code skip tests,
the ring of total times at file boundaries (`SFCON_UpdateConcatTime`,
`SFD_GetTimePerFile`) and the ring of total audio samples. The PS2 build
carries the same eight unmangled function names in this order and relocations
that name the same callees. It is C for the same reason as the other CRI
Sofdec units. All eight functions match.

## CRI Sofdec creation analysis unit (movieD)

`src/movieD/cri/sfcre.c` owns movieD `.text 0x345BC--0x35B60`, its lookup
tables in `.rodata 0xE90--0xFE8` (picture rates, MPEG audio channels, rates,
bit rates and frame sizes) and `.bss 0x6A78--0x7B18` (the last MPEG audio
header, a header record and a stream copy). It inspects the start of a stream
before a handle is created and reports its kind and parameters
(`SFD_AnalyCreInf`). The PS2 build carries the same 19 unmangled function
names in this order, the `sfcre_*` table and `sfcre_aauhdr` object names, and
relocations that name the `SFD_tr_*` transfer tables it stores. It is C for
the same reason as the other CRI Sofdec units. 15 of 19 functions match; the
others differ in register assignment, so the unit stays `NonMatching`.

## CRI Sofdec file header unit (movieD)

`src/movieD/cri/sfhds.c` owns movieD `.text 0x35B60--0x36D60` and the static
SFH work area in `.bss 0x7B18--0x7D20`. It finds the Sofdec header in the
first private stream 2 packet, keeps a copy in the handle, and decodes it
through the SFH library into the handle's header record. The PS2 build carries
the same 26 unmangled function names in this order and relocations that name
the SFH callees; the PS2 build calls `sfhds_CallN`, `sfhds_CallS` and
`sfhds_AnlyUsedStmid` where this build inlines them. It is C for the same
reason as the other CRI Sofdec units. 25 of 26 functions match;
`SFHDS_SetHdr` differs only in saved-register assignment, so the unit stays
`NonMatching`.

## CRI Sofdec SFLIB library unit (movieD)

`src/movieD/cri/sflib.c` owns movieD `.text 0x36D60--0x374A4`, the version
string in `.rodata 0xFE8--0x1040` and `.bss 0x7D20--0x7F50` (the handle size,
the last checked handle, the version pointer and `SFLIB_libwork`). It holds
library initialisation and shutdown (`SFD_Init`, `SFD_Finish`), handle
validation (`SFLIB_CheckHn`), error recording and callbacks (`SFLIB_SetErr`,
`SFD_SetErrFn`, `SFD_GetErrInf`) and the critical-section wrappers. The PS2
build carries the same 22 unmangled function names in this order, the
`sfd_hn_last`, `sflib_sizeof_sfdhn`, `SFLIB_libwork` and `SFLIB_version_str`
objects, and relocations that name the callees. It is C for the same reason as
the other CRI Sofdec units. All 22 functions match; helpers that are only
inlined are kept through `force_active`. `SFD_Init` addresses the pooled
`.bss` through the section symbol (mwcc data pooling), which the split retail
object names `sflib_sizeof_sfdhn`.

## CRI Sofdec pause and speed unit (movieD)

`src/movieD/cri/sfpl2.c` owns movieD `.text 0x415E0--0x41BFC`: pause and
resume (`SFD_Pause`, `SFD_GetPaStat`, `SFPL2_Pause` and the `sfpl2_*`
helpers), standby start (`SFD_Standby`, `SFPL2_Standby`), playback speed and
the audio and video channel setters. The PS2 build carries the same 10
unmangled names in this order, and its relocations name the callees
(`SFLIB_CheckHn`, `SFLIB_SetErr`, `SFTIM_Pause`, `SFTIM_SetSpeed`,
`SFAOAP_SetSpeed`, `SFTRN_CallTrtTrif`, `SFSET_SetCond`). It is C for the same
reason as the other CRI Sofdec units. All 10 functions match; the two helpers
that are only inlined are kept through `force_active`.

## CRI Sofdec playback control unit (movieD)

`src/movieD/cri/sfply.c` owns movieD `.text 0x41BFC--0x4581C`, the
`SFPLY_cond_dfl` table in `.rodata 0x1160--0x12F8` and the jump table of
`sfply_ExecOne` in `.data 0x24368--0x24388`. It holds handle creation, start,
stop and destruction, the per-handle server state machine and the library
default conditions (`SFD_Create`, `SFD_Start`, `SFD_Stop`, `SFD_Destroy`,
`SFD_ExecServer`, `SFPLY_*` and the `sfply_*` helpers). The PS2 build carries
the same 63 unmangled names in this order, the 404-byte `SFPLY_cond_dfl`
object, and relocations that name the callees. It is C for the same reason as
the other CRI Sofdec units. The unit stays `NonMatching`: 54 of 63 functions
match; the source header lists the open differences, which come from
automatic inlining decisions.

## CRI Sofdec PTS queue unit (movieD)

`src/movieD/cri/sfpts.c` owns movieD `.text 0x4581C--0x45DCC`: the
presentation-time-stamp ring queues kept per transfer buffer
(`SFPTS_InitPtsQue`, `SFD_SetVideoPts`, `SFPTS_WritePtsQue`,
`SFPTS_ReadPtsQue` and the `sfpts_*` helpers). The PS2 build carries the same
8 unmangled names in this order, and its relocations name the callees
(`SFLIB_CheckHn`, `SFLIB_SetErr`, `memset`). It is C for the same reason as
the other CRI Sofdec units. The unit stays `NonMatching`: 6 of 8 functions
match; the source header lists the open differences.

## CRI Sofdec seek unit (movieD)

`src/movieD/cri/sfsee.c` owns movieD `.text 0x45DCC--0x472E0`: the head
analysis that finds a stream's byte rate, the file size, total time and byte
rate setters, and the time/position conversions used for seeking (`SFD_*`,
`SFSEE_*` and `sfsee_*`). The PS2 build carries the same 31 unmangled names
in this order, and its relocations name the callees (`SFCON_IsEndcodeSkip`,
`SFHDS_InitFhd`, `SFHDS_GetMuxVerNum`, `SFPL2_Standby`, `SFPLY_Stop`,
`SFSET_GetCond`, `SFSET_SetCond`, `SFTIM_InitTtu`, `SFTRN_CallTrSetup`,
`SFTRN_IsSetup`, `UTY_MemsetDword`, `UTY_MulDiv`). It is C for the same
reason as the other CRI Sofdec units and is built with `-opt nocse`. The unit
stays `NonMatching`: 25 of 31 functions match; the source header lists the
open differences.

## CRI Sofdec settings unit (movieD)

`src/movieD/cri/sfset.c` owns movieD `.text 0x472E0--0x47CBC`: the handle
and library playback conditions (`SFD_SetCond`, `SFD_GetCond`,
`SFSET_SetCond`, `SFSET_GetCond` and the `sfset_*` helpers) and the
information queries of the SFD API (`SFD_GetSvrStat`, `SFD_GetHnStat`,
`SFD_GetMvInf`, `SFD_GetPlyInf`, `SFD_GetTmrInf`, `SFD_GetTrHn`,
`SFSET_GetTrHn`, `SFD_GetSofdecHeader`). The PS2 build carries the same 15
unmangled names in this order, and its relocations name the callees
(`SFLIB_CheckHn`, `SFLIB_SetErr`, `SFPLY_DecideSvrStat`, `SFTRN_IsSetup`).
It is C for the same reason as the other CRI Sofdec units. All 15 functions
match.

## CRI Sofdec time manager unit (movieD)

`src/movieD/cri/sftim.c` owns movieD `.text 0x47CBC--0x4A2AC`, `.rodata
0x12F8--0x1378` and `.bss 0x1B7F8--0x1B808`: the `SFTIM_*`/`sftim_*` time
manager and the `SFD_*` time API of a Sofdec handle, the `SFTIM_prate`
picture-rate table, the local `sftim_tc2time` time-code conversion table and
the `sftim_*` start-sample variables. The PS2 build carries the same 63
unmangled function names in this order and the data names, and its
relocations name the callees (`SFLIB_LockCs`, `SFLIB_UnlockCs`,
`SFSET_GetCond`, `UTY_CmpTime`, `UTY_MulDiv`). It is C for the same reason
as the other CRI Sofdec units. The unit stays `NonMatching`: 48 of 63
functions match; the source header lists the open differences.

## CRI Sofdec transfer manager unit (movieD)

`src/movieD/cri/sftrn.c` owns movieD `.text 0x4A2AC--0x4ABD0`: the
`SFTRN_*`/`sftrn_*` transfer manager, which initializes the transfer modules,
connects the handle's transfers and buffers and dispatches calls through each
module's interface. The PS2 build carries the same 23 unmangled function
names in this order, and its relocations name the callees (`SFLIB_SetErr`,
`SFSET_SetCond`). It is C for the same reason as the other CRI Sofdec units.
All 23 functions match; the helpers that only appear inlined are kept by the
movieD `force_active` list.

## CRI Sofdec user-data output transfer unit (movieD)

`src/movieD/cri/sfuo.c` owns movieD `.text 0x4ABD0--0x4B0A0` and `.rodata
0x1378--0x13B0`: `SFD_SetSystemUsrSj`, `SFD_SetUsrSj`, the
`SFUO_*`/`sfuo_*` user-data output transfer module and its `SFD_tr_uo`
interface table. The PS2 build carries the same 24 unmangled function names
in this order and the table name, and its relocations name the callees. It
is C for the same reason as the other CRI Sofdec units. The unit stays
`NonMatching`: 23 of 24 functions match, and `SFUO_Create` differs by
a saved-register swap in its inlined copy of `sfuo_InitInf`.

## CRI Sofdec video-output transfer unit (movieD)

`src/movieD/cri/sfvom.c` owns movieD `.text 0x4B0A0--0x4B444` and `.rodata
0x13B0--0x13E8`: the `SFVOM_*`/`sfvom_*` manual video-output transfer module
and its `SFD_tr_vo_manu` interface table. The PS2 build carries the same 19
unmangled function names and the table name, and its relocations name the
callees. It is C for the same reason as the other CRI Sofdec units. The unit
is `Matching`; the five helpers that are only inlined are kept in the
movieD `force_active` list.

## CRI Sofdec timer statistics unit (movieD)

`src/movieD/cri/sftmr.c` owns movieD `.text 0x4B444--0x4B508`:
`SFTMR_InitTsum` and `SFTMR_AddTsum`, whose unmangled names the PS2 build
carries. It is C for the same reason as the other CRI Sofdec units, and its
two functions repeat `UTY_InitTsum`/`UTY_AddTsum` from `utytmr.c`. The unit
is `Matching`.

## CRI Sofdec time-stamp tester unit (movieD)

`src/movieD/cri/sftst.c` owns movieD `.text 0x4B508--0x4C828`, `.rodata
0x13E8--0x1590` and `.bss 0x1B808--0x1B820`: the `SFTST_*` output-time
adjuster and its `sftst_*`/`SFDEB_InitTst` debug-log helpers. It is C for
the same reason as the other CRI Sofdec units (CRI C middleware; the PS2
build carries the same 18 unmangled names, the four `sftst_debout_*`
globals and `sftst_last`). It is built with `GC/1.3.2r`, like
`game/cri/adx_dcd.c`, because plain 1.3.2 pools the unit's `.rodata`
addresses. The unit stays `NonMatching`: 17 of 18 functions match and
`SFTST_Calc` differs in register allocation only.

## CRI Sofdec stream-header unit (movieD)

`src/movieD/cri/sfh.c` owns movieD `.text 0x4C828--0x4FC4C`, `.rodata
0x1590--0x1628`, `.data 0x24388--0x243D0` and `.bss 0x1B820--0x1B838`: the
`SFH_*` parser of the 0x800-byte SFD stream header and its helpers. It is C
for the same reason as the other CRI Sofdec units (CRI C middleware; the PS2
build carries the same 60 unmangled names in the reverse order). The unit
stays `NonMatching`: 52 of 60 functions are word-exact, and the remaining
differences (a 32-bit byte swap the compiler turns into `stwbrx`, and one
reused load) are listed in the source.

## CRI utility units (movieD)

`src/movieD/cri/utytime.c` (`.text 0x4FC4C--0x4FCD4`, `.rodata
0x1628--0x1630`), `utymem.c` (`.text 0x4FCD4--0x4FE10`), `utymdiv.c` (`.text
0x4FE10--0x4FF74`, `.rodata 0x1630--0x1640`), `utytmr.c` (`.text
0x4FF74--0x501D4`, `.bss 0x1B838--0x1B848`) and `utygqr.c` (`.text
0x501D4--0x5023C`) hold the CRI `UTY_*` helpers: time comparison, word copy
and fill, mul-div, the time-base timer with its running sums, and a GC-only
save/restore of GQR2..GQR7. They are C for the same reason as the CRI Sofdec
units (CRI C middleware; the PS2 build carries the same unmangled `UTY_*`
names). The PS2 build keeps the first four groups in separate places; a
boundary between `UTY_CmpTime` and `UTY_MulDivRound` is verified by their two
copies of the int-to-double constant, and `utygqr.c` is separate because
CodeWarrior emits its asm functions before deferred C functions, so they
could not follow the timer functions in one unit. The other boundaries and
all five file names are hypotheses. All five units are `Matching`.

## CRI Sofdec frame unit (movieD)

`src/movieD/cri/mwsffrm.c` owns movieD `.text 0x5023C--0x5157C` and
`.rodata 0x1640--0x1808`: frame retrieval and release (`mwPlyGetCurFrm`,
`mwPlyRelCurFrm`), frame-information conversion between the SFD and MWSFD
records, picture user data and colour-adjustment checks. It is C for the same
reason as the other CRI Sofdec units: CRI shipped the middleware as a C
library, its symbols are unmangled, and the PS2 build carries the same
unmangled names in the reverse order (`-inline deferred`). Language evidence
is CORROBORATED by the PS2 symbol table; the unit stays `NonMatching` until its
two remaining functions are exact.

## CRI Sofdec library unit (movieD)

`src/movieD/cri/mwsflib.c` owns movieD `.text 0x57E84--0x5865C`,
`.rodata 0x2798--0x29A8` and `.bss 0x1BAA0--0x1CD20`: library init and finish
(`mwPlyInitSfdFx`, `mwPlyFinishSfdFx`), the SFD error callback, the library
work area and its accessors. It is C for the same reason as the other CRI
Sofdec units: CRI shipped the middleware as a C library, its symbols are
unmangled, and the PS2 build carries the same unmangled function and data
names in the reverse order (`-inline deferred`). Language evidence is
CORROBORATED by the PS2 symbol table. The unit is `Matching`.

## CRI Sofdec playback-control unit (movieD)

`src/movieD/cri/mwsfd_ply.c` owns movieD `.text 0x5865C--0x59804` and
`.rodata 0x29A8--0x2C40`: the Sofdec start, stop and pause entry points
(`mwSfdStartSj`, `mwSfdStartMem`, `mwSfdStartFname`, `mwSfdStop`,
`mwSfdPause`, `mwPlyStartAfs`) and their helpers. It is C for the same reason
as the other CRI Sofdec units: CRI shipped the middleware as a C library, its
symbols are unmangled, and the PS2 build carries the same unmangled names in
the reverse order (`-inline deferred`). Language evidence is CORROBORATED by
the PS2 symbol table; the unit stays `NonMatching` until its two remaining
functions are exact.

## CRI Sofdec decode-server unit (movieD)

`movieD/cri/mwsfsvr.c` (`.text` 0x5ACFC-0x5C0B0, `.rodata` 0x3250-0x3338 of
movieD) holds the Sofdec decode server: `MWSFSVR_*` thread procedures, the
server-border flags and the per-handle `mwSfdExecDecSvrHndl` state machine. It
is a reviewed C boundary for the same reasons as the player API unit above and
uses `-inline deferred` because its 37 GameCube functions are the exact reverse
of the PS2 order of the same names, and the GameCube bodies inline helpers that
the PS2 order defines later (`MWSFSVR_GetHnMwplySvrFlg`,
`MWSFSVR_CheckForceSvrBdr`, `mwlSfdExecDecSvrPrep`). The unit stays
`NonMatching`: 28 of 37 functions are word-exact in the build, eight more
differ only in pooled-string offsets, and those offsets and `mwsfd_ExecSvrHndl`
come from one inline decision that retail does not make (see the unit comment).

### CRI Sofdec sound-stream unit (movieD)

`movieD/cri/mwsst.c` (`.text` 0x5C0B0-0x5CC3C, `.rodata` 0x3338-0x33B8 and the
8-byte `mwsstmng` manager at `.data` 0x24528) wraps the SST decoder interface
table (`MWSST_*`) and the SST work-size helpers. It is a reviewed C boundary
like the other Sofdec units and uses `-inline deferred`: its 27 GameCube
functions are the exact reverse of the PS2 order (the GameCube build lacks the
PS2 `mwPlySetDolbyDigitalCh`), and every wrapper inlines `MWSST_IsEnable` and
`MWSST_GetIfTbl`, which the PS2 order defines last. The unit is `Matching`:
all 27 functions, the string pool and `mwsstmng` link back to the retail
`movieD.rel`. The 21 functions that nothing references after inlining are
listed under `force_active` so that the linker keeps them.

### Complete matrix.cpp reconstruction (2026-10-06)

A local PS2 `SLES_519.50` DWARF query with `stdump` identifies `matrix.cpp`
as `C_PLUS_PLUS`, with the sixteen functions from `ProjectScreen` through
`InitMatrix`, `pCurrentMatrix`, `MatrixStack[64]`, and `AxisX/Y/Z`. The
GameCube independently has the same ordered API at `0x8001EED8–0x8001F4E8`:
point/vector transformations and matrix inversion call the corresponding
RenderWare operations, the three rotations use their own axis vectors, and
the stack operations advance or retreat by the 64-byte matrix size. Shared
stack storage and constants establish the enclosing unit; the exception
records corroborate function ranges rather than proving the file boundary.

The unit is native C++ with recovered C++ function linkage. Existing callers
retain their ABI and use the recovered linker names; the signal lifecycle
postprocessor's three axis relocation names receive the same mechanical
rename. Its transformation logic and instruction hashes are unchanged.
The canonical API and matrix/vector layouts are declared in
`include/game/matrix.h`. Camera field names in this unit are descriptive;
only the GameCube-accessed offsets are represented. Original statement
spelling and the identity-assignment expansion are reconstruction inferences.

The 4-byte tails after `AxisZ` and `pCurrentMatrix` are linker alignment,
not members of those objects. No padding object, assembly implementation,
new global compiler override, or matrix postprocessor is used. The compiler uses
the established game release settings with exceptions on and scheduling/
peephole optimization off; ordinary auto inlining suffices.

Verification against upstream `ba1a6be`:

- All 16 functions and all seven allocated sections report 100% in objdiff:
  1,552 code bytes and 4,312 data bytes including exception metadata and BSS.
- Independent ELF comparison confirms section bytes, types, sizes and
  alignments, 21 named global exports and all 104 normalized relocations.
  The compiler marks `.sdata2` writable while the reconstructed target
  metadata marks it read-only; this conventional object flag difference
  does not change any bytes or the final link. This is not a claim of
  byte-identical ELF files. Compiler-generated constant labels also differ.
- G9SE8P release `all_source`, full link, progress and report generation pass;
  all eighteen DOL/REL hashes match. PAL and Japanese releases are not
  configured targets, and PS2 is an evidence source only.
- All 54 checker tests and both language/postprocessor policy checks pass.
  Every retained unit preserves matched code, data and function counts.
  The raw report comparison flags vacuous percentages on two deleted
  anonymous fragment entries; their contents are now in the complete unit.

This establishes source and binary matching, not runtime or hardware validation.

## message.cpp

The European PS2 debug metadata identifies `message.cpp` as C++ and gives the
`MESSAGE` class, font members, constructor/destructor and language-change APIs.
The GameCube member offsets, font paths, table lookup and call relationships
independently correlate the nine surviving functions at `0x800CE010`–`0x800CF070`.
The next function operates on an unrelated interpolation structure. GameCube's
`DisplayMessage` has two additional floating-point offset arguments; the PS2
signature is not substituted for this platform's ABI.

The source groups construction, destruction, font loading/release, rendering,
conversion and language-change entry points. Default `-inline auto` emits them
in source order and leaves the destructor out of the language-change paths.
`-inline deferred` reverses their emission into the observed GameCube order
and reproduces the inlined destructor/release loops and their exception records.
This is a caller/callee and exception-handling requirement, not just a function
permutation. Separate multiply/add instructions and the full-width comparison
result in the rendering code establish `-fp_contract off` and `-bool off`.

All nine surviving functions, exception records, relocation targets and owned
data now match natively in objdiff. `setupBBox` is an ordinary method whose
call is inlined and whose unused out-of-line body is stripped at link time;
retaining its definition also reproduces the original floating-point constant
order. Explicitly marking it inline instead places the constructor's height
constant before the bounding-box constants.

The language-change allocation uses global `operator new`. The existing subtitle
constructor mapping already identified the same allocation entry point, paired
with global `operator delete` and using the RenderWare allocator callback. Its
canonical name is now `__nw__FUl`; keeping a provisional class-specific wrapper
introduced an extra temporary register move. Existing callers and metadata
renames follow the canonical global symbol. No instruction post-processor is
used for message.cpp.

Validation for message.cpp: the native G9SE8P all-source build passes, including
the main DOL and all seventeen REL hashes. The object audit matches all eight
owned sections and 141 normalized relocations after excluding the 32-byte
`setupBBox` body that the linker map explicitly marks UNUSED. All 55 language,
post-processor and ELF metadata regression tests pass. This is compilation and
binary verification; no runtime or hardware validation was performed.

## calc_colli.cpp (complete matching unit)

European PS2 DWARF identifies `calc_colli.cpp` as `C_PLUS_PLUS`, with named
point/line-distance, coplanar-segment and triangle-intersection functions.
The metadata was inspected locally with CCC v2.2 (`c025ca94735d75cd366b29a10f924010ce43353d`).
The GameCube argument layouts, projection arithmetic, region classification,
call relationships and function order independently correlate those identities.
The two triangle-intersection helpers are file-local in the PS2 metadata.
This does not establish identical platform implementations.

The GameCube unit owns eight surviving functions at
`0x800D1408`–`0x800D2ED4`, exception records at `0x80008B78`–`0x80008BB0`,
exception indexes at `0x8000F214`–`0x8000F268`, the seven-entry switch table at
`0x802558D0`–`0x802558EC`, and constants at `0x8042DFD0`–`0x8042DFE8`.
The succeeding moving-collision functions begin a separate pool with duplicate
threshold/zero/one values. PS2's succeeding `calc_movcolli.cpp` source marker
corroborates that boundary; the GameCube boundary remains an inference.

All eight functions have C++ bodies. The two point/vector helpers identified
in PS2 are inlined into the GameCube sphere routine. Its seven cases distinguish
face, three edge and three vertex contacts. Observed degenerate-input loops,
null-output behavior, comparison direction and calls are preserved. The local
`VectorComponents` storage view is a reconstruction aid for retained vector
writes and pointer comparisons, not a recovered original type name.

The unit retains its scoped `-inline deferred,noauto` configuration. Reversed
source definitions reproduce the native function order, while `noauto` keeps
the private triangle calls and explicit inline point/vector helpers expand into
the sphere routine. Opaque named epsilon/one declarations preserve observed
loads. Literal zero uses share a single compiler-owned atom.

The point-to-line routine now uses named component caches to reproduce the
GameCube register lifetimes. The coplanar routine preserves fresh component
loads; the sphere helper uses a vector local and component assignments matching
the native lifetimes. Platform-local temporaries are reconstructed from GameCube
instructions, not claimed to be identical to PS2 locals.

All eight native instruction streams match: 6,860 code bytes, 28 data bytes,
56 exception-table bytes and 84 exception-index bytes. The remaining compiler
pool difference is a permutation of three existing scalar atoms within 24 bytes.
The guarded data-only transform described in
[the constant-order evidence](calc-colli-constant-order.md) preserves every
instruction and relocation record; all 77 resolved relocation destinations match
after it. No instruction patching or assembly substitute is used. `Matching`
links the reconstructed object. Full supported build, final hash and regression
test results are recorded in the whole-unit PR; these do not establish runtime
or physical-console validation.

## calc_movcolli.cpp

The complete GameCube moving-collision unit is `0x800D2ED4`–`0x800D52AC`: three
functions, 9,176 retail text bytes, 16 exception-table bytes, 24 exception-index
bytes and 32 small-constant bytes. PS2 symbolic metadata identifies the C++
`calc_movcolli.cpp` source, `ENUM_CL_MOVING` and the three signatures. The
GameCube triangle routine calls the segment routine, which calls the point
routine five times; the following unit is the independently identified
`Expand2` decompressor. The preceding collision unit has a separate constant
pool, supporting both boundaries.

All three bodies are reconstructed in C++ with typed vectors and collision
results. The GameCube point routine is exactly `return CL_MOVING_NONE`; its
call sites remain present. The other platform's nontrivial point routine is
not imported. SDK callees were checked in GameCube: `0x801991B4` computes vector
length without writing the vector, and `0x80199248` accepts and returns a float
for the reciprocal-square-root lookup.

The initial control-flow recovery used m2c commit
`708d2d2cb2698f091a92492b328f73b24209f72d` against GameCube assembly only.
Condition-register aliases were normalized in analysis input, vector stack
regions were supplied as typed analysis context, and inferred scalar access to
the first vector component was corrected to `.x`. Those analysis-only stack
layouts are not emitted as source padding. Correlated vector names describe
the triangle edges, cross product, projection and contact state. Remaining
scalar temporaries and control-flow labels await refinement.

Local vector writes use the same separate component-store view as the adjacent
collision reconstruction, preserving the stores observed in retail. Eight
segment square-root results use volatile float storage to retain the observed
single-precision rounding and store/reload sequence. Scalar copies of local
vector components and input fields were removed where their uses precede calls
or writes that could change them. The triangle retains separate success and
fallback returns where retail does; combining those returns changes register
allocation across the routine.
The triangle plane dot product is evaluated before the reciprocal-square-root
call, as in GameCube. These are reconstruction choices, not claims about the
original spelling or qualifiers.
The projection coefficient is expressed at its vector uses, reproducing the
retail normal-component load before the multiply/negate sequence. Descriptive
names for the Y bounds, plane distances and projection rates describe their
GameCube computations; they do not assert original source spelling.

The complete unit now matches directly from C++: the triangle routine is 4,928
bytes, the segment routine is 4,240 bytes, and the point routine is eight bytes.
All 9,176 text bytes, 32 constant bytes, 16 exception-table bytes, 24
exception-index bytes and 103 normalized relocations match the target object.
No object postprocessor, instruction patcher or inline assembly is used.

The triangle retains the lifetimes of the signed plane distance and projection
scale together, captures reused edge components, and keeps separate coefficient
caches for distinct branch loads. The segment uses its local vectors directly
instead of redundant scalar copies; its projection state retains the reused X
component, scale and dot product. Captures on both operands of the X and Y
products preserve the native evaluation order. These are source reconstruction
choices supported by the complete GameCube object, not claims about original
local spelling. Existing compiler settings remain unchanged: automatic inlining,
no scheduling/peephole optimization, no floating-point contraction, and no data
pooling. Common-subexpression suppression preserves repeated input-field and
threshold reads in both larger routines.

Validation covers G9SE8P, the sole supported target: the all-source build,
release link and report, all 204 regression tests, the language-policy check,
65 postprocessor checks, and all 18 DOL/REL hashes. This unit is linked from
the reconstructed source.
PAL, Japan and PS2 have no configured build targets; compilation and matching
do not establish physical-hardware or runtime validation.

### miscs.cpp complete reconstruction

`game/miscs.cpp` is a complete eleven-function C++ reconstruction. Local European PS2 (`SLES_519.50`) CCC 2.2 metadata identifies
`miscs.cpp` as C++ and supplies the correlated sine initialization, segment
projection, projectile velocity, drawing, and angle-helper sequence. The
GameCube boundary is inferred from that sequence and shared sine-table/data
references, not from individual exception records.

The former address-named sine initializer, segment-distance, and XZ-scale
fragments are consolidated into this unit. The sine table is one 65,536-float
array; references to former internal labels become offsets within that array.
The initializer's split-object postprocessor is no longer scheduled.

Deferred inlining with reversed external definitions reproduces the observed
GameCube function order. Ordinary automatic inlining emits the drawing function
after the later angle helpers instead. With numeric constants restored, all
eleven functions have the target instruction bytes. A bounded compiler-atom
normalizer permutes six existing scalar atoms and rebases their symbols to
resolve the 64-byte constant-pool order. All instructions and relocation records
remain unchanged. The lost source/compiler choice behind the scalar ordering
remains explicit in [the normalization evidence](miscs-constant-order.md).


The correlated API names now use C++ linkage and shared declarations in
`include/game/miscs.h`. The segment-distance interface takes four vector
pointers; two existing nonmatching stage-11 callers no longer treat an incidental
floating-point register value as a fifth argument. The three replaced fragments
and their obsolete initializer postprocessor are removed. Independent exact
section and relocation checks now include the constant pool without a
permutation exception. Native supported-matrix validation is recorded in the
normalization evidence; compilation does not establish runtime validation.

### calc.cpp reconstruction

The eight-function `game/calc.cpp` reconstruction is C++, based on correlated
PS2 `calc.cpp` metadata and C++ signatures for the interpolation, angle, and
matrix-rotation routines. The GameCube unit boundary is inferred from that
sequence and its shared constants. All eight functions now match directly.
`GetRotYXZ` uses scoped `optimization_level 1`, reset immediately afterward,
to reproduce the sine/cosine register allocation. The setting is a reconstruction
choice, not evidence of a historical source pragma. No instruction normalizer
is used.

Deferred inlining and reversed source definitions reproduce the GameCube
function order and exception tables. A real, referenced zero constant is defined
after the functions to preserve its leading position before the compiler's
conversion bias and angle scale. The 20-byte constant pool is exact; it is not
synthetic padding. No assembly implementation or layout normalizer is used.

The public declarations live in `include/game/calc.h`. The BlinkLight caller now
uses the evidenced integer output pointers and integer angle storage rather
than declaring the rotation routine's outputs as floats. The downstream particle
factory receives that storage through an opaque pointer pending reconstruction
of its interface.

The ordinary-inline comparison emits `GetRotXYZ` first and `InterDivPosF` last;
deferred mode gives the target's opposite order. Independent ELF validation
finds exact export offsets/sizes, 56 bytes of exception data, 84 bytes of
exception indices, the 20-byte constant pool and all 85 normalized relocations.
All 2,304 text bytes now match directly. The compiler comparison and supported
build verification are recorded in [calc-register-evidence.md](calc-register-evidence.md).

## locateTable.cpp

European PS2 debug metadata identifies `locateTable.cpp` as C++ and supplies
the five function names and locator/timer record layouts. GameCube's contiguous
five-function range at `0x800A2090`–`0x800A23CC` independently correlates through
stage lookup, team selection and timer callback access. Table lengths and values
come from GameCube: the other platform's counts are not substituted.

The unit owns 828 bytes of code, 12,536 bytes of initialized locator/timer data
and 112 bytes of demo locator BSS. The spurious interior symbol at `0x80252411`
is folded into the complete two-player locator array beginning at `0x8025240C`.
Private views of external action, mode and team state describe only accessed
prefixes and are never allocated as complete objects. The multiplayer search
preserves the original stage index lifetime across teams.

Default automatic inlining and `-pooldata off` reproduce the separate table
addresses. All five functions, seven data definitions, section bytes and 43
normalized relocations match without instruction post-processing, assembly,
unused helper bodies or synthetic padding.

Validation: the supported G9SE8P all-source build and native link pass, as do
the main DOL and seventeen REL hashes, all 55 regression tests and both policy
checks. The existing Peripheral demo loader now refers to the canonical table
symbol. PAL, Japan and PS2 are not configured build targets. No runtime or
physical-hardware validation was performed.

## gParam.cpp

European PS2 debug metadata identifies `gParam.cpp` as C++ and names the
parameter classes, static fields and game-state APIs. GameCube's 27 contiguous
functions at `0x800663D0`–`0x80067050` independently correlate victory counts,
timers, team/member scores, challenge counts, rings and checkpoint state. The
preceding thunk/stubs and following player-state method are outside this unit.
GameCube has additional saved-time methods and initialization behavior; their
descriptive names are inferred from this platform's code.

The unit preserves double clamping through inlined setters, ring threshold
rewards, trigger-dependent SFA updates, and checkpoint time restoration only
in single-player mode. Its checkpoint getter tests the angle output pointer
before writing either output, including the position: this retail quirk is
retained. The seconds helper loops on underflow but carries overflow only once.
The stage-24 three-byte saved timer remains under its address-based symbol.
External object declarations describe accessed prefixes only and are never
allocated here; shared static-state helpers do not assume a class hierarchy.

Deferred inlining with reverse function definitions reproduces the 27 exported
functions in retail order and inlines the victory, score and ring setters into
their callers. Default automatic inlining leaves calls and extra exception
records, producing 3,016 instead of 3,200 text bytes. This caller/callee evidence
justifies the scoped deferred policy entry. `-pooldata off` retains independent
static-state addresses. No assembly, instruction patcher or synthetic padding
is used.

The exact object comparison covers all 3,200 text bytes, 24 exception-table
bytes, 36 exception-index bytes, 140 BSS bytes, 24 constant-pool bytes and 191
normalized relocations. The native small BSS has 23 bytes plus one trailing
link-alignment byte in the reference; every named data object's offset and size
matches. The compiler's writable `.sdata2` flag differs from the split object's
read-only convention. Corrected symbol extents describe four victory bytes,
three saved-timer bytes and the 16-byte TB array. Existing callers retain their
ABI while referring to the recovered names.

Validation: the sole supported target, G9SE8P, passes the complete all-source
build, progress/report generation and native link. The source object is present
in the main link inputs. The main DOL and all seventeen REL hashes pass, as do
all 55 regression tests and both policy checks. PAL, Japan and PS2 are not
configured build targets. No runtime or physical-hardware testing was performed.


## ONEFILE whole-unit reconstruction (2026-10-06)

Symbolic metadata explicitly identifies `one.cpp` as C++ and names its class,
fields and methods. GameCube callers independently establish a 0x58-byte class,
without the PS2-only stream member. The complete GameCube unit has 25 functions,
including a memory-stream setter and an ARAM resource loader absent from the
available PS2 method inventory. See `one-unit-evidence.md` for boundaries.

Deferred inlining is required by the observed caller/callee relationships.
With default automatic inlining, the whole native text is 9,116 bytes:
`LoadOneFile` is 316 bytes, the constructor 100, destructor 88 and `SetOneFile`
148. These leave nested ownership and loading operations as calls. Deferred
emission produces all 25 retail function sizes and offsets, the exact 9,856-byte
text extent, 192 exception-table bytes and 288 exception-index bytes. In
particular those four functions become the observed 480, 500, 176 and 236 bytes.
Definitions are reversed to reproduce the compiler's deferred emission order.

All 25 bodies now match directly from C++. Reassociating the shared chunk
address as `memBlock + position - 12` recovers the original load order and
register allocation in all seventeen formerly differing bodies.
The ARAM loader's register allocation matches after grouping the aligned size
before the stream and allocated address locals. All 422
normalized relocations agree, and 45 native data bytes agree with the retail
48-byte extent including three trailing alignment bytes. No instruction patches,
assembly implementations or synthetic padding are introduced.

The native G9SE8P main DOL plus all seventeen RELs compile and all eighteen
retail image hashes pass. All-source compilation, progress/report generation,
55 tests, both policies and formatting pass. See `one-unit-evidence.md`; no
runtime or physical-hardware validation was performed.


## Enemy database whole-unit reconstruction (2026-10-07)

Positive C++ compilation-unit and class metadata identifies enemy/e_database.cpp.
All twelve GameCube methods, fourteen-record layout, singleton, extension
strings and exception sections are reconstructed together. Resource ownership
is explicit: Delete releases loaded objects, while the destructor only clears
records. The completed ONEFILE interface supplies archive loading and real C++
construction/destruction. No PS2 instructions were inspected.

All 2,380 text bytes match directly, without a normalizer or deferred-inlining
override. All 67 effective relocations and owned data/exception sections match,
allowing only natural tail alignment in small-data sections. Canonical method,
singleton and array-operator renames are propagated through existing callers.
The G9SE8P main DOL and seventeen RELs compile and pass all eighteen hashes;
55 automated tests and both policies pass. See `e-database-unit-evidence.md`
for boundaries and lifecycle details. No runtime validation is claimed.

### misc.cpp boundary and reconstruction inventory

The next whole-unit reconstruction covers GameCube `0x800D5844`–`0x800D7B18`:
30 functions and 8,916 text bytes. This is `misc.cpp`, distinct from the
following eleven-function `miscs.cpp` draft. Local PS2 symbolic metadata marks
`misc.cpp` as C++ and supplies the ordered camera-position, printing, geometry
and angle API sequence. GameCube's `ClosePositionToCamera` candidate reads the
camera-position global and moves the supplied point toward it; the following
empty spline-display body and relative-point helper support the start boundary.
The existing `miscs.cpp` investigation places sine-table initialization at
`0x800D7B18`, fixing the other boundary. Exception tables span
`0x80008BD0`–`0x80008C68`, and their index spans `0x8000F298`–`0x8000F37C`.
The shared constant range is `0x8042E008`–`0x8042E040`.

The ordered working inventory is below. Names are metadata correlations;
parameter and return types still require checking against each GameCube body.
The two final table lookups are GameCube-specific inventory entries, without
an asserted original source spelling.

| GameCube address | Correlated operation |
| --- | --- |
| `800D5844` | `ClosePositionToCamera` |
| `800D5938` | `DisplayRpSpline` |
| `800D593C` | `RelativeCalcPoint` |
| `800D5A64` | `AdjustPoint` |
| `800D5B8C` | `njPrintColor` |
| `800D5C08` | `njPrint2` |
| `800D5CB0` | `njPrint` |
| `800D5D5C` | `DistanceL2PL` |
| `800D605C` | `DistanceL2L` |
| `800D67D4` | `RoundOff` |
| `800D6818` | `CrossProduct` |
| `800D689C` | `DistancePL2PL`, vector overload |
| `800D6958` | `DistancePL2PL`, line overload |
| `800D6E0C` | `DistanceP2PL`, vector overload |
| `800D6F0C` | `DistanceP2PL`, line overload |
| `800D7044` | `DistanceP2L` |
| `800D71DC` | `Distance2P2P` |
| `800D7218` | `DistanceP2P` |
| `800D72C0` | `SubVectorReturnToVector` |
| `800D72F4` | `AddVectorReturnToVector` |
| `800D7328` | `AdjustFloat` |
| `800D735C` | `GetZYAngleForTheTargetPoint` |
| `800D7564` | `GetFloatMod` |
| `800D75CC` | `VectorAngleOnPlane` |
| `800D7920` | `VectorAngle` |
| `800D7A54` | `DiffAngle` |
| `800D7A80` | `SubAngle` |
| `800D7A94` | `AdjustAngle` |
| `800D7AE4` | cosine-table lookup |
| `800D7B00` | sine-table lookup |

The address-named fragments are not a completed reconstruction of this unit.
In particular, `fn_800D6818.cpp` is not a separate file: its current body lives
in `fn_800D67D4.cpp`, declares a void result and calls the vector-length SDK
function. The metadata identifies `CrossProduct` as returning a float, and the
GameCube sequence preserves the SDK result in `f1` through its epilogue. Its
return contract must be corrected during consolidation. Existing instruction
postprocessors on other fragments must be audited rather than silently carried
into a newly claimed native whole-unit match. No new source matching or build
validation is claimed by this inventory-only update.

The first whole-unit candidate now compiles all 30 bodies in `game/misc.cpp`.
It replaces four address-named source fragments and removes the former
angle-helper instruction patch step and tool. The 28 metadata-backed APIs now use C++ linkage and declarations in
`game/misc.h`; their callers use the corresponding recovered linker names.
The two GameCube-only table lookups retain provisional names. No new instruction postprocessor is introduced.

Initial control-flow recovery used m2c `708d2d2cb2698f091a92492b328f73b24209f72d`
on GameCube assembly. Typed analysis-only stack layouts establish actual vector
and line objects; no analysis padding is emitted in source. The two print
functions use `__builtin_va_info` and a 64-byte formatting buffer rather than
inferred register-save pseudocode. Scalar square-root intermediates retain
single-precision store/reload rounding. Existing source forms for the angle
helpers are retained where they improve native correspondence.

Twenty-six functions currently have exact native instruction bytes. Four geometry
helpers remain nonmatching. Native text is 8,972 bytes including a generated
helper; retail text is 8,916. Both exception section sizes agree (152/228 bytes). The exception table is
byte-exact; the index has one function-size difference, as detailed below. The 52
native constant bytes equal the retail prefix; the retail range includes four
trailing zero bytes. The candidate remains **NonMatching** and links the
original object. The full supported G9SE8P all-source build and link/report,
55 tests, both policies and 18 original-linked artifact hashes pass. These do
not validate candidate runtime behavior or establish whole-object matching.

`AdjustPoint` now reproduces the retail three-word vector copy through a private
word-copy view, then reads the scaled vector components at their observed uses.
The vector-overload plane intersection also matches after removing premature
input caches. Three square-root paths now reload their rounded stack result
instead of retaining the pre-store temporary. These refinements bring the
native function count to 22 exact; the whole unit remains nonmatching.

The shared API distinguishes the vector and line overloads, restores const input
pointers, and declares `CrossProduct` with its observed floating-point result.
GameCube's angle-difference and adjustment bodies explicitly narrow their
results to 16 bits; the header retains those return types while using the
metadata-backed integer parameter types. Caller edits outside this unit are
linker-name substitutions and preserve their existing private type boundaries.
All 34 direct-call target counts agree with the original object. Following the
API edits, all 22 exact functions remain exact, the complete supported build
passes, and all 55 tests and 18 original-linked output hashes pass.

`DistanceP2L` now matches all 408 bytes. Input-field and squared-distance
expressions follow the retail evaluation order, and the existing square-root
helper is shared with this function and both point-to-plane overloads. The
private helper is named `MiscSqrt` as a reconstruction aid. It preserves the
three reciprocal-square-root refinements and rounded float store/reload.
Sharing it also brings the line-based point-to-plane overload to 99.87%; the
vector overload remains 99.84%. The full supported build, 55 tests, both policy
checks and 18 original-linked hashes pass after these changes.

`DistanceL2PL` improves from 88.66% to 94.69% native correspondence while
retaining the exact 768-byte retail function size. Eleven redundant scalar
input caches are folded into their expressions; all affected reads occur
before any potentially aliasing output write. The original three explicit
square-root sequences remain: sharing `MiscSqrt` here introduced extra branches
and register moves. The other 23 exact functions remain exact. The full
supported G9SE8P build/report, 55 tests, both policies and 18 original-linked
hashes pass for this refinement.

Both `DistanceP2PL` overloads now match their complete 256/312-byte retail
bodies. An explicit double-precision absolute-value intermediate followed by
the existing float conversion reproduces the two previously differing `fabs`
and `frsp` register operands. `GetZYAngleForTheTargetPoint` also matches all
520 bytes after folding four redundant input-component copies into their
squared-length expressions. Its explicit square-root sequences remain; the
shared helper trial changed the instruction sequence. These changes raise the
native exact count to 26 of 30 without changing whole-unit text size. The
full supported G9SE8P build/report, 55 tests, both policies and 18
original-linked artifact hashes pass; candidate runtime remains unvalidated.

`DistanceL2L` improves from 89.51% to 92.56%. Its nearest-point stack storage is
represented as a vector instead of three disconnected scalars; the existing
volatile accesses and retained null-output branch preserve observed stores,
reloads and control flow. Volatile is a reconstruction aid, not a claim about
the original declaration. Redundant direction caches and local-vector store
copies are folded into their expressions. Position snapshots that remain live
across potentially aliasing output writes are retained. Its native body is
1,916 bytes versus 1,912 retail bytes; the other 26 exact functions remain
exact. Full G9SE8P build/report, 55 tests, both policies and all 18
original-linked hashes pass after this refinement.

The line-based `DistancePL2PL` improves from 74.24% to 80.91% and now has the
exact 1,204-byte retail size. Sixteen redundant input-component caches and nine
product temporaries are folded into expressions without changing arithmetic
association. The Z-coordinate numerator is evaluated before the X/Y output
stores, following the retail sequence, while its final multiplication and store
remain last. Input snapshots used across output writes remain intact. These
changes remove an extra saved floating-point register and bring whole-unit
native text to 8,964 bytes. All 26 exact functions remain exact. The full
supported G9SE8P build/report, 55 tests, both policies and 18 original-linked
hashes pass; the unit remains nonmatching and candidate runtime unvalidated.

The parallel-plane branch now evaluates its plane offset before the normal's
squared length, matching retail load/arithmetic order. This brings the
line-based plane intersection to 84.12%, retaining its exact 1,204-byte size.
The determinant and three plane offsets also receive descriptive local names.
Broader normal-cache removal introduced additional loads and was reverted.
All 26 exact functions remain exact; full supported G9SE8P build/report,
55 tests, both policies and 18 original-linked hashes pass.

`DistanceL2L` now reaches 96.54% and the exact 1,912-byte retail size. Twelve
squared-distance intermediates are folded into their expressions, preserving
arithmetic association and the existing captured positions. Combining the
parallel branch's square-root return paths removes the extra branch. The
volatile nearest-point reloads remain unchanged. All 26 exact functions stay
exact; whole-unit native text is now 8,960 bytes. Full supported G9SE8P
build/report, 55 tests, both policies and 18 original-linked hashes pass.

A whole-object audit at `470642f` confirms that all 26 byte-exact functions also
have exact relocations after normalizing defined targets by section/offset or
function identity. Both line-distance routines have exact relocation offsets
and targets despite their remaining instruction differences. The line-based
plane intersection and projected-vector angle still differ in both instructions
and relocation placement. All 34 direct-call target counts agree.

All 152 exception-table bytes match. All 38 exception-index relocations match;
the only index data difference is the `VectorAngleOnPlane` function-size word
at index offset 208 (retail 852, native 848). The native 52-byte constant section
matches the retail prefix; retail has four additional trailing zero bytes.
The native object also contains a 48-byte static dot helper whose final linker
removal has not been verified because the original object remains linked.
These outstanding details prevent a whole-object matching claim. This audit
changes documentation only; the preceding full build and checks remain the
validation for the unchanged source.

The line-to-plane body now names its line/plane inputs, projection scale,
intersection rate, captured point coordinates and dot/offset values directly.
Each of its three square-root blocks uses one scoped estimate for the three
Newton refinements instead of register-derived intermediate names. A fresh
before/after compilation confirms identical native text, constants, exception
bytes and normalized relocations throughout the object. The match count stays
26/30. Full supported G9SE8P build/report, 55 tests, both policies and 18
original-linked hashes pass for this source simplification.

A diagnostic native link of the unchanged `50f307c` candidate resolves the
helper and constant-tail questions. The link command contains the compiled
`src/game/misc.o` and excludes the original object. Its map marks the 48-byte
`fn_800D7920Dot` helper `UNUSED`. The linked bytes from `0x8042E008` through
`0x8042E03F` equal the complete 56-byte retail constant range: the native
52-byte contribution is followed by four normal linker-alignment bytes, and
the next contribution remains at `0x8042E040`. No source padding is needed.

The first subsequent function, `VectorAngle`, links at `0x800D791C` rather than
`0x800D7920`, consistent with the four-byte-short projected-angle routine.
Thus the remaining barriers are the four instruction bodies and the associated
size/relocation differences, not the unused helper or constant alignment.
This diagnostic is not a matching release or runtime validation. The temporary
Matching setting was reverted; a full supported G9SE8P all-source build and
link/report then passed with the original object, alongside 55 tests, both
policies and all 18 original-linked artifact hashes. No diagnostic binary or
configuration change is retained.

Symbolic metadata for the line-based plane intersection identifies a local
`RwV3d p`, three float plane terms `d1`, `d2`, `d3`, and reciprocal determinant
`oodet`, with parameters `pl1`, `pl2`, `l`. Reconstructing that local point lets
the determinant expressions read normals directly before the output-point
stores, preserving the observed order without extra reloads. This raises the
native match from 84.12% to 94.24%, retaining the exact 1,204-byte function size.
The GameCube instruction sequence remains the behavioral authority; metadata
supplies only names/types. All 26 exact functions and the established object
metadata checks remain intact. Full supported G9SE8P build/report, 55 tests,
both policies and 18 original-linked hashes pass.

The projected-angle metadata identifies `NJS_LINE pl` and `RwV3d v1s/v2s`,
with parameters `v1/v2/vn`. The source now constructs that plane and invokes
the recovered line-overload `DistanceP2PL` twice. This replaces the private
projection and normal-dot reconstruction helpers; both real API calls inline.
The retail register operands are reproduced, including the previously missing
zero reload and second-offset addition order. Two extra rounded-result loads
remain from the inlined square-root return values, making this body 860 bytes
versus 852 retail (98.96% versus the previous 99.25%). This is accepted as a
better-grounded source reconstruction, not an increased binary match score.
The exception-index size word is correspondingly 860; whole native text is
8,972 bytes. All 26 exact functions, 34 direct-call counts, exception-table
bytes and index relocation targets remain verified. Full supported G9SE8P
build/report, 55 tests, both policies and 18 original-linked hashes pass.

`DistanceL2L` now represents the recovered temporary direction `p` and first
nearest point `tp1` as vectors rather than disconnected component scalars.
The line/plane locals and arguments use the metadata-backed `pl1`, `pl2`,
`tl`, `tp2`, `l1/l2`, `p1/p2` and parameter `u` names. Component evaluation order,
conditional Z access and existing volatile nearest-point loads are preserved.
The routine remains 96.54% with its exact 1,912-byte size. Consolidating the
separate determinant temporaries did not improve correspondence and was not
retained. All 26 exact functions and object-audit invariants pass, as do the
full supported G9SE8P build/report, 55 tests, both policies and 18
original-linked artifact hashes.

The parallel-plane branch now snapshots `pl1->p` into local `p` before clearing
`l`, as shown by the retail three point loads preceding the six output stores.
The previous candidate read that point after clearing the output, producing a
different distance when `l == pl1`. Plane-normal reads remain after the clear,
preserving the separate alias behavior when `l == pl2`. The signed offset,
normal magnitude and absolute-value calculations are separated, with the
normal components captured in their observed order. The native function now
matches 94.90%, retains its exact 1,204-byte size, and has exact relocation
offsets and targets. All 26 exact functions remain exact. Full supported
G9SE8P build/report, 55 tests, both policies, object audit and 18 original-linked
hashes pass. The alias correction is established from load/store order; no
candidate runtime or hardware validation is claimed.

The line-to-line determinant path now reads two direction components at their
uses and evaluates the first determinant product before loading the negated
X component. This follows the retail sequence without changing the products
or subtraction. Native correspondence improves to 97.04%, retaining the exact
1,912-byte size and relocation layout. All 26 exact functions remain exact;
full supported G9SE8P build/report, 55 tests, both policies, object audit and
18 original-linked hashes pass.


## pathctrl.cpp

Symbolic PS2 metadata positively identifies this whole translation unit as C++
and describes CLASS_PATH methods, private path-control helpers and local types.
GameCube member accesses independently establish the 88-byte class and callback
ABI. All eight surviving bodies are reconstructed together. The metadata-named
`pathCalcRoughArea`, `pathCheckRangeWithinArea2` and `pathCheckRangeWithinArea3`
helpers inline into the corresponding surviving callers.

The unit uses ordinary C++ methods, default automatic inlining, exception
handling for its six records, and separate multiply/add instructions. It retains
its measured scheduling, peephole and pooling settings. Every native instruction
byte and both exception sections match. No deferred override, assembly stub or
instruction patcher is used.

A bounded postprocessor reorders existing scalar atoms while preserving their
referenced values and all instruction/relocation bytes. After that permutation,
all owned sections and 110 relocation destinations match. This is not a claim
that the raw compiler constant pool already matches. See
`pathctrl-unit-evidence.md` and `pathctrl-constant-order.md` for the complete
unit boundaries and verification contract.


## scanpath.cpp

PS2 symbolic metadata identifies scanpath.cpp as C++ and names its manager
class, four transformation helpers, constructor and SetPath. GameCube code
independently confirms the class layout, virtual dispatch, object allocation,
exception cleanup and three path-record formats. The complete sixteen-body
GameCube unit is reconstructed together, with its six inline methods.

The reconstruction uses ordinary C++ and compiler floating-point intrinsics.
Unit-wide `-O3,p` preserves the other fifteen bodies. `CalcPNNPntParam` uses
scoped `optimization_level 4` and `opt_dead_assignments off`, with both settings
reset immediately afterward. These compiler choices reproduce all sixteen
functions directly, including their relocations; no instruction normalizer is
used. The scoped settings are reconstruction choices, not evidence of historical
source pragmas. Exceptions remain enabled, floating-point contraction and
constant pooling disabled, with no scheduling/peephole optimization and automatic
inlining. See `scanpath-unit-evidence.md` for owned ranges, compiler experiments,
linker-discarded weak support code and supported build verification.

## c_colli_react.cpp

PS2 symbolic metadata positively identifies the complete collision reactor unit
as C++. GameCube virtual-base pointer accesses, four 60-byte allocations, and
fourteen adjusting thunks independently confirm virtual inheritance. The source
reconstructs all 42 surviving bodies and five inlined constructors using C++
classes; the compiler emits the thunks. Metadata also identifies the inline
CheckReactor and reference-count methods. No instruction post-processor is used.

All 42 bodies match instructions and normalized relocations. The deferred-inline
recipe uses base-first class definition groups and reproduces the five vtable
groups, fourteen compiler-generated thunk orderings, and extab records.
Original source line order remains unproven. Derived override declaration order
comes from GameCube vtable slots, not PS2 method-order metadata. A fail-closed
object step moves only the compiler-produced 28-byte weak SetDirection body to
the tail; it preserves every instruction and relocation meaning. With that
explicit layout normalization the complete linked DOL is byte-identical and all
18 supported output hashes pass. The whole unit is enabled as Matching.
See `c-colli-react-unit-evidence.md` for the inventory, evidence and remaining
compiler-emission gap.

## setObj.cpp

PS2 symbolic metadata identifies this complete unit as C++ and TObjSetObj as a
standalone eight-byte polymorphic class with SETOBJ_PARAM* at offset zero.
GameCube constructor/destructor vtable accesses and the sole EditOnChange slot
confirm the class correlation. Nine surviving bodies span 0x8005B8B8–0x8005BEC4;
SetDestroy and SetInit inline into lifecycle methods. No PS2 instructions were
inspected. All nine bodies and owned sections match, and the complete native-linked DOL
is byte-identical. The unit is enabled as Matching with no object normalizer. The destructor is nonvirtual; the class does not inherit
TObject. The previously reversed CheckMustKill/CheckRangeOut labels in three stage
wrappers are corrected with their call sites, preserving call order and targets.
See `setobj-unit-evidence.md` for the inventory and verification.

## Material color change plugin (2026-10-06)

`src/plugin/materialcolorchange.c` is explicitly `C_PLUS_PLUS` in PS2 symbolic
metadata despite its suffix. The complete reconstruction uses
`game/plugin/materialcolorchange.cpp`, retaining C linkage for the public
`RpAtomicMCC*` API and C++ linkage for its local callbacks. The sixteen-function
GameCube extent is `0x8005F490..0x8005FA0C`; plugin registration and its six
callback pointers positively establish the unit inventory and 32-byte payload.
All bodies and normalized relocations match under whole-unit `-inline auto`,
`-bool off`, `-Cpp_exceptions on`, and `-opt noschedule,nopeephole`. No object
normalizer is added. All eighteen supported artifact hashes, 62 tests, and
language/object policy checks pass. See
[the unit evidence](materialcolorchange-unit-evidence.md).

## material.cpp

The complete `DealMaterial` unit is C++, as established by local symbolic
compilation-unit metadata, constructor overloads, member methods, and destructor
ABI. All 29 surviving GameCube bodies at `0x80119588–0x80119FE8` and all owned
sections are reconstructed. Unit-local deferred level 2 reproduces the nested
destructor inlining and full function/exception order; ordinary automatic
inlining and deferred level 1 each match only 28 bodies. No postprocessor is
used. See [the complete evidence](material-unit-evidence.md).

## object.cpp

Local symbolic metadata identifies the complete object utility family as C++.
GameCube calls, layouts and resource storage corroborate all 79 surviving bodies
at `0x8005BEC4–0x8005F490`. The reconstruction subsumes the older five-function
resource fragment. A metadata-backed ONEFILE constructor removes its fabricated
wrapper and reproduces the exception cleanup directly. Unit-local deferred
level 2 reproduces nested inlining while retaining public bodies.

Raw source matches 78 bodies and the complete layout. The remaining two scan
cursors require ten register-field substitutions across six instructions under
a narrow, documented normalizer. All other instructions and every relocation
match without adjustment. The previous fragment's 91-field normalizer is
removed. See [the full evidence and remaining uncertainty](object-unit-evidence.md).

## vertical_colli.cpp

Local symbolic metadata identifies the whole three-function vertical collision
unit as C++. GameCube call ABI, POLYDATA fields, and callback references
corroborate it. The reconstruction uses C++ and canonical mangled symbols.
See [the unit evidence](vertical-colli-unit-evidence.md).

## game2pTable.cpp

Symbolic metadata identifies this complete five-function unit as C++; GameCube
callers and all four owned table references corroborate its boundaries. Only
metadata from the other platform was examined. Its differing table counts are
not imported. The GameCube unit owns 1,252 text bytes, 324 table bytes plus four
alignment bytes, 32 exception bytes and 48 exception-index bytes.

Automatic inlining with callee-before-caller definitions emits the right bodies
in the wrong order. Reversing definitions into retail order leaves member
selection out of line: intro becomes 220 rather than 416 bytes. Whole-unit
`-inline deferred` preserves both the native inline topology and body order.
It is listed explicitly in `deferred_sources`. Four bodies match directly;
the intro's measured 12-field r29/r30 permutation is guarded and documented in
`game2ptable-unit-evidence.md`, with no retail instruction words injected.

## enemy/e_mtnpath.cpp

Symbolic C++ metadata, GameCube class/vtable references and all ten method
roles identify this complete 1,464-byte unit. The data getters inline into the
path constructor. Native multiple-inheritance offsets and the four-aligned
matrix establish a 0xD0 GameCube object, rather than the other platform's 0xE0
extent. The motion manager and array operators use metadata-backed C++
interfaces, with callers' symbol references propagated consistently.
All ten bodies match with ordinary automatic inlining and genuine constructor,
destructor and exception cleanup emission. No deferred override or object
normalizer is introduced. See `e-mtnpath-unit-evidence.md` for ownership and
verification.

## enemy/e_utility_hierarchy.cpp

C++ metadata supplies the complete three-function nHierarchy inventory, with
native motion-manager callers and recursive callback addresses confirming the
correlation. All 276 text bytes, 24 exception bytes and 36 exception-index bytes
belong to this unit; no data ownership is inferred from metadata declarations.
All three functions match with ordinary automatic inlining, without a deferred
override or object normalizer. The frame-hierarchy API is correctly typed as
returning RpHAnimHierarchy*. See `e-utility-hierarchy-unit-evidence.md`.

## enemy/e_utility_system.cpp

Symbolic metadata establishes two C++ namespace functions taking signed integer
references. Native enemy timer callers and paired +/-1 operations corroborate
the full 208-byte inventory. Both functions and the inlined three-mode predicate
match directly with ordinary automatic inlining; no owned data or exception
records exist. The original predicate name is unconfirmed, so the source
explicitly labels its private helper/view names as reconstructed. Native signed
mode bytes at 0x1F/0x20/0x21 are preserved. No deferred override or object
normalizer is used. See `e-utility-system-unit-evidence.md`.

## Enemy render utility (`enemy/e_utility_render.cpp`)

Positive symbolic metadata identifies the complete eight-function `nRender`
unit as `C_PLUS_PLUS`. GC fog/light/state calls and four private saved-state
words independently establish ownership: text `0x801137AC–0x8011398C`, all
exception records, and `.sbss` `0x8042C658–0x8042C668`. Standard whole-unit
C++ automatic inlining produces eight exact bodies and all 51 effective
relocations, with no object postprocessor. The accessed external object views
use GC offsets and do not import PS2 alignment or layout. See
[e-utility-render-unit-evidence.md](e-utility-render-unit-evidence.md).

## enemy/e_material.cpp

Symbolic C++ class/callback metadata and GameCube texture/material operations
establish the complete six-body TEnemyMatTexture unit, distinct from DealMaterial.
All 832 text bytes match directly with ordinary automatic inlining. Clear()
inlines; the callback is local; the vtable contains only the virtual destructor.
Native End/destructor/Init lifecycle distinctions and the strict-greater-than
PreDisp index check are preserved. Genuine array new/delete use metadata-backed
C++ operator identities. No deferred override or object normalizer is used.
See `e-material-unit-evidence.md` for section ownership and validation.


## Enemy communication whole-unit reconstruction (2026-10-07)

Symbolic metadata explicitly classifies enemy/e_communication.cpp as C++ and
identifies three namespace functions plus two command methods. All five bodies,
both writable UID tables and exception sections are reconstructed together.
GameCube table lengths and values take precedence over different PS2 arrays;
no PS2 instructions were inspected. The command records preserve public
inheritance and the four-byte/20-byte native layouts.

The metadata-backed inline list getter reproduces the pointer copies that a
direct field expression omitted. All 548 text bytes match directly, with no
normalizer or deferred-inlining override. See `e-communication-unit-evidence.md`
for complete ownership, sentinel and removal-order contracts.

The complete G9SE8P main DOL and seventeen RELs compile and pass all eighteen
reference hashes. All 62 automated tests and both policies pass. Independent
ELF, layout/control-flow and caller-substitution reviews pass. No runtime or
physical-hardware validation is claimed.

## rankTable.cpp complete-unit reconstruction

Positive `C_PLUS_PLUS` compile-unit metadata names `rankTable.cpp`, its three
public functions and five private tables. Retail GameCube text/data, signed
field accesses and loop bounds establish the final-release layout and larger
table counts. The complete source compiles to identical 1340-byte text and
1500-byte data sections with all 41 relocations exact, without a postprocessor
or deferred inlining. See [the unit evidence](rank-table-unit-evidence.md).
The initial handoff remains NonMatching pending the full supported build.

All-source compilation of the supported G9SE8P main DOL and seventeen RELs
passes, with all eighteen reference hashes and 62 automated tests passing.
Both policies and independent object/type/control-flow reviews pass.
No runtime or physical-hardware validation is claimed.


## Enemy RenderWare utility whole-unit reconstruction (2026-10-07)

Positive C++ unit and subprogram metadata identifies enemy/e_utility_rw.cpp,
its public frame-ID search and static recursive callback. Both surviving
GameCube bodies and exception sections are reconstructed together. The scratch
record preserves its pointer/signed-ID layout; parent-frame exclusion and the
callback's always-return-input contract follow GameCube behavior. No PS2
instructions were inspected.

Both functions match directly on the first complete compile, without object
normalization or deferred inlining. See `e-utility-rw-unit-evidence.md` for
complete ownership and recursion details.

The supported G9SE8P main DOL and all seventeen RELs compile and pass all
eighteen reference hashes. All 62 automated tests, both policies and independent
whole-object/source/caller reviews pass. No runtime validation is claimed.

## locateTable.cpp complete-unit reconstruction

Positive `C_PLUS_PLUS` metadata names the complete five-function locator unit,
four locator tables, DemoLocator and two timer tables. GameCube behavior and
initializer data establish the final-release counts and layout. All five native
bodies, three owned sections and 43 effective relocations match without a
normalizer or deferred inlining. See [the unit evidence](locate-table-unit-evidence.md).
Independent whole-object, field/layout, control-flow and consumer-rename
reviews pass. All-source compilation of the supported G9SE8P main DOL and seventeen RELs
passes; all eighteen reference hashes, 62 automated tests and both policies
pass. No runtime or physical-hardware validation is claimed.

## storyTable.cpp complete C++ consolidation

Positive C_PLUS_PLUS metadata and the correlated thirteen-body retail cluster
establish complete story management ownership. This absorbs the provisional
eight-body voice_sequence.cpp split, all five sequence tables and singleton.
Four GC-only bodies retain address names; revised GC signatures are documented.
All per-function language/optimization pragmas are removed. A reviewed whole-TU
`-bool off -inline auto,deferred` mode restores the metadata helper expansions,
full native body order and all 200 relocations; ordinary auto alternatives
change emitted helper inventory and body sizes. Original source line order is
not claimed. See [the complete evidence](story-table-unit-evidence.md).
The supported G9SE8P main DOL and all seventeen RELs compile and link with
the reconstructed source, passing all eighteen hashes. All 62 automated tests,
both policies and independent whole-object/control-flow/consumer reviews pass.
No runtime or physical-hardware validation is claimed.


## movieD game movie units (`movie_manager.cpp`, `moviePlaySub.cpp`)

`movieD/movie_manager.cpp` (`.text 0xB4-0x8E8`, `.rodata 0x0-0x8`) is the
Sofdec wrapper class `MovieManager`, and `movieD/moviePlaySub.cpp` (`.text
0x8E8-0x29D0`, `.ctors`, `.rodata 0x8-0x80`, `.data 0x18-0x108`, `.bss
0x10-0x60`) is the movie player task `MOVIE_PLAYSUB`, its module hooks and the
static initializer. They replace the former `movie_play_register.cpp`, whose
`__sinit` is now emitted by the player unit. The player file name is
CORROBORATED by the PS2 overlay's static-initializer record for
`moviePlaySub.cpp`; the manager file name is UNKNOWN. The class and method names, and
their order, come from the PS2 `MOVIE.BIN` symbols (CORROBORATED); the GameCube
functions appear in the same order.

The split into two units is VERIFIED by inlining: functions inside each group
inline each other, but no `MovieManager` method is ever inlined into
`MOVIE_PLAYSUB` code, although one unit with both classes inlines the manager
destructor there. Both units need `-inline auto,deferred` with the definitions
written in reverse emission order, like `game/storyTable.cpp`: retail inlines
functions it emits later (`bekiUp` into `ExecMovie`, `startMovieType` and
others into `DefaultPlay`), which non-deferred CodeWarrior cannot do for a
later definition. Both also need `-opt noschedule,nopeephole` (retail's
unscheduled epilogues), and the player unit needs `-pooldata off` (retail
addresses each data object separately). With these flags all 13 + 23 functions,
the owned `.data`, `.bss` and `.ctors`, and the manager `.rodata` are
word-exact, and all 18 hashes pass. The player `.rodata` is four bytes shorter
in the object because retail pads its last float; the linked REL is identical.

Twenty methods that nothing in the module references are kept with
`force_active`, as in the other REL units. Field names marked `unk` and the
size of the fade colour object `lbl_17_bss_48` are HYPOTHESIS. The original
source line order is not claimed.

## movieD `ADV_MENU` copy (`movieD/adv_menu.cpp`)

movieD `.text 0x29D0-0x33F4` is the thirteen `ADV_MENU` methods in the PS2
order (`SetSelect` to the constructor; names CORROBORATED by the PS2 symbols,
where the class is in the main executable). The bodies are the autosaveD
`adv_menu.cpp` source as a real class. This copy needs `-inline auto,deferred`
with the definitions in reverse emission order: retail expands `Commit` into
`Set` and every `Update*` method although `Commit` is emitted after `Set`,
which only deferred inlining does (the autosaveD copy keeps the calls). The
`opt_common_subs`/`opt_propagation` pragmas around `UpdateQUAD2` are the ones
the autosaveD copy needs. All 13 functions are word-exact; the eight methods no
other movieD code calls are kept with `force_active`, and all 18 hashes pass.

## movieD `ADV_WINDOW` copy (`movieD/adv_window.cpp`)

movieD `.text 0x54C8-0x87CC` (`.rodata 0xD8-0x390`, `.data 0x3A8-0x440`, `.bss
0xA8-0xC8`) is the ADV message/selection window: the file-local `_GetButton`
and the `ADV_WINDOW` methods in the PS2 order (names CORROBORATED by the PS2
symbols, where the class is in the main executable). The bodies follow the
autosaveD `adv_draw.cpp` + `adv_window.cpp` reconstruction, merged into one
unit, plus three helpers that have no PS2 counterpart (`RenderQuad2HerfB`,
`RenderQuad9` and `DispBack`; names HYPOTHESIS). `ADV_WINDOW` has a real
virtual table: its base `TObject` is named in main.dol, unlike the base of
`ADV_STAFFROLL`, so `include/movieD/adv_window.h` declares the polymorphic
`TObject` used by the stage modules.

The unit needs `-inline auto,deferred` with the definitions in reverse
address order. Retail's aggregate templates sit in `.rodata` in reverse
function order, while its float literals follow in forward first-use order,
which is what deferred compilation of a reversed source produces. It also
needs `#pragma inline_max_size(600)`. With the default limit `DispPoly` is
not inlined into `DispBack` and `Disp`, and from about 640 `DispWindow` is
inlined into `Disp`; retail does neither. That puts the source between
those bounds (measured, not a claim about the original setting).
`RenderQuad` is kept out of line with `auto_inline off`, as in
`ADV_STAFFROLL`. 21 of 22 functions and all owned data are word-exact.
`DispBack` (98.9%) places one constant load two instructions later than
retail, so the unit stays `NonMatching`. An unreferenced zeroed 8-byte
template in `.rodata` and 8 bytes of `.bss` are reproduced but UNKNOWN in
purpose.

## Enemy gadget complete C++ unit (2026-10-07)

Positive e_gadget.cpp and header metadata, GameCube constructor/field accesses
and the complete vtable establish fourteen emitted bodies and all owned
sections. Real inheritance, virtual dispatch, inline destruction and nested
gadget-mode enum reproduce every function body directly. Two GameCube-only
virtual names remain explicit provisional reconstructions, with their exact
slots and caller ABI documented in `e-gadget-unit-evidence.md`.

Automatic and out-of-class-inline trials change emitted function and exception
order. Whole-unit auto,deferred plus reversed out-of-line definitions retains
all exact bodies and exception records, leaving only two text blocks and one
exception-index row to move intact. The original source line order is unknown.
The guarded atom permutation passes independent object and byte-preservation
review. All eighteen G9SE8P artifact hashes, 69 tests and both policies pass.
See the detailed unit evidence for verification scope and provisional names.

## Enemy player-search complete C++ unit (2026-10-07)

Positive e_utility_search.cpp metadata establishes four nSearchPlayer functions
and their signatures. The full five-body GameCube boundary also includes an
unnamed leading player-character helper, with ownership explicitly inferred
from neighboring effect-class boundaries, shared lookups and callers. That
helper retains its address-based C ABI; it does not imply a C source language.
All five bodies, exception sections and 29 relocations match raw C++ output.
No deferred inlining, instruction adjustment or normalizer is needed. See
`e-utility-search-unit-evidence.md` for boundary qualifications and type evidence.
Full supported source-linked release build, all eighteen artifact hashes, 62
automated tests and both policies pass. No runtime validation is claimed.

## Enemy summoning complete C++ unit (2026-10-07)

Positive e_summon.cpp metadata supplies six methods and the class layout.
Three bodies survive; the constructor and two helpers inline. Genuine C++
inheritance, new-expression exception cleanup and virtual destruction produce
all three bodies exactly. A local ACTIONMODE_TURN snapshot preserves the retail
integer predicate lowering; no deferred mode or object normalizer is used.
Two discarded helper return values and one inlined helper boundary are
explicit reconstruction uncertainties. The weak delete duplicate resolves to
the existing Task.cpp implementation through normal linker selection. See
`e-summon-unit-evidence.md` for full ownership and verification scope.
The final linker map confirms duplicate deletion and exception-record discard;
all eighteen supported artifacts, 62 tests and both policies pass.

## Enemy score-manager complete C++ unit (2026-10-07)

Positive e_scoreman.cpp metadata identifies the class, fifteen methods and
owned singleton/class assets. Twelve bodies survive on GameCube; five named
methods inline and two additional functions keep provisional address names.
The extra address at this+0x29 uses an explicitly provisional empty-base model,
with original name and base-versus-member identity unverified. GameCube field
accesses and allocation establish the final 0x5C class layout.

All twelve functions and 77 owned relocations match raw compiler output.
Reference-based subobject addressing avoids a nullable conversion; a read-only
pointer reference preserves the observed inline allocation with no intervening
writes/calls. These are documented reconstruction spellings, not claims about
original source syntax. No deferred mode or normalizer is introduced. See
`e-scoreman-unit-evidence.md` for complete ownership and verification scope.
Final linked cleanup and normal weak-duplicate discard are verified; the full
supported release matrix, eighteen hashes, 62 tests and both policies pass.

## Enemy power-core complete C++ unit (2026-10-07)

Positive e_powercore.cpp metadata establishes both classes, twenty-one methods
and all owned storage. Fourteen bodies survive, with seven inlined constructors
and helpers. Real inheritance, collision/clump lifetime and new-expression
cleanup reproduce the unit. GetInstance requires forward automatic inlining
of the separately exported CreateInstance body; whole-TU auto,deferred and
reversed ordinary definitions reproduce every body and the native layout.
Original source order and historical flags are not claimed. There is no object
normalizer or instruction adjustment. Component sphere initialization and a
reference to the timer entry preserve observed render behavior. See
`e-powercore-unit-evidence.md` for complete ownership and compiler-trial evidence.


## Enemy icon-manager complete C++ unit (2026-10-07)

Positive e_iconman.cpp metadata identifies the icon manager; shared inline
construction and interleaved class data support inclusion of the GameCube-only
mission-failure class. The complete unit has seventeen surviving bodies.
Ordinary auto reproduces all corrected bodies but emits the mission vtable last;
class declaration order and adjacent class-definition placement do not fix that
layout. Whole-unit auto,deferred with reversed ordinary definitions reproduces
all body, exception and interleaved vtable/switch/string order. This is a
compiler-emission reconstruction, not a claim of known historical flags or
source line order. No normalizer is used. See `e-iconman-unit-evidence.md` for
ownership uncertainties, API version differences and verification.


## Enemy motion-controller complete C++ unit (2026-10-07)

Positive e_motion.cpp metadata identifies fourteen ordinary C++ definitions;
seven bodies survive in GameCube. Ordinary automatic inlining preserves the
literal pool while emitting authentic unused helper copies for normal linker
discard. Shared sBitFlag layout is reused without editing its header. Six
surviving bodies match natively; UpdateMotion retains three register fields for
one captured requested-motion local after documented source and compiler trials.
A hash-guarded register-only step changes those fields, preserving every opcode,
call, branch, exception record and relocation. No deferred override or retail
input is used. See `e-motion-unit-evidence.md` for the measured remainder,
liveness proof, helper-discard accounting and verification.


## enemy/e_link.cpp

Positive symbolic metadata identifies all eighteen file-origin definitions as
C++, with a 32-byte ObjEnemyKey and 44-byte TObjEnemyMan. Ten bodies survive;
the other list helpers and manager constructor inline into their callers.
GameCube accesses establish the partial external enemy layout and virtual
slots. Public manager commands are static void methods. No PS2 instructions
were inspected. Whole-unit automatic inlining is used without a per-function
language switch. All ten surviving bodies and sixty effective relocations match directly from
source, with no object normalizer. The final map accounts for eight unused
method copies and a duplicate weak delete. Every supported target builds and
all eighteen output hashes and 62 tests pass. The unit is enabled as Matching;
see `e-link-unit-evidence.md` for ownership and validation.


## enemy/e_ringlaser.cpp

Positive symbolic metadata identifies this whole translation unit as C++ and
fourteen file-origin methods. GameCube vtable and field accesses establish the
TObject/C_COLLI inheritance and 0xE4-byte ring-laser object; the 0x30-byte
parameter type is also corroborated. UV state uses the GameCube matrix offset
four, rather than the older platform's aligned offset sixteen. No PS2
instructions were inspected. All methods and owned sections are reconstructed
together. Whole-TU deferred inlining with reversed ordinary definitions restores
forward inlining and native function/constant emission order; historical flags
and original source order remain unproven. All seven surviving bodies and 110
effective relocations match with no normalizer. Independent final-link review
accounts for unused helpers and exception records. All eighteen supported
output hashes and 62 tests pass; the whole unit is enabled as Matching.
See `e-ringlaser-unit-evidence.md`.


## enemy/e_shockwave.cpp

Positive symbolic metadata identifies this complete unit as C++ with thirteen
file-origin definitions. GameCube accesses and allocation establish its 0x9C
class size, instead of the older platform's 0xA0-byte metadata size. All eight
surviving bodies and 297 effective relocations match directly from source.
Whole-unit deferred inlining with reversed ordinary definitions reconstructs
forward constructor inlining and native emission order. A read-only timer
alias restores four loads while preserving branch semantics; its asymmetric
spelling is a reconstruction choice, not a claimed original local. No object
normalizer or PS2 instructions are used. Independent final ELF/map review
verifies all owned bytes and accounts for unused helpers and exception records.
All eighteen supported output hashes and 62 tests pass. The complete unit is
enabled as Matching; see `e-shockwave-unit-evidence.md`.


## effect/eff_bomb.cpp

Positive symbolic metadata identifies the complete bomb-effect translation unit
as C++ with eleven file-origin definitions. GameCube code confirms the
0x100-byte TObject/C_COLLI-derived class, nine surviving functions, and owned
storage. Two ordinary methods inline into their callers; the local atomic
render callback retains its one-argument signature. GameCube effect value four
is labeled provisionally because its original name is unknown. No PS2
instructions were inspected. Eight bodies match directly; the constructor has
a documented eight-register-field permutation across six instructions. All owned
sections and 209 relocations match after this compiler-output normalization;
all eighteen supported output hashes and 77 tests pass. See
`eff-bomb-unit-evidence.md` for the remaining allocation gap and path out.


## effect/eff_dush.cpp

Positive symbolic metadata identifies eleven definitions in this complete C++
unit. GameCube code confirms the EffDash/EffDush class layouts and seven
surviving functions; four ordinary methods inline into callers. The runtime
TObjEffDash string is independent of the authentic C++ type names. The preceding
hierarchy utility and following database method are excluded. No PS2
instructions were inspected. All seven bodies, nine owned sections and 154
relocations match directly from source with whole-unit deferred inlining and
no object normalizer. All eighteen supported output hashes and 62 tests pass;
see `eff-dush-unit-evidence.md`.


## effect/eff_footprints.cpp

Positive symbolic metadata identifies fourteen C++ definitions. Seven survive
in GameCube code and seven ordinary helpers inline into them. Both footprint
classes and all owned sections are independently correlated; neighboring
receiver/singleton helpers are excluded. GameCube immediate vertex layout takes
precedence over the older platform's metadata layout. No PS2 instructions were
inspected. All seven bodies now match directly from source. Using the existing
`RwRGBA` type for the three color temporaries reproduces the display allocation
without changing evaluation order or compiler settings. The raw instruction
bodies and their 119 text relocations are exact; owned data, exception records
and discarded helpers are unchanged. The register postprocessor has been
removed. All eighteen supported output hashes, 189 tests and required policies
pass. See `eff-footprints-unit-evidence.md` for the complete unit audit.

## player/player_search.cpp

Positive symbolic metadata identifies four C++ file-origin functions. All four
survive at 0x80041C5C–0x80041FF4; owned exception records and the two exclusively
referenced constants complete the unit. No PS2 instructions were inspected.
All four bodies and owned sections match directly from C++ source. The full
G9SE8P DOL plus seventeen RELs compile, all eighteen hashes match, and 62 tests
pass. No object normalizer is needed. See `player-search-unit-evidence.md`.

## player/player_barrier.cpp

Positive symbolic metadata identifies seven C++ definitions, including a
constructor inlined into the factory. Six surviving GameCube functions occupy
0x8010C220–0x8010CACC. The vtable, allocation size and exclusive storage references
independently establish the complete unit. No PS2 instructions were inspected.
All six surviving bodies, eight owned sections and 132 relocations match from
source with whole-unit automatic deferred inlining and reversed ordinary
definitions. No object normalizer is needed. The DOL plus all seventeen RELs
compile, all eighteen hashes match, and 62 automated tests pass.
See `player-barrier-unit-evidence.md`.

## effect/eff_crash3d.cpp

Positive symbolic metadata identifies 25 C++ file-origin definitions; GameCube
adds a light-selection factory overload. Twenty metadata functions and that
overload survive at 0x80100D4C–0x80103178; five ordinary methods inline. The
GameCube child constructor also takes an added signed-short light parameter.
All seven owned ranges are inventoried. No PS2 instructions were inspected.
All 21 surviving bodies and 504 relocations match. A guarded existing-literal
rotation corrects only pool order; instructions and relocation bytes remain
native compiler output. All eighteen output hashes and 76 tests pass. The
complete unit is enabled as Matching.
See `eff-crash3d-unit-evidence.md`.

## effect/eff_ball.cpp

Positive symbolic metadata identifies eleven C++ definitions, all surviving at
0x800C8EA0–0x800C99F8. The six-slot resource graph and nonpolymorphic 0x1C class
layout independently agree with GameCube behavior. All eight owned ranges are
inventoried. No PS2 instructions were inspected. All eleven native bodies,
eight sections and 176 relocations match using ordinary reversed definitions
and whole-unit auto,deferred, without an object normalizer. All eighteen
output hashes and 62 tests pass; the complete unit is enabled as Matching.
See `eff-ball-unit-evidence.md`.

## effect/eff_brim.cpp

Positive symbolic metadata identifies 35 C++ file-origin definitions; three
constructors inline, and six positively named header virtual accessors survive.
The complete 38-body GameCube range is 0x8010CE9C–0x8010F5D8. Nine owned ranges
and 625 relocations are inventoried. Four class layouts and all resource
ownership are independently checked against GameCube evidence; PS2 layout
alignment differences are not copied. No PS2 instructions were inspected.
All 38 native instruction bodies match. A guarded permutation of existing pool
and exception atoms preserves all instruction bytes and relocation meanings.
Whole-unit auto,deferred plus a genuine constructor inline qualifier recover
retail expansion; unknown original spelling and target-specific color narrowing
are documented explicitly. All eighteen output hashes and 82 tests pass; the
complete unit is enabled as Matching.
See `eff-brim-unit-evidence.md`.

## effect/eff_rocketaxel.cpp

Positive symbolic metadata identifies 21 C++ definitions: seventeen GameCube
survivors at 0x800F3134–0x800F46B0 and four ordinary constructors that inline.
Four named class/vtable/resource graphs and allocation sizes corroborate the
complete unit. Eight owned ranges and 375 relocations are inventoried. No
PS2 instructions were inspected. All seventeen native bodies, 375 relocations
and eight sections match with reversed ordinary definitions and whole-unit
auto,deferred; no normalizer is needed. All eighteen output hashes and 62 tests
pass; the complete unit is enabled as Matching. See `eff-rocketaxel-unit-evidence.md`.

## effect/eff_thunderbomb.cpp

Positive symbolic metadata identifies eighteen C++ definitions, ten surviving
at 0x8010B84C–0x8010C220 and eight ordinary definitions that inline. Class/vtable
and texture-resource graphs corroborate all eight owned ranges and 185
relocations; adjacent completed units establish both boundaries. No PS2
instructions were inspected. All ten native bodies, 185 relocations, eight
sections and thirteen named-object contracts match using reversed ordinary
definitions and whole-unit auto,deferred, without an object normalizer. All
eighteen output hashes and 62 tests pass; the complete unit is enabled as
Matching. See `eff-thunderbomb-unit-evidence.md`.

### Complete MObject translation unit

`game/mobject.cpp` reconstructs all eleven surviving GameCube functions for
module access, reset/disc history, copy filters, default scene setup/teardown,
and the camera/font leak workaround. Local European PS2 (`SLES_519.50`) CCC 2.2
DWARF identifies `mobject.cpp` as C++, its `MObject` methods/static members and
the three camera/world getters. GameCube global references, virtual-call context,
RenderWare allocation/destruction and GX/DVD/OS calls independently correlate
the unit. GameCube-only helper names remain address labels. The proposed unit
boundary is inferred from that sequence; preceding enemy vtable stubs are
excluded.

The camera-creation helper carries frame-valid creation status through its
pointer return. `DefaultSetUp` discards that return. With ordinary dead-store
elimination the compiler removes the otherwise unused frame-null comparison;
`-opt nodeadstore`, alongside the unit's existing noschedule/nopeephole settings,
preserves the observed comparison and its two paths to the common view setup.
This is an inferred source/optimization relationship, not proof of original
compiler command-line options or of an independently emitted helper body.
No artificial empty conditional, assembly or object postprocessor is used.

Independent ELF checks establish exact bytes for all eleven functions (1,572
bytes), exception tables (72 + 108 bytes), read-only data (16 bytes), data (176
bytes), small data (11 bytes), small BSS (24 bytes) and constants (24 bytes).
All native global definitions have exact offsets/sizes and all 147 normalized
relocations match. As in other native MW objects, `.sdata2` has alloc/write flags
where DTK's reference object has alloc-only flags; bytes, alignment, destinations
and final release artifacts are checked independently.

G9SE8P is the only currently supported target. Its full release/all-source build,
55 tests, both policy checks and all eighteen hashes pass with the reconstructed
MObject object linked. This verifies compilation and artifact identity, not
runtime or physical-hardware behavior.

## AutoSaveD ADV units taken over from PR #116

PR #116 (ThePlayerRolo) proposed `ADV_MENU`, `ADV_WINDOW` and
`ADV_WINDOW_DISP` units for AutoSaveD from PS2 class symbols and was left as a
draft in July 2026. The maintainer took the scope over in October 2026. The
draft could not be rebased (958 commits behind, twelve matching units turned
NonMatching, incomplete display unit), so the units were rebuilt on current
`main` from different evidence: AutoSaveD carries copies of code that is
already fully reconstructed in AdvertiseD.

GameCube correlation:

- Every function in AutoSaveD `.text 0x2488-0x47F0` except one four-byte empty
  function is byte-identical, relocated fields masked, to an AdvertiseD
  function, in the same order: `0x2488-0x346C` is all of `adv_draw.o` (13
  functions), `0x346C-0x4070` is all of `adv_window.o` (11 functions), and
  `0x4074-0x47F0` is the thirteen menu-cursor functions inside AdvertiseD's
  `adv_bg.cpp` split (`0x119BC-0x12138`).
- The `.rodata` owned by those AdvertiseD units appears in AutoSaveD in the same
  order with identical bytes and identical symbol sizes (`0xA0`, `0x328`,
  `0x350` versus `0x1A50`, `0x1CD8`, `0x1D00`).
- Module-local names were mapped by pairing every relocation at the same offset
  in both retail objects; the resulting map is one-to-one and consistent.
- The local PS2 symbol table lists the same functions as `ADV_WINDOW`,
  `sADV_WINDOW_PARAM` and `ADV_MENU` methods in this order; that supports the
  class identity, not a file name.

Resulting units, all `Matching`:

| unit | range | source |
| --- | --- | --- |
| `autosaveD/adv_draw.cpp` | `.text 0x2488-0x346C`, `.rodata 0xA0-0x328` | AdvertiseD `adv_draw.cpp`, same flags including the reviewed `-inline deferred,noauto` |
| `autosaveD/adv_draw_constants.cpp` | `.rodata 0x328-0x350` | AdvertiseD `adv_draw_constants.cpp` |
| `autosaveD/adv_window.cpp` | `.text 0x346C-0x4070`, `.rodata 0x350-0x358` | AdvertiseD `adv_window.cpp`; `fn_2_346C` takes the real `Disp__10ADV_WINDOWFv` |
| `autosaveD/adv_window_null_virtual.cpp` | `.text 0x4070-0x4074` | empty function referenced only from the `ADV_WINDOW` vtable; not emitted by the AdvertiseD source |
| `autosaveD/adv_menu.cpp` | `.text 0x4074-0x47F0` | the AdvertiseD menu-cursor block, same flags as `adv_bg.cpp` |

Two link details mirror AdvertiseD: `fn_2_2A18` and `fn_2_2BC8` are
force-active (their AdvertiseD twins are), and `lbl_2_rodata_350` is
`scope:local`, so the linker drops the named copy of the int-to-float constant
and keeps the compiler's, exactly as for `lbl_1_rodata_1D00`.

This removes the protected AutoSaveD queue: `menu_selectors.c`, `table.c`,
`widget_rendering.c`, `window_input.c`, `quad_fill.c`, `quad_submit.c`,
`window_frame.c`, `widget_slices.cpp` and `window_lifecycle.cpp` are replaced;
`task_system.c` and `state_selector.c` lost their shared functions and migrated
to `.cpp` with identical objects (the remaining part of `state_selector` is the
null-virtual fragment above). `autosaveD/adv_draw.cpp` joins `deferred_sources`
on the evidence already reviewed for its AdvertiseD original. All 18 artifact
hashes are exact.

Not taken from the draft: the `game/main.c` and `game/heap.c` changes (already
resolved differently on `main`), the blanket inline overrides, and the BFBB/SMS
headers, which the ported units do not need. Real method names for the shared
functions remain a follow-up best done in both modules together.

### Stage 40 dash panel whole unit

Retained PS2 symbolic metadata identifies `osp_dashpanel.cpp`, namespace
`SPSTAGEOBJ`, class `TObjDashpanel` and its `TObject`, `TObjSetObj` and
`CSetObjAutoRemove` bases. The class size, member offsets, virtual slots and
method family independently correlate with the GameCube code and resource
references. The direction method returns an angle aggregate through the hidden
return argument; it is not the skeleton's explicit output-pointer method.

The original split assigned the dash panel's first UV hook to `put_particle`
and the dash ring's UV hook to `sp_dashpanel`. The corrected text range is
`0x7FA6C`–`0x805FC`; resource ownership follows each hook's own UV/clump tables,
giving data range `0x44180`–`0x442B0`. Neighboring source edits move only that
method ownership. No shared headers change.

Scoped `-inline deferred,noauto` with reversed definitions emits the native
method/vtable order and retains the aggregate direction copy. The unused
260-byte out-of-line direction method is force-active in the REL link. All fourteen
native functions and 2,960 instruction bytes match. The constructor retains
the observed debug address check rather than removing it. Adjacent resource
and editor strings are represented as packed character-array members to retain
their byte-aligned layout.

Five undefined C++ base-method names bind to this REL's existing implementations
through `tools/fix_sp_dashpanel_symbols.py`, rather than same-named DOL methods.
The tool rejects defined-symbol collisions, checks every allocated section and
resolved relocation before atomically replacing the object, and is idempotent.
It changes no instruction or data payload. Five synthetic ELF tests cover
these invariants. All owned sections and 236 resolved relocations match; the
three-byte data tail and four-byte read-only-data tail are linker alignment.
Full supported build and hash verification are recorded in the whole-unit PR.

The data annotations describe the emitted storage atoms: thirteen separate
four-byte float constants, a 52-byte UV-name block, a 35-byte editor-name block
and three compiler-local trailing strings. These grouping/naming annotations
are reconstruction metadata, not claims about original variable names. The
last float is four bytes followed by four alignment bytes, rather than the
old eight-byte inferred object. This removes symbol-shape differences from the
progress report without changing any payload or resolved relocation.

### Stage 11 door whole unit

`rel/o_s11_door.cpp` is GameCube C++: the retained PS2 `TObjS11Door`
method family correlates with the GameCube class-name string, vtable,
constructor/destructor and adjustment thunk. The source restores this class
with its `TObject`/`TObjSetObj` bases; it uses no PS2 implementation code.
Deferred automatic inlining is scoped to this unit: reverse method-definition
order reproduces the native function order and places its generated vtable
after the explicit data. The prior object was NonMatching; the complete
reconstruction now matches all 15 native functions, 5,408 instruction bytes,
owned sections and 353 resolved relocations. Both the full G9SE8P release
and all-source build pass, with all 18 final hashes exact. No object
normalizer is used for this unit.

## Enemy voice controller native order and owned pointers (2026-10-13)

The reconstructed `game/enemy_voice.cpp` unit now uses native deferred automatic
inlining to emit its eleven function bodies in target order; the function-atom
postprocessor is removed. The three owned class-name pointers are included in
the split, and two reconstructed native class labels are corrected against the
GameCube runtime strings. No original filename or source order is claimed: the
controller-family boundary is inferred from GameCube code/data relationships,
with no corresponding retained PS2 file/class metadata. See
[the evidence record](enemy-voice-unit-evidence.md) for scope, limitations and
whole-object section/relocation verification.
### Stage13 antenna native class reconstruction

`stage13D/o_s13_antenna.cpp` now emits all twelve functions and their complete
text order natively. PS2 symbolic metadata supports the `TObjS13Antenna`
source and its `TObject`, `TObjSetObj`, and `C_COLLI` bases. Native construction
and a reference conversion to the collision base remove the factory instruction
patch. The remaining tool only permutes existing data atoms and binds metadata.
All configured zero tails remain covered as opaque residual storage; their
historical declarations and ownership are explicitly uncertain. See
[antenna-unit evidence](antenna-unit-evidence.md) for the complete 3,128-byte
scope, 213 relocation checks, and validation.
### Stage13 blink-light native class reconstruction

`stage13D/o_s13_blinklight.cpp` emits all thirteen functions in native target
order. PS2 symbolic metadata identifies `TObjS13BlinkLight`, its three bases,
particle and clump methods, and the eight-method source inventory. Native
construction removes the factory instruction patch; only existing-data atom
ordering and symbol/alignment metadata remain in the build helper. The full
configured 3,296-byte scope is preserved, including explicitly opaque zero
storage whose historical declarations and ownership remain unproven. See
[blink-light evidence](blinklight-unit-evidence.md) for all 217 relocation
checks, boundary qualifications, and validation.
