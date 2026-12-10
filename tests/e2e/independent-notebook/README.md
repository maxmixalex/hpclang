# HP49g+ and HP50g independent Notebook save and relaunch

Run from the repository with the pinned ATfE toolchain, prepared x50ng bundle,
Kermit, socat, dosfstools and mtools. Use a new output directory:

```sh
dist="$PWD/build/x50ng/dist"
PATH="$dist/tools:$PATH" LD_LIBRARY_PATH="$dist/runtime-lib" \
  python3 tests/e2e/independent-notebook/regression.py \
  --toolchain "$ATFE/bin" --dist "$dist" --output build/independent-notebook
```

The default target is HP50g. Add `--model hp49gplus` and select a fresh
output directory to run HP49g+. The selected target determines the SDK build,
the model ID passed to the application, the bootloader and the expected ROM
fingerprint.
Both models can share one SDK installation. Pass its prefix with
`--sdk /path/to/sdk` when testing the same source revision.

To verify a published download, extract its files and replace
`--toolchain "$ATFE/bin"` with `--bundle /path/to/extracted/files`. Select
the matching model. To exercise the bundled PC tool with the Stock BYTES
reading of the NBPAD fixture, use `--backup-reading 4505` on HP49g+ or
`--backup-reading 4513.5` on HP50g. With the option omitted, the test uses
the append offset read from the emulator's Port 1 record chain.
Both paths install through Stock, save a note and reopen it. The report
includes the append offset, the supplied reading and memory checks for both
launches when testing a BYTES reading.

The test boots firmware 2.15, checks that library 275 is absent, installs
the SDK and builds its Notebook example. The installed CMake target produces
`USER.HP`, `COPY.HP` and `DATA.HP` for the empty-port layout. The test runs
the installed preparation tool on `DATA.HP` using the measured append offset.
Stock creates a named Port 1
backup containing the staged code after a 4,500-byte padding string in its
own backup. The loader finds `NBLSE` in the native record chain, verifies its
image and maps each code page read-only from that record. The packager rounds the
image size up to whole pages and checks they fit at the measured offset. After Stock
purges `NBLSE`, the same entry must return its refusal result, preserve the
HOME note and leave the remaining Port 1 contents intact.
The normal entry requests nine aligned KOS pages (eight writable pages and one
page for the two coarse page tables). The low-memory entry requests six
(five writable pages and one table page). These counts exclude alignment
slack and KOS allocator metadata. The loader receives the actual saved ARMSYS
continuation and denies Port 1 edits. This fixed-layout emulator fixture is
not a production launcher.

The first editor must be empty. Key events type `20`, save the note and exit.
A separate `USER.HP` program runs the editor and releases its KOS blocks
in the same native invocation. Its two launches start from an independent
copy of the installation snapshot. The first saves `20`, the second reopens
it, and both check that the original two RPN strings are still the only
values on the stack, in the original order. At editor entry, after Save and on
reopen, the host reads the live KOS block headers and trailers, checks that the
blocks are disjoint and verifies the writable and code page mappings. The
report records the total allocator footprint, its aligned page pool and the
separate Port 1 code pages. The temporary SRAM captures are discarded.
The diagnostic `RUN.HP` program
keeps the writable and code mappings installed after Notebook exits. Stock
moves an RPL object before the second native call. That call checks the two
first-level descriptors, the mapped image hash and a checksum over every KOS
page (including the second-level tables) before restoring the original slots
and releasing the allocations. Save and reload both exercise this path.

The `AFTERGC.HP` run starts from the saved note. Its first native call sets up
the mappings and returns to Stock. After collection the second call rechecks
the leased pages, obtains the current Stock stack bounds and execution roots,
and enters Notebook. An editor SRAM capture records the tagged object's
addresses before and after the move. The screen must show the saved text
`20`. Key events append a second `2` and save the note. After the leases are
released and the calculator returns to Stock, the HOME string must contain
the version header and the new text `202`.

The live-editor case builds a private copy of the installed Notebook example.
After the first edit its test hook releases the display and yields to Stock.
The launcher keeps the editor stack, heap, UI state and a small ARM return
routine in leased pages. After Stock moves the tagged object, the second
launcher call validates the leases and refreshes the stack bounds and roots
before resuming the same editor. Its focused input must display the unsaved
digit `2` while HOME still lacks HPCNOTE. Further input and Save must produce
`20` and a normal Stock return. The distributed example has no test hook.

A second launch asks KOS for 35 aligned pages. On partial allocation the
loader releases every acquired block before installing any mappings. The test
reacquires all those block sizes together and releases them again. Stock GC
runs, and the private RPL result remains `124277` for admission refusal.

The next process runs the same application image with 20 KiB of writable
memory advertised to the runtime, including its 8 KiB stack. Notebook returns
1 when initialization runs out of memory. The fixture restores the mappings,
checks every KOS release, reallocates and releases equivalents, then checks
the application status. A distinct RPL result identifies this failure run.

On relaunch the original 32 KiB program must show `20` in the editor.
Key events append a second `2`, export the edit to the FAT16 card, activate
the Port 0 backup button and exit. A fresh Stock session recalls `:0:HPCNOTE`.
The backup must contain `202` and HOME must still contain `20`. The card
verifier reads `HPCNOTE.TXT` and a pre-existing file and checks their bytes.
A fresh editor launched from the recall state displays `20`. The test selects
Port 0 restore and Save, exits, and verifies that HOME now contains `202`.

The Stock verifier checks the versioned HOME string, GC witness, RPL return
and two settled Stock frames after each application exit. It also checks the
editor pixels on successful launches. The GC witness covers collection before
entry, after exit, and after partial allocation refusal. See `report.json` for
the phase results.
