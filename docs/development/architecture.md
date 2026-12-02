# Architecture

hpclang is a clean LLVM-native SDK for the ARM-based HP graphing calculators. It is not a selectable collection of historical HPGCC runtimes.

## Supported build model

A normal application uses:

```text
Clang / LLVM / LLD
ARMv4T
AAPCS32
Thumb-1 C/C++
soft float
fixed virtual code and writable-memory addresses
HPC1 logical executable
```

The normal build has no dependency on GCC, libgcc, historical HPGCC object files, or a replacement calculator ROM.

## Layers

```text
application
    |
hpclang public C/C++ API
    |
common runtime + libc + compiler builtins
    |
hpclang v1 boot/service boundary
    |
+-----------+-----------+-----------+
|           |           |           |
hp39        hp48        hp4950
|           |           |
39g+        48gII       49g+
39gs                    50g
40gs
    |
calculator OS / ARMSYS / hardware
```

The common runtime owns language/runtime concerns: startup, initialized data and BSS, static TLS, constructors, compiler helpers, heap management, libc primitives, entry into `main()`, and cleanup on return.

A platform implementation owns calculator-specific work: native packaging, physical-memory discovery, Saturn-to-ARM transition, MMU setup, boot-info construction, state restoration, stock-system integration, and low-level services.

## Independent Stock launcher evaluation

An owned launcher could remove the user's separate library-275 installation
step. This is a concrete packaging benefit, especially for a first application;
the existing library is shared, so its size is not a per-application cost.
The application ABI and model-specific HPC1 builds would stay the same.

The current transfer baseline has three different boundaries:

| Family | Current external support | What independence would need to replace |
| --- | --- | --- |
| HP39g+/39gs/40gs | Aplet support library and external Aplet resources (the SDK writes the transfer bundle) | ARM entry and allocation support, while preserving Aplet Start/Reset and custom-data persistence |
| HP48gII | ARMToolbox48 library 275 | Stock-to-ARM entry, page-pool acquisition and matching release |
| HP49g+/50g | ARMToolbox setup/library support | Stock-to-ARM entry, page-pool acquisition and matching release |

For scale, the 2026-11-04 maintained Notebook entry packages contain a
1,489-byte HP39gs `LIB275L.000`, a 2,404-byte HP48gII `L275_48`, and a
7,673-byte HP49g+ `SETUP.BIN`. These are measured transfer artifacts, including
their respective envelopes/installers, not comparable library bodies or
resident-memory measurements. The bounded prototype below is not an equivalent
Notebook package; these numbers do not establish a net size or RAM saving.

Replacing the outer entry is insufficient. `hpclang_armtoolbox_stage1` currently
consumes a preallocated page pool and coarse L2 table. Its return path also
depends on captured Stock state, protected stage0 storage, relocation roots and
main/Port1 allocation fences. An independent launcher must supply equivalent
contracts and retain cleanup on rejected startup, ordinary exit and application
failure. It would still depend on model-specific original-ROM entry and return
behavior; removing a third-party library does not remove that portability work.
The synthetic Direct path alone cannot qualify a Stock replacement.

The packaging benefit warrants retaining this option. A useful comparison is
the same Notebook application launched from a clean Stock state without
library 275, measuring transferred files, resident and peak installation RAM,
startup cost and settled return against the current packages. HP39 additionally
needs save/relaunch and copied-Aplet isolation checks. A prototype must preserve
the HPC1/application service contracts before replacing the current path.
The repository now includes a bounded HP49g+/HP50g prototype in
`tests/e2e/independent-hpc1`. It enters ARM from Stock RPL without library 275,
loads an embedded Thumb HPC1 image through the common bootstrap and returns to
Stock. The fixture documents model-specific native snapshot checks, including
unchanged Flash, restored MMU/control state and stack guards. Its isolated
build check runs in Core CI; build reproducibility alone does not establish
native execution. This bounded delivery is accepted through #43 / `38e9472a`.

The prototype supplies no native-service context and is not a general
application loader. HP39 Aplet integration, HP48gII entry and cross-family
ownership/coexistence remain evaluation work. The migration decision is to
retain the existing production launchers while evaluating the same Notebook
application and cleanup contracts described above. No production replacement
or retirement of the historical dependency is authorized by this prototype.

### Source-level family assessment

#### Migration decision after the full Notebook measurements (2026-11-19)

**Keep the installed SDK's current launchers.** Removing the separate support
installation would simplify first use. The HP50g fixture exercises a bounded
Notebook save and relaunch, but does not qualify a general replacement. Keep
the independent path experimental until the following gates pass. This
decision retains the migration work and does not close M8.6.

All page counts below use 4 KiB frames. “Minimum / editor” compares the
production packaging floor before heap with a budget derived from the observed
editor workload, including its heap reservation and full 8 KiB stack. It is
neither a worst-case requirement nor the cost of a different launcher.

| Family | Entry and page source | Stock services and exit | Next independent acceptance gate |
| --- | --- | --- | --- |
| HP39 (HP39g+ D1.55 memory measurements) | Production Aplet: **25 / 27** pages. Its 37 frames include two native workspace pages. All 36 candidate RPL slots overlap these frames. Independent entry found 27 aligned frames inside a stack-held bitmap on D1.55. | Production editor and ON return pass. A library-free probe returned from ARM and wrote back to its named Aplet on all three models. RPL probes also passed copy, Reset and relaunch. | The independent editor saved and reopened a note on D1.55 and on both 2.22 models. Stock copies on all three models saved and reopened their own edits. Account for the bitmap moving during Stock GC. |
| HP48 (HP48gII) | Production ARMToolbox48: **27 / 29** pages. A model-specific no-275 entry and RPL return pass locally. KOS supplied one aligned frame. HOME-backed storage moves on insertion, and Stock recomputes a lowered `AVMEM` before it can serve as a persistent fence. Neither approach qualified extra frames. SRAM mirrors add no frames; HP48gII has no Port 1 ERAM. | Production HOME save/retry, Port 0 and settled return have Stock evidence. Independent admission refused the 29-frame request and released the KOS block. The two rejected reservations preserved HOME/Port 0 and stack values after cleanup. | A separate model-4 HPC1 probe now maps 29 aligned pages within its executing program on the 256 KiB machine. The unmapped reservation occupies a single copy in the transfer object. The installed Notebook has since run from HOME and Port 0, including with user stack values. Active-execution GC and cleanup on partial assembly and entry failures remain open. |
| HP49/50 | Both models run the model-specific Notebook without library 275 with all 20 code pages mapped read-only from Port 1. The normal independent entry uses nine aligned KOS pages, including its page tables. Both production packages require **32 / 35** pages for the minimum / observed editor workload. On HP49g+, the 79,168-byte image uses 20 code pages. The earlier observed editor used 13,660 bytes of heap reservation and touched 1,912 of 8,192 stack bytes. | Both original-ROM fixtures save to HOME, return status 1 with a 20 KiB RW budget, release and reacquire the KOS blocks, then reload the saved text on normal launch. A 35-page request also exercises partial allocation, release and simultaneous reacquisition of the same block sizes before Stock return. All four launches pass the GC and settled Stock checks. Stock recalls the distinct Port 0 backup written by the relaunched editor, with the Port 1 code record intact. The editor also exports to a FAT16 card. External readback checks the exported bytes and an existing file. | Exercise remaining native Port services under independent page ownership. |

The earlier 112 KiB startup bitmap exceeded the 67–70 KiB stack gap left
with two full-size Aplets resident. The independent editor now requests a
1024 by 640 monochrome bitmap (80 KiB). One page covers alignment. The tested
19 aligned frames supply 12 code pages, one MMU page and six application RW
pages. The native bootstrap uses a separate 1 KiB stack. The Aplet keeps
256 bytes of padding for the saved note string and its signature.

After returning to Stock, the verifier matched both named Aplet entries in SRAM,
including the stored names and directory bodies. With `20` in the original and
`2020` in copy `2`, the two entries occupied 112,651 bytes on HP39g+, 112,619
on HP39gs and 112,635 on HP40gs. During native execution, the bitmap's recorded
prologue and length gave 81,930 bytes including its header. Its 19 aligned frames
accounted for 77,824 bytes within that object on each model. The directory
measurements describe saved storage after exit. The bitmap measurement describes
the workspace acquired during the editor run.

On each original ROM, Stock copied the reset-and-edited Notebook into a
second Aplet named `2`. The original retained `20` while the copy saved and
reopened `2020`. Both named directories, the editor display, ARM return,
interrupt state and restored Stock mappings were checked. HP40gs also saved
and reopened a 191-byte note in the copy while the original retained `20`.
The stack gaps below
are read from RSKTOP and DSKTOP after returning to the library.

| Model | Aplet transfer bytes | Gap with one Aplet (bytes) | Gap with both (bytes) |
| --- | ---: | ---: | ---: |
| HP39g+ D1.55 | 56,339 | 146,941 | 90,598 |
| HP39gs 2.22 | 56,323 | 144,320 | 87,994 |
| HP40gs 2.22 | 56,331 | 144,123 | 87,789 |

The Stock gap while editing is smaller. These original-ROM samples compare the
reset original with its saved copy. Values are whole bytes between RSKTOP and
DSKTOP at the named LCD capture. The final library capture agreed with the
settled SRAM reading in all nine initial, Reset and copy runs.

| Model | Editing reset original | Editing copy | After Save in copy | Reopened copy |
| --- | ---: | ---: | ---: | ---: |
| HP39g+ | 67,168 | 10,823 | 10,823 | 10,819 |
| HP39gs | 64,495 | 8,165 | 8,165 | 8,161 |
| HP40gs | 64,298 | 7,960 | 7,960 | 7,956 |

The smaller bitmap freed 4,096 bytes of Stock workspace while editing a copy on
each model. After ON returned from the editor, before leaving the Aplet, the copy
runs had 10,347, 7,689 and 7,484 whole bytes respectively.

Stock Reset stores the five-nibble ROM reference `0x05da2` as the first item
in the independent ENTER list. In the live D1.55 stack this was followed
immediately by the padding object. The mapped D1.55 and both 2.22 ROMs
resolve that reference to `DOLIST`, `SEMI` (the empty list). Treating the
five nibbles as an inline object caused load and save error 134 on the first
launch after Reset on all three models. The runtime now returns an owned
empty list for this value and consumes just the reference's five nibbles
when replacing it. The list terminator stays at its original address.

The HP39g+ D1.55 Notebook return snapshot retains the Aplet action in SRAM
at physical nibble offset `0x674c8`. The surrounding code matches template
nibbles `[0x4ee, 0x655)`. Library 275 supplies four calls in that interval.
The splash menu and view-entry handler both invoke command 1, the ENTER
action invokes command 0 (PrRUN), and About invokes command 2.
An independent Start must handle view entry before ENTER. The data-slot
reader also checks the exact PrRUN continuation, so an independent action
needs its own verified frame before it can save changes to the active Aplet.

**HP39 independent Aplet follow-up (D1.55, 2026-11-22).** Stock held a
1024 by 896 bitmap on its RPL data stack while a library-free ARM probe ran.
Its 112 KiB of pixels contained 27 aligned, distinct 4 KiB frames. To test
their lifetime, an Aplet allocated and dropped an 8 KiB bitmap before creating
the live one. An ARM call recorded the live object's Saturn nibble address
and a tag in its pixels. The next RPL instruction was either NOP or GARBAGE;
the second ARM call resolved the bitmap again from the data stack.

| RPL instruction | Object address before and after | First aligned physical frame after |
| --- | --- | --- |
| NOP | `0x8b6f2` → `0x8b6f2` | `0x0800e000` |
| GARBAGE | `0x8b6f2` → `0x87041` | `0x0800c000` |

Both snapshots retained the in-object tag and original address, 27 valid
frames, intact ARM code and guards, restored interrupt state and RPL
writeback in the named Aplet. The root keeps the bitmap alive across GC,
but GC can move both its address and its within-page pixel offset. A Notebook
launcher using these pages must end its mappings before Stock can collect,
or establish a page owner that remains fixed through those calls. Reusing
the previous physical frame list would address different pixel data.

A separate D1.55 run transferred a 59,207-byte independent Aplet containing
the HP39g+ Notebook HPC1 image. ENTER kept the source string and destination
bitmap on the data stack. The ARM probe read back all 45,456 code bytes in
12 of the 27 verified frames (FNV-1a `8b0d5f8f`) and verified the remaining
3,696 bytes were zero. After exit, the named Aplet writeback, ARM guards and
interrupt restoration passed. Changing one expected image byte made the
checker reject the snapshot. This run stopped before MMU setup or editor entry.

The next D1.55 run installed a 60,842-byte Aplet over Stock USB. The launcher
used 12 of the bitmap's 27 pages for Notebook code, one for the MMU tables
and 14 for the boot page, writable data, heap and stack. LCD captures matched
the Notebook title, input prompt and empty focused editor. DOWN moved focus;
ON exited with application result zero. Both Stock L1 entries, interrupt state
and SWI vector were restored. The named Aplet retained its RPL writeback, and
the Aplet key reopened the library with EntryProbe selected. The editor showed
`Load error 88; edit retained` because this launcher supplied no Aplet storage
portal. Reading the current note and preserving edits across relaunch remain open.

In the active independent ENTER frame on D1.55, the data stack held the bitmap,
HPC1 source string, current Aplet data and view in that order. Its return stack
pointed at the `TopicVar1! DROP` continuation after `EVAL`. The independent
reader checks that instruction sequence and the stack objects before reading
the current data. The library-275 reader retains its existing `xPrRUN` check.
A freshly installed SDK built a 45,704-byte Notebook image. On D1.55 it
displayed the seeded note `Seed42` and `Loaded` on two launches from one USB
transfer. Both focus transitions matched the expected LCD glyphs, and the
final named Aplet still held the complete serialized seed.

A separate D1.55 publication probe placed the old note and a padding object
in a fresh Stock list with `TWO{}N`. ARM replaced the six text bytes `Seed42`
with ten digits, shortening the padding by the same eight nibbles. After ARM
returned, `ONE NTHCOMPDROP TOTEMPOB` supplied the new string to the Aplet's
normal writeback. The named directory retained the exact serialized note
`hpclang-notebook/1\n0123456789`.

The installed-SDK Notebook now uses the same list for Save on D1.55.
The launcher identifies the list in its private context, and the runtime
checks the active ENTER frame, both object extents and the complete writable
RAM mapping before copying the new value. Stock extracts and publishes the
first element after the temporary application mappings have been removed.
Two separate USB installs covered creation from an empty Aplet (`20`) and
replacement (`Seed42` to `Seed4220`). In each, the Save button reported
`Saved; exit normally`, the reopened editor showed `Loaded`, and the saved
SRAM contained the same serialized string in the named Aplet. Application
return, IRQ/FIQ, SWI vector, L1 restoration and return to the library passed.

#### Notebook first-install transfer size

On 2026-11-22, the installed SDK from `a26cde72` built Notebook in
`MinSizeRel` with ATfE 22.1.0 for each model. For each row, the production
and independent packages contained the same model-specific application bytes.
The totals count the calculator transfer files for a fresh installation,
including Stock support files. The independent builds use the variants that
can save a note.

| Model | Production files | Production bytes | Independent files | Independent bytes | Extra bytes on first install |
| --- | ---: | ---: | ---: | ---: | ---: |
| HP39g+ | 5 | 51,911 | 4 | 56,530 | 4,619 |
| HP39gs | 5 | 51,919 | 4 | 56,514 | 4,595 |
| HP40gs | 5 | 51,915 | 4 | 56,522 | 4,607 |
| HP48gII | 2 | 65,528 | 1 | 138,717 | 73,189 |
| HP49g+ | 2 | 82,637 | 3 | 108,303 | 25,666 |
| HP50g | 2 | 82,617 | 3 | 108,303 | 25,686 |

The HP39/40 totals include the Aplet, two directory records and Reset. The
production bundle also carries the 1,489-byte `LIB275L.000`. Its Aplet name
was `Notebook`; the independent target uses `EntryProbe`. On HP48gII, the
2,404-byte ARMToolbox48 library is a one-time production install. The single
independent Port 0 program includes its writable arena in the transfer.
On HP49g+/HP50g, production's 7,673-byte `SETUP.BIN` is shared across apps.
The empty-Port-1 independent package consists of the 22,275-byte launcher,
16-byte copy helper and 86,012-byte aligned code string. An occupied Port 1
can change the required padding.

After this baseline, the HP48gII Notebook builder reduced its writable
reservation from twelve pages to eight. The observed editor heap used 9,924
bytes. The new budget includes 12 KiB for that workload, the boot page,
static data and the full 8 KiB stack. Larger static images can still use
up to twelve writable pages. The same Notebook image now transfers in a
122,333-byte Port 0 program, saving 16,384 bytes and leaving a 56,805-byte
difference from the production first install.

All six independent first installs transferred more bytes. HP39/40 and
HP48gII each needed one fewer file.

#### HP48gII editor memory and startup

Two local Stock paths ran the same uninstrumented SDK Notebook image
(`88885b9a6501`, ATfE 22.1.0) from the same starting NOR. One installed
ARMToolbox48 and launched through PrRUN. The other recalled the independent
Port 0 program and launched through EVAL. Each opened an empty editor, typed
`20`, saved to HOME and returned to a settled Stock display.

| Measured application resource | PrRUN | Independent Port 0 |
| --- | ---: | ---: |
| Mapped writable region | 49,152 bytes | 32,768 bytes |
| Heap reserved at first editor display | 9,924 bytes | 9,924 bytes |
| Heap reserved after Save | 9,972 bytes | 9,972 bytes |
| Deepest observed user-mode application stack | 4,984 bytes | 4,984 bytes |

The page tables in each captured SRAM image resolved all 16 code pages to
the original Notebook payload. The ELF symbols `heap_next` and `__bss_end`
gave the reserved heap at each checkpoint. The emulator traced application
stack-pointer writes through exit. Both paths reached the same lowest stack
offset in `hpclang_rpl_stock_memory_read`. These measurements cover the
application's writable mapping, heap checkpoints and user stack. Peak
resident RAM across the launcher and Stock still needs separate accounting.

On HP48gII, Stock stores the installed user's 122,333-byte transfer as a
244,683-nibble `NOTES` backup in Port 0 (122,341½ bytes). The diagnostic
variant occupies 245,872 nibbles. The snapshot verifier walks past the preceding
record, checks the backup CRC and places the complete 102,400-byte page pool
inside each backup. That pool contains one table page, sixteen code pages and
eight writable pages. Counting it again would overstate resident usage.
These figures measure the saved record after Stock regains control.

For startup, the emulator captured the Stock screen immediately before the
PrRUN or EVAL key event, then captured the LCD at scheduled 5 ms intervals.
The actual capture timestamps bracket the first screen with both the Notebook
title and the focused empty editor. Installation, recall and menu navigation
preceded the timing window.

| Emulator run | PrRUN editor visible | Independent Port 0 editor visible |
| --- | ---: | ---: |
| First pair | 56.8–63.0 ms | 24.9–31.0 ms |
| Second pair | 55.7–62.0 ms | 23.9–29.9 ms |

These are elapsed emulator times rounded outwards to 0.1 ms. Both runs
checked the saved HOME contents and returned display.

On HP48gII Stock, the installed SDK Notebook left the following space between
RSKTOP and DSKTOP with two caller strings preserved. Values are whole bytes.
At every sampled phase, AVMEM equalled the number of complete five-nibble cells
in that gap. The Port 0 relaunch saved twice and retained 90,679 whole bytes
after the second Save.

| Program location | First editor entry | After first return | Reopened editor | After second return |
| --- | ---: | ---: | ---: | ---: |
| HOME | 92,803 | 92,053 | 92,753 | 92,003 |
| Port 0 | 90,731 | 89,943 | 90,682 | 89,929 |

#### HP39/40 editor startup

Each model ran the same ATfE 22.1.0 Notebook HPC1 image through the production
ARMToolbox Aplet and the independent bitmap Aplet. Both started from the Stock
library with Notebook selected and `20` saved. The first Enter opened the
Aplet. Timing started at the capture immediately before the second Enter.
The emulator sampled the LCD every 5 ms until both the Notebook title and
the focused editor containing `20` appeared. Both paths then typed another
`20`, saved, reopened `2020`, and returned to the same library display.

| Model and ROM | Production, first pair | Independent, first pair | Production, repeat | Independent, repeat |
| --- | ---: | ---: | ---: | ---: |
| HP39g+ D1.55 | 64.9–71.0 ms | 46.9–53.0 ms | 77.0–83.0 ms | 52.8–58.9 ms |
| HP39gs 2.22 | 34.8–40.9 ms | 34.9–41.0 ms | 52.7–58.8 ms | 48.0–54.1 ms |
| HP40gs 2.22 | 29.8–35.8 ms | 22.9–29.0 ms | 41.8–47.9 ms | 22.8–28.8 ms |

Intervals use the actual emulator timestamps on either side of the first
matching capture, rounded outwards to 0.1 ms. The independent path showed
the editor earlier in both pairs on HP39g+ and HP40gs. The HP39gs intervals
overlap in both pairs. These runs measure editor relaunch after installation.

To repeat a pair, save `20` in each installed Aplet, return to the Stock
library with Notebook selected, and close the emulator to persist each state.
Use the same model-specific Notebook image for both packages. The runner
copies the two state directories and removes its temporary captures on exit.

```sh
python3 tests/e2e/independent-entry/measure-hp39-notebook.py \
  --model hp39gs --dist "$dist" \
  --production "$production_state" --independent "$independent_state"
```

#### HP49g+ and HP50g editor startup and application memory

On each Stock 2.15 ROM the installed SDK built the production and independent
packages from the same Notebook HPC1 image (HP49g+ `699685de3c37`, HP50g
`48078d5f0892`, SHA-256 prefixes). Production used the installed ARMToolbox
PrRUN softkey. The independent entry used EVAL with code in a named Port 1
backup behind an existing record. Timing began at the LCD capture immediately
before the launch key, after USB transfer, recall and menu selection. Captures
scheduled every 5 ms bracketed the first matching Notebook title and focused
editor using actual emulator timestamps.

| Model and launch | Empty editor | Reopen `20` | Repeat from the same saved state |
| --- | ---: | ---: | ---: |
| HP49g+ PrRUN | 40.9–47.1 ms | 53.7–59.8 ms | 65.9–71.9 ms |
| HP49g+ Port 1 | 22.6–28.0 ms | 23.8–29.9 ms | 23.8–29.9 ms |
| HP50g PrRUN | 46.9–53.1 ms | 47.8–53.9 ms | 76.9–82.9 ms |
| HP50g Port 1 | 29.0–35.5 ms | 23.8–29.9 ms | 28.8–34.9 ms |

Each empty-editor run typed and saved `20`. Both subsequent launches reopened
that HOME note. All twelve launches preserved the caller's two RPN strings
in order, retained the Flash contents and returned to a settled Stock display.

Both models gave the same memory readings. PrRUN mapped 155,648 writable
bytes and the independent entry mapped 32,768. Heap reserved at the empty
editor and after Save was 13,780 and 13,828 bytes through PrRUN, and 12,348
and 12,396 bytes through independent entry. At both checkpoints the captured
page tables reproduced the complete 20-page application payload. The mapped
writable extent matched the boot descriptor; the heap figures use the ELF
symbols `heap_next` and `__bss_end`. Peak resident RAM across Stock and the
launcher remains open.

The independent user launcher requests its eight writable pages and page table
as one nine-page KOS allocation. A refused request or insufficient space before
the first aligned page for lease metadata falls back to smaller allocations.
On HP49g+ and HP50g Stock 2.15, Save and reopen each acquired one block.
Heap 0x100 had 104,072 usable bytes before EVAL, reached 63,092 on allocator
return and recovered all 104,072 on exit. The verifier matched the block to the
mapped frames and checked its return to the free list, including header and footer.

The 40,980-byte block contains 36,864 bytes of frames. The preceding two-block
launcher consumed 45,096 bytes for those same frames. With the preceding
`NBPAD` record, the 85,595-byte `NBLSE` backup and the new KOS block together
occupied 126,575 bytes at the editor. The backup includes 81,920 bytes of
directly mapped code. At the empty-Port-1 offset, the new three-file transfer
is 108,479 bytes, 176 more than the launcher in the first-install table.

On both models, the free interval between Stock's return and data stacks
measured 401,804 nibbles before EVAL, 401,705 in the empty editor, 401,630
after Save and 400,042 after return. On reopening, those readings were
401,635 before EVAL, 401,556 in the editor and 399,968 after return. Each
reading agreed with Stock's AVMEM count of complete five-nibble cells.
These samples track Stock workspace separately. Peak usage between captures
remains open.

**SDK default after the six-model startup comparison (2026-11-23).**
Keep the existing production launchers as the SDK defaults. Independent entry
showed the Notebook editor earlier on five models in the measured pairs.
On HP39gs the timing intervals overlapped. The independent first install took
more transfer bytes on all six models, including the revised HP48gII package.
The remaining migration decision depends on measured peak resident memory and
safe ownership of live native mappings during Stock collection. The independent
targets remain available for evaluation through the SDK.

**Promotion evidence.** For each candidate run, record the owner, physical
extent and lifetime of every frame; exclude aliases and Stock reservations.
Demonstrate disjoint storage for code, RW, stage, MMU and required native
workspace, with model-specific service fences and relocation roots. On rejection,
normal exit and application failure, verify restored mappings, stack, control
state and responsive Stock; verify page release or documented restoration
before reuse. Compare first-install files/bytes, shared vs per-app dependencies,
peak resident RAM and startup time against the same Notebook build. Require
six-model installed-SDK packaging and supported Stock workflows before proposing
retirement. A successful probe build or a zero-extra-frame observation alone
does not decide the outcome for a new layout.

The [November frame measurements](https://github.com/maxmixalex/hpclang/blob/119a779dd712d5f9937d4204cf7a837206a8e17e/docs/development/roadmap.md#current-work-balanced-m8-delivery) name
the local per-frame reports and distinguish them from CI acceptance. The
`tests/e2e/independent-hpc1` and `tests/e2e/independent-pool` fixture READMEs
identify the independent execution and negative checks.

The current sources identify the following concrete replacement boundaries.
This is an implementation assessment, not additional native execution evidence.

| Family | Existing contract and consequence for an owned launcher |
| --- | --- |
| HP39g+/39gs/40gs | `runtime/core/hp39-aplet-frame.c` recognizes the Aplet `_Action` instruction sequence, including the library-275 `xPrRUN` ROMPTR, before exposing the custom-data slot. `tools/prepare-hp39-aplet.py` also installs Start/Reset views and restores the caller's program context around Reset. A new entry must provide an explicit equivalent Aplet data/return contract; replacing the ARM jump alone would leave persistence unavailable. Keep save/relaunch, copied-Aplet isolation and Reset in the comparison. |
| HP48gII | `platform/armtoolbox/stage0.S` consumes the launcher's pool count and L2 table, rejects insufficient space before changing mappings, and releases its optional KOS allocation on both rejection and return. The independent model-4 probe maps 29 pages. The installed SDK Notebook editor now runs with 25 pages. A fresh Stock boot accepted keyboard input and returned on ON. A trailer beyond the mapped pages records the code location relative to the Stock object in nibbles. After Stock stored a HOME note and moved the program, a second process recalled it and Notebook read the note. Each exit now runs Stock GC and checks a relocated tagged temporary. The independent Port 0 variant provides checked RPL bounds, keeps its own port read-only and saves HOME from the application. A second Stock process loads and replaces that note. Active-execution GC remains open. |
| HP49g+/HP50g | The independent Notebook passes the Stock map and suspended execution roots to the application, with its Port 1 code record protected from edits. The successful diagnostic launch leaves its code and writable mappings installed after the editor returns. Stock moves an RPL object between native calls. The second call checks both L1 descriptors, the mapped code hash and the contents of the entire leased page pool before restoring the Stock entries and releasing the blocks. The ordinary user launcher restores both slots at exit. |

Across families, `platform/armtoolbox/stage1.c` derives main/Port1 allocation
fences from the actual pool and publishes launcher and suspended-execution roots.
The replacement must preserve these supported service contracts, not copy a
fixture's fixed addresses into a general launcher. `stage0.S` restores the
borrowed mapping and original stack before restoring interrupt state and
releasing the optional KOS block; the independent path needs equivalent ordered
cleanup, including rejected startup.

Fresh unmodified Notebook builds on 2026-11-14 give the following sizing baseline
(ATFE 22.1.0, MinSizeRel, model-specific builds):

| Model | HPC1 code bytes | Static RW bytes | Minimum RW pages | Production minimum Stock pool pages | Production transfer bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| HP39g+ | 45,456 | 1,048 | 4 | 25 | 48,396 |
| HP48gII | 64,248 | 1,048 | 4 | 27 | 62,828 |
| HP50g | 79,152 | 4,320 | 5 | 32 | 74,620 |

Pages are 4 KiB. Minimum RW includes boot, static data and the 8 KiB stack;
it is not a measured heap budget. Transfer sizes include the production wrapper
and compressed payload, but exclude the separately installed support library
and HP39 Aplet envelope. These are build measurements, not execution or peak
Stock RAM measurements. Report: `/work/nov14-independent-notebook-budget/result.json`.

The bounded independent entry copies at most 65,536 bytes (`code_for`), and
its arena is serialized inside that copied blob. Even the HP39 image plus the
minimal 12 code + 4 RW + 1 MMU pages exceeds that copy limit, before entry code,
alignment and its separate stack. HP50 code alone exceeds it. Simply expanding
the fixture's one-code-page/four-RW-page constants cannot launch this application.
The first external-pool experiment is implemented in
`tests/e2e/independent-pool`. A fresh HP50g Stock run without library 275 obtains
8 and 16 aligned pages through KOS service 201 (heap `0x100`), writes/reads page
ends, and releases each block through service 101. Requests for 135,167 bytes
and 1 MiB fail normally; a subsequent small allocation reuses the first pointer.
Original interrupt/control state, SWI vector, code/stack guards, RPL return and
unchanged Flash pass the independent snapshot verifier. Ten corrupted results
are rejected. Report: `/work/nov14-independent-pool-live/verified.json`.
This is one baseline, not a universal KOS capacity bound. It does not provide the
32-page HP50g Notebook minimum, so the next step is an owned RPL-backed pool or
another demonstrated allocation source, with matching failure/return cleanup.
The follow-up `rpl-probe.c` now borrows and restores 28 main-RPL pages (112 KiB)
while Stock execution and interrupts remain paused. Each page is checked against
the saved native Read map, page-end contents are restored, and entry/return plus
ten corruption negatives pass. Its optional state argument leaves the default
entry package unchanged. The later Notebook uses Port 1 for code and KOS for writable pages and page
tables. See the [family assessment](#source-level-family-assessment) for its
Stock service and return checks.

## Common bootstrap

The common ARM bootstrap receives a small family-specific launch context, installs the HPC1 virtual layout, enters the application, restores the original mappings and privileged state, and returns to the calculator OS.

The code coarse table owns the full `0x01200000..0x012FFFFF` section while public HPC1 code begins at `0x01220000`. The bootstrap may therefore use the unused prefix before `HPCLANG_CODE_BASE` for narrowly scoped **private** small-page mappings without borrowing arbitrary stock L1 entries. These mappings are launcher/runtime implementation state, not application memory.

HP39gs/40gs native-font access uses this mechanism: only physical NOR pages `0x0007e000` and `0x0007f000` are mapped uncached into the first two private code-window pages. This replaced an experimental long-lived high-L1 section alias after runtime evidence showed that the stock HP39 LCD framebuffer can occupy bytes inside the physical L1-table region and overwrite an otherwise-empty descriptor word during drawing. The production design therefore publishes only hpclang-owned L1/L2 state for the font window.

Calculator-model policy must not leak into application code unless an actual user-visible hardware difference requires it. Platform differences remain below the HPC1 boundary; model identity is passed separately in the boot record. `platform_cookie` remains an opaque launcher/runtime token and does not expose the private code window as application ABI.

### Launcher storage and return lifetime

Stage1 distinguishes file bytes from its full in-memory extent. The packed image
preserves initialized-section alignment; stage0 zeros the trailing BSS and
reserves pages for the complete extent. In particular, the page-aligned HP39
portal staging buffer consumes runtime RAM without also occupying the
transferred calculator object as several kilobytes of zeros.

Classic-RPL named writes may move the USEROB object containing stage0. Before
exposing mutation, stage1 copies the position-independent stage0 code into a
protected unused upper half of the L2 workspace and validates its Stock identity mapping. Return uses
that protected copy, including the final removal of the temporary stage alias.
The hidden launcher object and saved post-ARMSYS Saturn PC are explicit private
relocation roots. They move with USEROB/TEMPOB references rather than retaining
addresses into relocated data. The private `RPL2` bounds prefix identifies
records containing these native roots. `RPL3` appends the Port 1 write fence:
the exclusive nibble offset before the earliest ERAM page in the entire
ARMToolbox allocation pool, including stage code, page tables, code, stack and
heap. Runtime never infers Port 1 capacity from currently unused heap bytes.
Invalid pool descriptors do not publish this extension. The current runtime
continues to accept `RPL2` for main-RAM services but requires `RPL3` for Port 1
creation. These records remain launcher-private; rebuild applications and
their packaged launcher together when updating the SDK.

Classic-RPL main-RAM mutation fences invert each native pool page through the
Stock Read map. A 4 KiB physical page must have exactly one complete consecutive
pair of 2 KiB main-RAM mappings. A missing half, duplicate alias or overlapping
partial mapping disables publication of mutation bounds; absence from main RAM
is distinct from an invalid partial mapping. This proof covers main-RAM aliases
only, not arbitrary banked aliases or future mapping changes.

For read-only range analysis, `hpclang_rpl_stock_visit_spans` walks a stable
Stock Read map and reports maximal physically contiguous runs. It validates
every touched page before callbacks, retains separate logical aliases and
uses absolute physical nibble coordinates. This permits whole-range overlap
checks without assuming that consecutive Saturn pages are physically adjacent.
It does not select a bank, classify pointer values or authorize relocation.
`hpclang_rpl_stock_spans_overlap` compares complete ranges under independently
qualified maps, including discontinuities and aliases. Both ranges must be
valid even when early pages overlap; adjacent or opposite-parity nibbles do
not overlap. The result describes physical aliasing, not reference liveness.
The profiled original-ROM switches map a full 128 KiB window even for the
96 KiB bank 0 allocation; its tail aliases bank 1 at different Saturn addresses.
Mapped extent is not allocation ownership, and bank IDs alone do not prove
disjointness. Reference planning requires normalized physical identity and
address offsets. Unused
bank 14/15 entries select unaligned placeholder pages, which these helpers
reject. The offline `bank_switch.py` check executes the original switches;
it does not establish arbitrary bank lifetimes or authorize movement.
For proven affine aliases, `hpclang_rpl_reference_plan_offset_shift` tests
membership in the moving range using independent field/target offsets, while
preserving native patch addresses and relative encodings. The caller must
establish that each translation and delta applies across all old/new ranges.
The planner rejects split fields and native encoding overflow; it does not
resolve discontinuous mappings or bypass executable-reference obligations.
`hpclang_rpl_catalog_plan_relocation_offsets` applies those translations to
catalog payloads and switch-function targets independently. Its edits/guards
keep original catalog addresses for the existing preflight/commit path; zero
switches stay zero and nonzero function targets cannot become zero.
`hpclang_rpl_catalog_plan_remove` validates the complete ordered catalog before
returning a removal slot, original count/end and native library binding. Missing
IDs and malformed or unreadable tables leave the output unchanged. This is a
read-only prerequisite for unloading: callers must still prove detachment and
reference liveness, revalidate under ownership, and repair references while
compacting the table. It neither unregisters nor deletes a library record.
The internal `hpclang_rpl_catalog_remove_repaired` commit revalidates that plan
and its binding, validates the complete HOME attachment prefix and rejects
still-attached IDs before any writes. A match never hides unreadable later
records. This check does not replace execution-liveness analysis. It then
contracts the catalog/metadata/TEMP/return-stack suffix by
16 nibbles, applies caller-proven repairs and publishes the count last. Roots
into the removed catalog cell prevent contraction. Supplied fields in that
cell are rejected; surviving native/register roots and embedded fields retain
their normal preflight checks. A commit read/write failure is `INCOMPLETE`:
ownership must be retained, with no retry or Stock return. This is not yet a
public unload service: detachment, execution-reference coverage and payload
deletion remain separate obligations.

`hpclang_rpl_library_attachment_resolve` checks the library ID and resolves its
hash/message offsets within a caller-selected stable mapping. It publishes both
coordinates together, distinguishing absent fields from present address zero.
These coordinates are not ready-to-publish HOME fields: banked libraries use
separately owned DOACPTR wrappers containing the target and switch identity.
Direct-mapped table pointers are retained even when the table itself is a
DOACPTR. Wrapper allocation/lifetime and transactional registration remain
caller obligations; the resolver does not dereference table bodies or run code.

`hpclang_rpl_mutation_visit_guarded_temp` records the allocation traversal's
geometry, sentinel and footer reads in both validation and enumeration passes.
These observations let the relocation plan guard the allocation boundaries that
selected its object graph. A malformed complete chain rejects before payload
callbacks; dependency/read/callback errors invalidate partial output. Payload
contents still need separate guarded traversal and execution provenance. The
native catalog/cache probe uses this traversal instead of an unguarded footer
walk; this does not authorize public registration.

Internal `hpclang_rpl_mutation_cache_acptr_insert/remove` stores 15-nibble
DOACPTR wrappers in the main-RAM metadata cache between the catalog end and
TEMPBOTTOM. Insertion requires the caller's expected TEMPBOTTOM and initializes
the prologue, target and switch before publishing geometry. Removal verifies all
three fields within the cache; the caller must independently prove the complete
object boundary and ownership. Surviving references into the removed extent
reject with BUSY. Shared movement uses the actual 15- or 16-nibble width for field
boundaries, root repairs, fences and accounting. Caller-proven embedded/register
repairs retain their original guards; preflight is write-free and commit failure
is INCOMPLETE. These primitives neither attach HOME fields nor execute switches.
Registration transactions, complete reference discovery, lifetime integration and
native execution acceptance remain open.

The internal `hpclang_rpl_mutation_home_attach` appends a HOME attachment using
two caller-proven native pointer fields. It validates the complete existing
prefix before rejecting a duplicate ID, checks count capacity and free-space
fences, then moves the lower stack/HOME prefix down by 13 nibbles. Existing and
new pointer targets in that prefix are repaired; directory objects remain fixed.
The new record is written before publishing the increased count. Zero pointer
fields are preserved. Preflight faults make no writes, while commit faults
return INCOMPLETE and require retaining ownership without retry or Stock return.
The caller must establish library identity, field semantics and relocation
safety; this primitive does not run library configuration or register a binding.

The internal `hpclang_rpl_mutation_home_detach` removes a matching HOME attachment
without unregistering or freeing the library. It validates the entire attachment
prefix and directory geometry, moves the stack/HOME prefix upward by 13 nibbles,
repairs known roots and publishes the reduced attachment count last. Following
directory objects retain their addresses; HOME and earlier attachment fields
move. Duplicate matching IDs, live roots into the removed record and unreadable
input reject before writes. Commit failures require retained ownership as above.
Caller-proven relocation safety and execution liveness remain necessary; this
internal primitive does not make public unloading complete.
`hpclang_rpl_reference_edits_check_aliases` resolves complete fields before
checking physical overlap, including different IDs/coordinates and repeated
pages within one map. The mapped RAM replay entry performs this check before
target I/O, then preserves the ordinary expected-or-replacement retry rules.
Resolvers must prove contiguity and stable mappings across the entire batch;
this adds no permission to write ROM or move objects with unresolved roots.

`hpclang_rpl_dispatch_reference_visit_guarded` records the native reads used
by the two caller-proven dispatch schemas. These include the dispatch word and
the scalar type operand or first embedded-entry nibble. Dependency callback
failures survive parser error conversion; partial output must be discarded.
Type identifiers remain scalars, while execution and embedded-entry events
retain their unresolved code obligations. The descriptor's identity and stable
mapping are caller preconditions; observing bytes does not authenticate code.
Host regressions check changed dependencies, every read/observer fault, invalid
nibbles, callback errors and untouched trailing payloads. Offline checks against
retained HP49g+/HP50g predicate fixtures cover 42 dispatch entries and 332
observer interruptions; they do not execute a new application or close full
execution-reference coverage.

The public port adapter treats `HPCLANG_RPL_MUTATION_INCOMPLETE` as terminal.
`hpclang_runtime_stop` masks IRQ/FIQ and retains the current mappings/ownership
without destructors, service cleanup or Stock return. Ordinary `exit`/`_Exit`
would release that ownership, so they are not valid commit-failure paths.
Port1 body preparation failures remain recoverable `EIO` while its zero
prologue still hides the record. Stable production RAM callbacks should not
fail after preflight; the terminal path preserves the contract if they do.
Port0 backup creation/replacement/removal and library creation observe Saturn
write attempts and ARM-root changes, which can precede the first Saturn write.
A subsequent failure returns `INCOMPLETE`; unchanged preflight failures retain
their original result. The root snapshot is allocated before mutation; allocation
failure returns `ENOMEM` without native changes. This boundary adds neither
rollback nor coverage of previously unsupported references.
Public Port1 replace/remove still require complete reference protection.

## Platform families and model profiles

The platform family is the implementation unit for launch and low-level integration:

- `hp39` — HP 39g+, HP 39gs, HP 40gs;
- `hp48` — HP 48gII;
- `hp4950` — HP 49g+, HP 50g.

A model profile is narrower. It records real per-model facts such as model ID, firmware source, bootloader identity, LCD height, or stock transfer sequence. It must not create a runtime fork merely because a calculator has a different product name.

HP39g+ D1.55 has its own font layout, established from the verified real-machine full-NOR fixture: pages `0x0006e000` / `0x0006f000`, versus `0x0007e000` / `0x0007f000` on HP39gs/40gs 2.22. Both use the same owned two-page window and font API. The complete tables match the reviewed atlas; [model-specific pixel validation](validation.md#hp39g-native-font-follow-up) does not infer equality from family membership.

## Common platform services

The application-facing clean core now includes device information, stock-preserving monotonic time, raw/debounced keyboard events with established per-model physical key identity across all six models, opaque display/software surfaces, clipped geometry and blit, calculator-native/generated fonts, UTF-8 text, and hp4950 byte-stream stdio through picolibc. HP39g+ model-1 identity is backed by the real D1.55 fixture and strict Direct key-transition evidence rather than sibling firmware inference.

These services keep platform representation and ownership below common APIs. Calculator-object/stack integration is established through the M7.3a-e owned-object/read/stack/adapter baseline: HP39 typed objects and HP48/49/50 Saturn/RPL objects are not flattened into byte-stream files or exposed as raw stock addresses. M7.3f adds public named-store put/remove and HP39 native-variable get/set with the same owned-copy boundary; its implementation and formal CI acceptance are complete.

The project does not copy the historical HPGCC API surface wholesale. Historical names or services become adapters only when they describe useful source-level behavior over an already coherent hpclang core.

## Downstream system boundary

hpclang is an SDK/runtime layer, not the owner of downstream operating-system policy. Projects such as **39gsX** may consume hpclang services, but hpclang must not depend on, special-case, or expose an ABI branch for a downstream system.

This means:

- generic application-facing services such as input, display, fonts, time, storage semantics and future renderer-agnostic UI primitives may belong in hpclang;
- machine-owning subsystems such as 39gsX OHCI/USB host or OTG policy, USB MSC transport, system VFS, file manager, native Aplet loader, alternative-system boot, kernel exception/MMU ownership and swap remain in 39gsX;
- a platform-private driver may exist inside hpclang when it is only the implementation needed to provide a clean hpclang service (for example HP49g+/HP50g SDI beneath the standard stream API). That does not turn the driver into a general public hardware framework;
- no `#ifdef HP39GSX`, 39gsX-specific boot mode, or reverse dependency belongs in hpclang.

The dependency direction is therefore **hpclang → reusable application contract; 39gsX → downstream consumer/system owner**, never a two-way runtime dependency.

## Non-ROM policy

The supported SDK must work through ordinary calculator software mechanisms. ROM replacement or ROM patching may be studied as an optional research or compatibility environment, but it is not part of the normal hpclang architecture.

Read-only access to calculator-owned stock assets through launcher-private mappings does not change this policy: hpclang does not replace or modify the calculator ROM, and the mappings remain below the application ABI.

## Historical execution models

Historical HPGCC launchers are specifications and test evidence. APCS-GNU, r9/r10 static-base conventions, ROPI/RWPI experiments, and Launcher V3 application ABIs are not supported hpclang application modes.

Those paths were useful during bring-up because they established that stock Clang/LLD can coexist with the calculator launch environment and because they exposed the underlying ARMSYS/MMU behavior. The production architecture deliberately moves those details behind the fixed-address HPC1 ABI instead of making applications reproduce historical compiler conventions.
