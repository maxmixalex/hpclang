# Native notebook

A C application combining the declarative UI, physical keyboard text input,
calculator civil clock and owned native string objects. Build with the installed
SDK as described in its getting-started guide. HP39 models additionally require
the Aplet envelope. Local host storage tests cover both backend choices. The
relocated SDK build covers all six launchers and three HP39 Aplet packages.
Recorded original-ROM emulator acceptance covers primary persistence on all
six models, Port 0 backups on HP48gII/HP49g+/HP50g and SD export on HP49g+/HP50g.
These results do not establish physical-device or complete release acceptance.

The application view and event update functions are shared with tests rather
than duplicated in a test-only screen. Host UI tests exercise both 64- and
80-row displays, the maximum note length with all Port controls present,
controlled edits, Save/Restore and service failures. Storage and clock services
are simulated in that UI test; separate Stock integration fixtures exercise
native persistence across repeated launches.

Use the arrow keys to focus controls, Alpha to enter text and Enter to activate
buttons. Save writes the current note; Reload replaces edits only after a
successful read. Exit or ON returns normally without saving further edits.
Saving the same note again leaves the existing Aplet or HOME record in place.
The displayed clock is sampled on entry and by Refresh clock, not continuously.

Save, Reload, Backup, Restore and Export explain common failures such as full storage,
read-only storage, insufficient memory and unavailable services. Failed operations
retain the current edit buffer. Resolve the reported condition and retry; an
unknown failure includes its numeric error code. Export can leave a partial file
as described below, so inspect it before removing it to retry.

HP39 Stock saves in this Aplet's custom data. Its template persists that value
when the Aplet exits normally. Classic Stock stores a string named `HPCNOTE` in
HOME, preserving the current directory. The string has a versioned application
signature. Foreign data at either destination is rejected without replacement;
the initial empty HP39 Aplet list is treated as an unused destination. There is
no automatic write on startup and no replacement of unrelated calculator data.
Unsupported launch contexts report an error while retaining the editable note.

The bounded note holds at most 191 bytes. Invalid UTF-8 and control characters
are rejected on both load and save without changing the note. UTF-8 bytes are preserved inside the
native string; this does not translate them to the Stock character encoding.
This example's small ASCII font shows its fallback glyph for other characters.

## Native Port backups

For ports whose capability query reports backup reads, the view offers a
Restore button. Backup is enabled when creation or replacement is available.
The backup name is `HPCNOTE` and its value uses the same validated record as
the primary store. Restore changes only the edit buffer; Save explicitly
copies it into the primary Aplet/HOME destination. A failed restore retains
the edit buffer. Backup does not automatically save the primary destination.

Backup reads the existing note before choosing creation or replacement. Repeating a
backup with identical text succeeds without writing to the port. On Flash this
preserves space for the next changed note.
An existing foreign record is rejected. A port with creation but no replacement
reports `Backup already exists` when the note has changed. Choose another writable
port to keep the new version. Restoring from an empty port reports `No backup on this port`. There is no
delete-and-recreate fallback. These controls follow the public Port capability
mask. On HP49g+ and HP50g the current ARMToolbox launcher supports replacing
a self-contained Port 1 note from an earlier launch. The independent editor
can restore a Port 1 note while its own image occupies that port.
HP49g+/HP50g Stock Port 2 supports backup creation and transactional
replacement. The default build consumes erased tail space. A full port
returns `ENOSPC` even if it contains deleted records. The example preserves
the editable note on failure.

Host tests cover operation selection and rejected writes for all three port
indices using simulated service capabilities. The `notebook-backup` Stock fixture creates a backup, restores it after
relaunch, replaces it and removes it on a third launch. It checks that HOME
retains the primary note and that the removed backup can no longer be read.
HP48gII exercises Port 0. HP49g+ and HP50g use distinct texts under the same
backup name in Ports 0, 1 and 2, checking that each restore reads its own port.
The UI fixture separately checks primary persistence and pixels,
including all three HP39g+ launches with the model-specific build.

### Optional Port 2 recovery in emulation

For HP49g+ or HP50g, add `-DHPCLANG_NOTEBOOK_RECOVERY_ID=1701` to the
model-specific CMake configuration below. Choose an unused library number
from 769 through 1791. Start with a disposable Stock 2.15 emulator image.

1. For the ordinary launcher, install ARMToolbox first with space in the
   first user bank. The independent version runs from Port 1 without it.
2. Transfer the matching `notebook-recovery.hp` or
   `notebook_port1-recovery.hp` to HOME. Store the library in Port 2 using
   `2 STO`, then restart Stock. Both targets share the same library when
   built with the same model, number and SDK.
3. Launch the editor, enter a note and activate **Port 2 backup**. The
   first changed backup requests a reservation of about 8–12 KiB. A conflicting
   startup program or insufficient Stock RAM blocks the reservation before it
   consumes Flash. Loading, restoring and repeating identical text skip this step.
4. On a full port, a changed backup can reuse a deleted tail while keeping
   live objects in place. Leave the library and reservation installed. If
   interrupted, let Stock finish restarting and use **Port 2 restore** to
   check which value survived.

`Port 2 recovery unavailable` means the matching installation could not be
found. `Port 2 recovery blocked` can indicate a live reference or an earlier
configuration program, even with free space. Keep the current edit and use a different
destination if automatic recovery cannot proceed. Scattered gaps may still
leave the port full. The default downloadable bundles omit this option.

## Build resources

Copy the installed `share/hpclang/examples/notebook` directory to your own
application directory. With ATfE on `PATH`, configure one build per calculator:

```sh
cmake -S notebook -B build/notebook-hp39gs \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake \
  -DCMAKE_PREFIX_PATH=/path/to/sdk \
  -DHPCLANG_BUILD_MODEL=hp39gs
cmake --build build/notebook-hp39gs
```

Use the corresponding model name for another calculator. `notebook.hpc`,
`notebook_port1.hpc`, the raw `.bin` and `notebook-launchers/memory.json` are not transfer files.

### Install on the calculator

For HP48gII, HP49g+ and HP50g, transfer the matching
`notebook-launchers/<model>.hp` in binary mode. Follow the installed
`docs/getting-started.md` section **Transfer and launch on HP48gII, HP49g+ or
HP50g**: HP48gII uses ARMToolbox48 in Port 0; HP49g+/HP50g use ARMToolbox
in Port 2. Recall the transferred Notebook object in RPN mode and launch
it from **ARMTo → PrRUN**.

Download both experimental HP48gII launchers in the
`notebook-hp48gii-independent` archive from a successful **CI / Core runtime**
run, or build them from the SDK.

For the experimental independent HP48gII HOME launcher, configure the model
as `hp48gii` and build `--target notebook_independent_program`. Transfer
`notebook-independent.hp` in binary mode to HOME, recall it in RPN mode and
press EVAL. The editor reads the existing HOME note. ON returns to Stock
with the user's stack values in place. This HOME launcher supplies a
read-only object store. Use the production launcher above to save edits.

For an experimental HP48gII launcher that saves the HOME note, build
`--target notebook_independent_port0_program`. Transfer
`notebook-independent-port0.hp` to HOME under the name `ENTRY48`. In RPN
mode, run `'ENTRY48' RCL 'ENTRY48' PURGE :0:NOTES STO` to install it in
Port 0. Run `:0:NOTES RCL` and press EVAL to open the editor. You can
choose another Port 0 name and use it in both commands.

The default Notebook build does not produce an HP39 Aplet. Prepare the
external HPGCC39 resources as described in the installed
getting-started guide, then wrap the existing launcher:

```sh
python3 /path/to/sdk/share/hpclang/tools/package-aplet.py \
  build/notebook-hp39gs/notebook-launchers/hp39gs.hp \
  build/notebook-hp39gs/notebook-aplet/hp39gs \
  --assets /path/to/prepared-hpgcc39/data --name "Notebook" --author hpclang
```

Use the same model in all paths for HP39g+ or HP40gs. Use the directory
records, Aplet, Reset program and support library as described in the HP39
transfer instructions. Do not send the intermediate `.hp` by itself.
Keep the same installed Aplet across launches: it owns the save. Its
**Reset** view clears its custom data, so use **Exit** or **ON** when you
want to keep the last save.

### Experimental independent HP39/40 Aplet

Download `notebook-hp39gplus-independent`, `notebook-hp39gs-independent` or
`notebook-hp40gs-independent` from a successful **CI / Core runtime** run.
Choose the archive for your calculator, extract it and transfer all four files
together. This Aplet runs without library 275.

To build the same files from the installed SDK, configure the prepared Stock
assets and build the independent target:

```sh
cmake -S notebook -B build/notebook-hp39gs \
  -DHPCLANG_NOTEBOOK_APLET_ASSETS=/path/to/prepared-hpgcc39/data
cmake --build build/notebook-hp39gs --target notebook_independent_aplet
```

Transfer the four files in `build/notebook-hp39gs/independent-aplet/` together.
The experimental Aplet appears as **HPC Notebook** in the Stock library and
opens with the example note `Seed42`. Use ENTER to open the editor and save
before exiting. The same target works with the hp39gplus and hp40gs model
profiles. Its page layout is qualified for this example.

Earlier downloads used the name **EntryProbe**. Open that Aplet to read
its saved note. The new **HPC Notebook** Aplet saves notes separately.

HP39 Stock provides Aplet-owned persistence, not HOME or Port backups in
Notebook. HP48gII provides HOME and Port 0 but no Port 1/2 or SD export.
HP49g+/HP50g use HOME, expose the native Port operations permitted by the
current launch, and support export to a writable FAT SD card. A successful
USB transfer does not establish media availability or data persistence.

### Independent HP49g+ and HP50g Notebook

On Stock 2.15, download the matching
`notebook-hp49gplus-empty-port1` or `notebook-hp50g-empty-port1` artifact
from a successful **CI / Core runtime** run and extract the three calculator objects and the accompanying PC tool,
`prepare-port1.py`.
For an empty Port 1, use the three files as downloaded. For an occupied Port 1,
obtain the append offset in nibbles with `hpclang_port1_append_offset()` and
use the [Python preparation tool](prepare-port1.py) with the original download.
On Stock 2.15, `1 PVARS` lists the port contents, but its free-space figure
is rounded. Do not use that figure to calculate the offset.

If Port 1 contains only ordinary named backups of strings or lists of strings
and characters, you can measure the offset in RPN mode. For each name listed
by `1 PVARS`, recall its stored value and run `BYTES`. For example,
`:1:NBPAD RCL BYTES` leaves the size in bytes on level 1 and a checksum on
level 2. Enter the backup name and its level-1 reading with `--backup`,
once per entry. Keep any half byte. For example, an HP50g with a single
4513.5-byte list named `NBPAD` uses:

```sh
python prepare-port1.py DATA.HP OCCUPIED.HP --backup NBPAD 4513.5
```

The tool counts the backup headers and name characters. That list occupies
9061 nibbles. A 4505-byte string named `NBPAD` occupies 9044 nibbles on
HP49g+. Use the exact name as stored, including case. If the port includes
libraries, other object types or names outside printable ASCII, use the SDK
query. For an SDK-reported offset of 8321, run:

```sh
python prepare-port1.py DATA.HP OCCUPIED.HP --offset 8321
```

In step 1 transfer `OCCUPIED.HP` as `LEASRC`. Use the downloaded `USER.HP`
and `COPY.HP` in step 2. Keep the Port 1 layout unchanged between measuring
and installing. If the layout changes, measure again and prepare a fresh file.
The installer needs space for the padded image. If `1 PVARS` lists `NBLSE`,
stop before installing. The `--backup` option checks the names you supply.
With `--offset`, check the names on the calculator yourself.

To build the objects yourself, configure the installed example for `hp49gplus` or `hp50g` and build
`--target notebook_independent_program`. The experimental target produces
three binary objects in `notebook-independent/` for the selected model on
Stock 2.15. It defaults to an empty Port 1. For an occupied Port 1, set
`-DHPCLANG_NOTEBOOK_PORT1_OFFSET=<nibbles>` to the known offset of the chain
terminator from the start of Port 1. An SDK application can read this value
with `hpclang_port1_append_offset()` from `<hpclang/port.h>`. Supply the exact
offset, including an odd value. The packager pads the image to the next page.

The independent editor runs from Port 1. Its `notebook_port1.hpc` build uses
`hpclang_target_port1_resident` to keep Restore available and disable Port 1
record writes while the image is mapped. Use the normal ARMToolbox launcher
if you need to save a backup on Port 1.

1. Transfer `DATA.HP` in binary mode to HOME as `LEASRC`. In RPN mode run
   `HOME LEASRC :1:NBLSE STO`. After a successful store, run `'LEASRC' PURGE`
   to release the temporary HOME copy.
2. Transfer `USER.HP` as `NBUSER` and `COPY.HP` as `CKCOPY` to HOME.
3. Run `HOME 'NBUSER' RCL CKCOPY EVAL` to open the editor. Save a note, exit
   with ON and repeat the command to reopen it with the caller's stack preserved.

On HP49g+ and HP50g Stock 2.15, the default independent editor requests nine aligned
RAM pages for writable data and page tables. The launcher tries one KOS block
first, then smaller blocks if allocation or alignment requires it. In the
fresh-ROM emulator tests, Save and reopen each used 40,980 bytes of KOS heap
and released the entire block on exit. The installed `NBLSE` record occupies
additional Port 1 space, with padding determined by its installation offset.

For a customized editor, the packager accepts up to 20 KiB of HPC1 static data.
The writable mapping starts at 32 KiB and grows in 4 KiB pages to leave at least
24 KiB beyond static data for startup, the stack and the application heap.
The optional recovery build reserves one additional 4 KiB page for a sector
buffer during backup. Its writable mapping starts at 36 KiB.
Larger builds require more free calculator RAM at launch. The separate
low-memory regression uses a 20 KiB mapping.

### Application sizing

Notebook uses picolibc's minimal formatter for status messages and writes
the fixed-width clock digits directly. If you add conversions that need
field widths or floating point, select a formatter that supports them in
the example's CMake target.
Its UI arena reserves the controls advertised by the current launch context:
10 base nodes, two per readable Port, and one for file export (17 at most),
with 512 bytes per text buffer. Card removal does not change this reservation.
Use `-DHPCLANG_BUILD_MODEL=hp39gplus` when building for the original HP39g+;
the model-specific SDK build removes services absent on that calculator.

## File export

When stream storage is available, Export creates `/HPCNOTE.TXT` in the active
filesystem, containing the current UTF-8 note followed by a newline. It does
not overwrite an existing file. Move or remove a previous export using the
filesystem tools before exporting again. Service availability does not promise
that a writable SD card is present.

When the SD card reports too little space for the note and its newline, Notebook reports `Export: storage full` before creating the file. Free space and retry Export.
If a write or close fails after creation, check the card for a partial `HPCNOTE.TXT` before retrying.
The write loop handles short writes and interruption, always closes the file
and reports write or close errors. A failed export can leave a partial new
file; it is not a transactional file replacement. The application leaves that
file for inspection rather than deleting a path after a possible media change.
The edit buffer and primary native object are unaffected. Host fault tests
cover these cases. The `notebook-export` Stock fixture passes two HP49g+/HP50g
ROM-emulator launches with a raw FAT16 card: UTF-8 output survives relaunch,
repeated export refuses replacement, and independent host reads verify the
output and a retained sentinel. Physical-card acceptance remains separate.
