# Build an application with the installed SDK

The initial M8 SDK is a relocatable source package. It includes public headers,
runtime sources, generated fonts, CMake integration and launcher packaging tools. The
runtime library is compiled once in each application build with the selected
toolchain. The default Stock launchers use external ARMToolbox libraries. The installed
Notebook example also provides model-specific experimental launchers. Obtain
the historical libraries and calculator firmware separately.

Read [API contracts and ownership](api-conventions.md) for result conventions,
versioned structures and C/C++ resource lifetimes before combining services.

## Requirements

- CMake 3.20 or later and a supported build tool, such as Make or Ninja.
- Arm Toolchain for Embedded (ATfE); the verified version is 22.1.0.
- Python 3 for the HPC1 packer; no third-party Python modules are required.

Use the ATfE compiler and its matching libraries. A generic desktop Clang alone
does not supply the required embedded C/C++ runtime. Add the ATfE `bin` directory
to `PATH` before configuring an application. A virtual environment can provide
Python without changing the system installation.

## Install

From an hpclang checkout:

```sh
git lfs pull
cmake -S . -B build/sdk-install
cmake --install build/sdk-install --prefix /path/to/sdk
```

Installation itself needs no compiler. The package is under
`/path/to/sdk/share/hpclang` and can be moved together with its prefix.
The font source bundle and its upstream notices accompany the generated assets;
installation rejects an unresolved Git LFS pointer. Application builds do not
parse that archive. Font redistribution remains subject to the selected face's
terms; see the installed `docs/licensing.md` and `runtime/fonts/fonts.zip`.

## Distribute or unpack the SDK

Open a successful **CI / Core runtime** main build and download its `verified-sdk`
artifact. The main workflow sets a seven-day retention period for the SDK. The browser download
contains `hpclang-sdk.zip`. [Main SDK builds](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess)

With GitHub CLI, substitute the run ID to fetch the inner ZIP directly:

```sh
gh run download RUN_ID --repo maxmixalex/hpclang --name verified-sdk --dir release
```

To package a local installation instead, run
`python3 tools/package-sdk.py --prefix /path/to/sdk --output release/hpclang-sdk.zip`
from the checkout. Extract either distribution into an empty directory using CMake.
This preserves executable permissions for SDK tools on Unix:

```sh
cmake -E make_directory /path/to/unpacked-sdk
cmake -E chdir /path/to/unpacked-sdk cmake -E tar xf /absolute/path/to/release/hpclang-sdk.zip
```

Use `/path/to/unpacked-sdk` as the prefix in the build commands below. The
archive contains `share/hpclang` and `hpclang-sdk-manifest.json`, which lists
file sizes, SHA-256 hashes and normalized file modes. The packer prints the
archive SHA-256. It excludes the checkout and build directories, uses fixed
entry timestamps and stores entries without ZIP recompression so archive bytes
do not depend on source timestamps, installation path or zlib version. The
bundled font archive remains compressed. Symbolic links in an installation are
rejected; package a normal `cmake --install` output.

For a CI distribution, compare `cmake -E sha256sum release/hpclang-sdk.zip`
with **Verified SDK** in the **CI / Core runtime** run summary before extracting.
The summary gives the tested commit and the digest of the inner SDK ZIP.
Older runs print that digest in the **Verify installed SDK with external
applications** step.

The SDK acceptance check configures two clean CMake build directories and installs
each into its own prefix. Core CI installs the second copy from a fresh Git
checkout with Windows-style automatic newline conversion enabled. The check
changes the second installation's file timestamps,
compares the archives byte for byte, validates the manifest and builds the external
examples from the unpacked distribution after removing both installations.

To keep the exact ZIP used for those builds, run the check from the checkout
with `ATFE` set to the toolchain directory. With the prepared HP39 resources,
this also checks C and C++ Aplet packaging. The output ZIP is replaced only
after verification succeeds.

```sh
python3 tests/sdk/check.py --output-archive build/hpclang-sdk.zip \
  --aplet-tool /path/to/hp2aplet --aplet-assets /path/to/prepared-hpgcc39/data
```

## Build the C and C++ examples

Copy `share/hpclang/examples/hello` from the installation to a separate
application directory. Configure using the installed toolchain and package:

```sh
cmake -S hello -B build/hello \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake \
  -DCMAKE_PREFIX_PATH=/path/to/sdk
cmake --build build/hello
```

This produces `hello_c.elf`, `hello_c.hpc`, `hello_cpp.elf` and `hello_cpp.hpc`,
plus `hello_c-launchers/` and `hello_cpp-launchers/` with all six model launchers.
For HP39g+, HP39gs or HP40gs, [prepare the Aplet assets](#package-an-hp39-aplet)
and add `-DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data` when configuring.
The default build then also produces `hello_c-aplet/<model>/` and
`hello_cpp-aplet/<model>/`. Transfer one complete folder for your calculator. When you run the example,
look for **Hello C** or **Hello C++** for about two seconds. The calculator
then returns to the original system automatically.

HPC1 is the common application format, not a calculator transfer file. A
model-specific build uses the same format but is not portable to another model.
Each launcher directory contains raw `.bin` images and wrapped `.hp` objects.
Launcher packaging compresses the embedded application when this reduces its
size, then the bootstrap expands it directly into the application's code pages.
This reduces the memory occupied by the installed object while the app runs;
the public `.hpc` file stays HPC1. `MinSizeRel` uses Clang's `-Oz` for C/C++.
Compression does not remove the need for enough free calculator RAM for code,
data, the application heap and stack.

For a memory-constrained calculator, configure a separate build directory with
`-DHPCLANG_BUILD_MODEL=hp39gplus` (or `hp39gs`, `hp40gs`, `hp48gii`, `hp49gplus`,
`hp50g`). This enables whole-program optimization with a fixed device model,
allowing the linker to remove unreachable services while keeping the same source
and public APIs. The default is `universal`. Model-specific builds package only
the selected model's launcher; requesting another launcher is a configuration
error. Runtime startup rejects a mismatched calculator before constructors or
application code run. Use separate build directories for different models.

HP48gII/HP49g+/HP50g use the wrapped object with the corresponding installed
ARMToolbox library. HP39g+/HP39gs/HP40gs need an additional Aplet envelope;
the `.hp` file is an intermediate input, not a directly installable Aplet.
`hpclang_target_aplet` creates that envelope when supplied with the prepared
historical Aplet resources described below. For a first interactive program,
try the keyboard-driven counter in `examples/declarative-ui-cpp`.

The installed `examples/hpgcc-timer` directory demonstrates the supported
historical `hpsys.h` timing calls with an ordinary external CMake application.
It measures a short delay, draws the duration and returns. Its README explains
the units and the boundary between historical timer calls and hpclang rendering;
it does not imply complete HPGCC compatibility.

`examples/hpgcc-window` uses `winevent.h` and `wintimer.h` to repaint a moving
rectangle through HPG, then quit after twenty 50 ms timer callbacks. Check
`hpclang_win_error()` after the loop: historical void calls latch failures.
Callbacks borrow their application data through synchronous dispatch. The
installed-SDK gate also builds this source as C++23 and packages all three HP39
Aplet variants. `winkeys.h` also supplies typed-key/modifier events, while
`win.h` includes the persistent control adapters. This small example exercises
events, keys and timers; see the [migration guide](migration.md) for control
ownership and adapting historical applications to 64/80-line screens.

`examples/hpgcc-console` combines C `printf`/`puts`, C++ `std::printf` and HPG
graphics, edits a name in a 16-byte buffer, reads a count and a value, prints
their product, then waits for a key before returning.
Including `hpconio.h` enables
lazy calculator-byte output without replacing standard C/C++ function names.
The same header can appear in multiple translation units. Explicit
`hpclang_stdio_bind` callbacks take priority over the historical default.
The bounded editor takes an explicit capacity and supports backspace and ON
cancellation. `hpstdio.h` provides `readint/readdouble` and the unsigned,
hexadecimal and 64-bit integer variants. These use a 31-byte edited line and
report conversion/input errors through `errno` and stream flags. They accept
numeric prefixes; use the clean text-input parsers for whole-line validation.
Historical `gets/_gets` call aliases accept fixed `char` arrays in C and C++;
use `hpclang_hpgcc_gets(buffer, capacity)` for pointers or dynamic buffers.
Legacy decimal formatting is explicitly selected per application translation
unit with `HPCLANG_HPGCC_LEGACY_FORMAT=1` before the compatibility include.
Omitted/zero preserves standard formatting. See the [migration guide](migration.md)
for the distinct legacy grammar, shared settings and bounded output entry points.

An application CMake file uses:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_application LANGUAGES C CXX ASM)
find_package(hpclang CONFIG REQUIRED)
hpclang_add_application(my_application main.cpp)
target_compile_features(my_application PRIVATE cxx_std_23)
hpclang_target_launchers(my_application MODELS hp49gplus hp50g)
```

`hpclang_add_application` supplies the startup, runtime library, linker script
and HPC1 packaging step. `hpclang_target_font` selects packaged font subsets;
the installed examples demonstrate `STATIC_AUTO` with `HPCLANG_UI_TEXT`.
The C++ profile has no exceptions or RTTI. Declare external dependencies in the
application rather than referring back to an hpclang checkout.

`hpclang_target_launchers` is optional. Omitting `MODELS` builds all six
launchers for a universal build, or just the selected model for a fixed-model
build. An explicit list limits the output. It uses the selected compiler's matching
LLVM linker and binary tools and shares its bootstrap builder with repository
E2E. Changing the payload or bootstrap sources, or removing an output file,
causes CMake to regenerate the launchers.

For a fixed application RW arena, configure both admission and ceiling:

```cmake
hpclang_target_launchers(my_application MIN_RW_BYTES 36864 MAX_RW_BYTES 36864)
```

This requires 36 KiB of application RW; the complete launcher also needs code
and startup/workspace pages. Inspect the generated `memory.json` and follow
[Memory budgets and package sizes](memory.md) to choose a budget, understand
serialized sizes and validate allocation/return behavior on your targets.

## Own calculator objects in C++

`<hpclang/object.hpp>` provides the C++17 `hpclang::owned_object` for independent
calculator-object snapshots. It has no allocation of its own, exceptions or
RTTI. The underlying C operation can allocate and reports errors through its
return value and `errno`.

```cpp
#include <hpclang/object.hpp>
#include <cstdint>

hpclang::owned_object value;
if (value.receive([](auto **out) {
        return hpclang_object_create_integer_i64(42, out);
    }) != 0) {
    return 1;
}
std::int64_t answer = 0;
if (hpclang_object_integer_i64(value.get(), &answer) != 0)
    return 2;
```

The owner automatically releases its snapshot on normal scope exit. Move it to
transfer ownership; copying is disabled. `get()` borrows the snapshot, `reset()`
releases it, and `release()` transfers responsibility back to a C caller.
An explicit raw-pointer constructor adopts an already-owned C result. Never
adopt a borrowed pointer or put one snapshot in two owners.

`receive()` passes an initially null output pointer to a nonthrowing producer.
On failure, the old snapshot and the producer's `errno` are preserved. On
success, it replaces the old snapshot. The producer must return a new owned
snapshot, not the owner's existing pointer. This works with constructors,
object-store reads, Port reads and composite extraction without duplicating
their C APIs. The producer may read the old snapshot while building the new one.
Native-service availability and numeric/encoding rules remain those of the C
API; owning a snapshot does not grant access to a native RPL stack on HP39.

See `examples/object-cpp` for a complete C++17 application. Automatic local
cleanup applies to normal returns; `exit()` does not unwind local C++ objects.

For byte streams, `<hpclang/storage.hpp>` supplies move-only `owned_stream`
and `owned_stream_directory` owners. The installed `examples/storage-cpp`
is a standalone C++17 application that opens `README.TXT` on an HP49g+/HP50g
FAT SD card and checks reading and both close results. Cleanup on an early
return preserves `errno`; call `close()` explicitly when its result matters.
The owners retain the C backend's model and media requirements.

### Own directory handles and iterators

`<hpclang/object-store.hpp>` adds `owned_object_store` and
`owned_object_store_iterator`. They are `std::unique_ptr` aliases with the
matching C close operations, allocate no storage of their own, and preserve
`errno` when closing. The C services still determine model/context availability.

```cpp
#include <hpclang/object-store.hpp>

hpclang::owned_object_store home{hpclang_object_store_home()};
if (!home)
    return 1;
hpclang::owned_object_store_iterator entries{
    hpclang_object_store_iterator_open(home.get())};
if (!entries)
    return 2;
home.reset(); // Entry metadata is an independent snapshot.
```

Use the C iterator/read/write functions with `get()`. Names remain explicit
calculator bytes; these wrappers do not reinterpret them as UTF-8. A child
directory handle also owns its logical path independently of its parent handle.
Move owners to transfer responsibility, or use `release()` to transfer it back
to C. Never adopt a borrowed pointer or call `reset(owner.get())`.

For failure-preserving replacement, construct a temporary owner from the new C
result, check it, then `swap()` it into the old owner. Calling `reset()` with a
failed null result would close the old handle. Local scopes clean up on normal
return; explicitly reset owners before `exit()` or `_Exit()` if they must close
before termination.
Global-object destruction follows the runtime's ordinary exit handling.

## Public API conventions

Use the installed headers as the contract for the SDK revision you build with.
The C interfaces use `hpclang_` names and opaque handles; C++ helpers live in
`hpclang` and retain the underlying C service's model and launch requirements.
Rebuild application sources against the installed SDK. Its source compatibility
does not make historical HPGCC binaries or private runtime structures compatible.
The reviewed declarative C UI interface is accepted for M8.2/M8.3; see the
[UI guide](declarative-ui.md) for its supported behavior and resource scope.

| Boundary | Application rule |
| --- | --- |
| Results | Follow each function's declared convention. Status calls commonly return zero or minus one; iterators can return one for an entry and zero for exhaustion. Pointer factories signal failure with null. Do not treat every nonzero result as failure. |
| Errors | Read `errno` only after the operation signals failure, and save it before cleanup or another call if needed. Success need not clear an earlier error. Output preservation and rollback are guarantees only where the specific API documents them. |
| Versioned records | Zero-initialize the record, then set its `size` to `sizeof record` and its `version` to that record's named version constant before calling the API. Follow that header's supported-version rules rather than assuming every record uses the same version. |
| Ownership | Pair each owned C result with its documented release function, or adopt it into the matching C++ owner once. `get()` borrows; `release()` transfers cleanup responsibility. Borrowed callback data, fonts and surfaces must outlive every user. |
| C++ execution | Use the SDK's C++17, no-exceptions/no-RTTI profile. Callbacks supplied to `noexcept` helpers must not throw. Normal scope exit runs destructors; `exit()` and `_Exit()` do not unwind automatic owners. Explicitly check operations such as stream close when cleanup success matters. |
| Availability | Device capability queries and per-port operation masks describe implementation and launch context. They do not reserve memory, guarantee media or promise that the next operation succeeds. Check that operation's result, too. |

For example, a port descriptor starts as:

```c
struct hpclang_port_info info = {0};
info.size = sizeof info;
info.version = HPCLANG_PORT_INFO_VERSION;
if (hpclang_port_query(0, &info) != 0)
    return -1;
```

Include `<hpclang/port.h>` for this example. A successful query can report an
absent port with zero operation masks. Object and port names remain raw
calculator bytes unless a particular API explicitly specifies UTF-8; ownership
does not change their encoding. See the [migration guide](migration.md) for
numeric, text and legacy-call boundaries.

For a named backup, check the operation you intend to use in `info.available`.
`HPCLANG_PORT_CREATE_BACKUP` permits creating a new name. Updating an existing
name requires `HPCLANG_PORT_REPLACE_BACKUP`. For example, Notebook can store
its first backup on a create-only port, then restore it or repeat a backup of
the same text. To keep a changed draft, use another writable destination.

### Recover Port 2 writes

Normal Port 2 access on HP49g+ and HP50g finishes recognized interrupted
writes. Check `HPCLANG_PORT_RECOVER` before requesting the same check explicitly
with `hpclang_port2_recover()`. A clean port needs no Flash writes. Deletion
alone leaves the old bytes in place.

#### Experimental automatic space recovery

For Stock **emulation** on HP49g+ or HP50g, add this call after
`hpclang_add_application`. Here the application target is `autosave` and the
selected calculator is HP50g.

```cmake
hpclang_target_flash_recovery(autosave hp50g 1701)
```

Choose an unused library number from 769 through 1791. The build produces
`autosave-recovery.hp` alongside the application. Keep this pair together.
Start with a disposable emulator image. If you use ARMToolbox, install it
**first**, with the first user bank free. On both tested ROMs, installing
ARMToolbox in the last bank prevented the application from starting. The
Port 1 resident launcher can run independently of ARMToolbox.

Install the recovery library in Port 2, restart Stock and call
`hpclang_port2_enroll()` once from the application. This reserves a
blank area of about 8–12 KiB in addition to the library. An occupied slot
returns `EEXIST`, even after a successful enrollment. The write path checks the
installed library and reservation independently. A different build may require
a different library. Keep the enrolled library and reservation in place.

Use the ordinary backup and inactive library APIs. An enrolled create or
replacement can free a run of deleted records at the end of a bank if a direct
write runs out of space. When a backup is the last live record in its bank,
a replacement can also reuse the deleted space immediately before it. This
helps when repeated saves of the same note have filled the port. The new
backup and end marker must fit in the first 4 KiB sector of the reclaimed
region. Other live records keep their addresses.

Even with free space, a power cut during replacement can leave two copies
until recovery completes. Stock can then run an earlier CONFIG twice. Before
reserving space and again before creating or changing a record, the service
checks all three ports and returns
`EBUSY` for an unrecognized earlier configuration program. The same check
covers a replacement library introducing such a program. On a fresh image,
choose an unused number below that library's number.

The application needs a 4 KiB scratch buffer. Stock needs enough free RAM for
the recovery library plus 4 KiB. If enrollment or a write fails with `ENOMEM`,
free some RAM and retry. A reference into a region to reclaim can give `EBUSY`. An unknown
mapping or a possible native pointer can also prevent reclamation. Scattered
gaps and the banks holding the recovery service are excluded. Handle
`ENOSPC` even when some records have been deleted.

On restart, the library's configuration program can finish an interrupted
erase or replacement. After a repair Stock restarts once to rebuild the
library list. Stock must have enough free RAM to run recovery. The user's
`STARTUP` remains available. Read the saved value again after interruption
before deciding whether to retry. These tests use the original ROMs in
emulation. Physical Flash timing and recovery on real hardware remain unverified.

To stop automatic recovery permanently for this installation, call
`hpclang_port2_unenroll()` from its matching application. Allow recovery to
finish first. A pending operation can return `EBUSY`. A successful call
disables the service and leaves the library, reserved space and user data in
place. Repeating it returns `ENOENT`. The same occupied slot cannot be enrolled
again. Use an application built without the recovery helper for ordinary
append-only writes after retirement.

To try this with the installed Notebook example, add
`-DHPCLANG_NOTEBOOK_RECOVERY_ID=1701` to its HP49g+ or HP50g configuration.
Use the matching `notebook-recovery.hp` or `notebook_port1-recovery.hp` from
that build. Follow the installation order above. The first changed **Port 2
backup** requests enrollment. Normal downloads leave this option disabled.

### Find a classic Stock library

On HP48gII, HP49g+ and HP50g, `hpclang_library_query(number)` returns flags
for a 12-bit library number. Check for `-1` before testing
`HPCLANG_LIBRARY_REGISTERED` (system catalog) or
`HPCLANG_LIBRARY_HOME_ATTACHED` (HOME attachment). Zero means neither list
contains the number. A library stored in a port can have this state; use the
port iterator to find its stored record. HP39 and launches without a classic
Stock context report `ENOSYS`.

For a complete binary `.hp` library file in memory, call
`hpclang_port_library_import_file(data, bytes)` with the file's full byte length.
The SDK checks the `HPHP49-C` header and extracts the library's native length.
To save a library as a transfer file, get its byte count with
`hpclang_port_library_export_file(snapshot, NULL, 0)`, allocate that many bytes,
then call the same function with the buffer and its capacity.
An application carrying a packed native library can import it with
`hpclang_port_library_import(payload, nibble_count)`. Supply the DOLIB
payload starting at its prologue, with the low nibble first in each byte.
The importer checks the record length and CRC and returns an owned snapshot.
Use `hpclang_port_library_number(snapshot)` to read its ID before storing it.
Use `hpclang_port_library_title(snapshot, NULL, 0)` to query the title length
in calculator bytes. Pass a buffer of that size to copy the title, which may
contain zero bytes.
To keep a copy outside the calculator port, query the length with
`hpclang_port_library_export(snapshot, NULL, 0)`. On success, allocate
`(nibbles + 1) / 2` bytes and call export again with that buffer and its
byte capacity. Keep the nibble count alongside the bytes for a later import.
The same call works on a snapshot retrieved from a port.
Pass it to `hpclang_port_library_create(port, snapshot)` to store the library,
then release the snapshot with `hpclang_object_release`. Catalog registration
and HOME attachment are separate operations. To check which RAM copy Stock
uses, call `hpclang_port_library_is_registered(port, id)`. It returns 1 for
the registered copy, 0 for a missing or different copy, and -1 on error.
Use port 0 on HP48gII, HP49g+ and HP50g, or port 1 on HP49g+ and HP50g.

Only install libraries you trust. On HP49g+ and HP50g, Stock can discover
a new library in any of the three ports during restart and run its
configuration program. That program can change HOME and attach the library.
Storing the file in C leaves its configuration dormant until Stock runs it.
After a restart, check the current state with `hpclang_library_query(id)`
before attempting an edit.

On HP49g+ and HP50g, check `HPCLANG_PORT_REGISTER_LIBRARY` in the port’s
available flags before calling `hpclang_port_library_register(port, id)`.
It adds the stored Port 0 or Port 1 copy to the running system’s catalog.
It leaves configuration code untouched. An occupied ID gives `EEXIST`.
Finish edits to that library before registering it. A registered library
cannot be replaced or removed. Registration also ends the fast path for
editing newly appended Port 1 records.

Use `hpclang_port_library_attach(port, id)` to attach a registered RAM copy
to HOME when the port advertises `HPCLANG_PORT_ATTACH_LIBRARY`. Port 1
reuses cached hash and message tables and can now create missing wrappers.
An existing attachment gives `EEXIST`. A missing binding gives `ENOENT`.

Use `hpclang_port_library_detach(port, id)` to remove the HOME attachment.
The binding and cached tables remain. Where the port advertises
`HPCLANG_PORT_UNREGISTER_LIBRARY`, call
`hpclang_port_library_unregister(port, id)` after detaching to remove the
binding while keeping the stored copy. On Port 1, unregistration releases
unused cached table pointers while the catalog still identifies the library.
A live reference to a cached pointer can give `EBUSY`. If unregistration
stops after releasing a table, the library remains registered and a later
attachment can recreate the table pointer. Stock can rediscover a stored
copy on a catalog rebuild. An attached library or the active ARMToolbox
returns `EBUSY`.

Registration, unregistration and allocating wrappers move system data.
On HP49g+ and HP50g, use the current SDK launcher through ARMToolbox 275
PrRUN. The same return checks apply when editing an existing Port 1 record
from an earlier launch. Older launchers can lack the information needed
to move data safely. Check for
`ENOTSUP` if the runtime cannot verify the ROM, launcher or live references. `ENOMEM`
means the C heap cannot fit the plan. `ENOSPC` means Stock lacks space for
the change.

For a complete example, build `examples/port1-install` from the installed
SDK for HP49g+ or HP50g. The `port1_native` launcher stores library 1023,
registers it and attaches it to HOME from C. It reports each partial result
on the stack and can resume with the same library file. The smaller
`port1_install` launcher prepares the file for a UserRPL program that runs
`STO` and `ATTACH` after C exits. Follow the matching instructions in the
example's README. To uninstall this example, use the separate `port1_remove`
launcher. It checks the exact file, detaches the library, unregisters it
and removes its Port 1 record. You can repeat it after a partial uninstall.

On HP49g+ and HP50g, `HPCLANG_PORT_REPLACE_LIBRARY` enables
`hpclang_port_library_replace(2, snapshot)`. The existing library is selected by
its embedded number, even when the new title differs. A registered or HOME-attached
library returns `EBUSY`. Replacing a Port 2 library or named backup with its
exact encoded bytes reuses the existing record, even when the port is full.
A changed record normally needs erased space for the replacement and its
44-byte journal. An enrolled application can also replace a final backup
using the [automatic recovery service](#experimental-automatic-space-recovery).

On Stock Port 0, an exact reinstall of an inactive library succeeds even when it
contains a configuration program or executable tables.

On HP49g+ and HP50g, call `hpclang_port_query(1, &info)` and check the
operation in `info.available`. For example, `HPCLANG_PORT_REPLACE_BACKUP`
lets you replace a self-contained Port 1 backup saved by Stock or by an
earlier launch. The remove flag and the two library edit flags work the
same way for backups and inactive data libraries. A size change moves the
following records, so a reference to a later record can also give `EBUSY`.
If the runtime cannot establish what an object or program references, it
leaves the records unchanged and returns `ENOTSUP`.

For an application that runs directly from a Port 1 record, call
`hpclang_target_port1_resident(my_app)` after `hpclang_add_application`.
That target can read Port 1 and omits record writes to its own port.
The independent Notebook uses this setting. Other targets in the same
build retain the usual launcher checks.

If only `HPCLANG_PORT_EDIT_NEW_RECORDS` is available for edits, finish
editing new self-contained backups and inactive data libraries during
the launch that appended them. Do this before writing to the calculator
stack, HOME, Port 0 or Flash, or appending a record with unclassified
references. A clean Port 2 read leaves this access intact.

An identical replacement needs no allocation in the port. A missing
name or inactive library ID gives `ENOENT`. Registered or attached
libraries give `EBUSY`.

On classic Stock Port 0, `hpclang_port_library_remove(0, id)` removes an inactive
data library. Use
`hpclang_port_library_replace(0, snapshot)` to update it by number, including
changing its title. An empty library or a string-message library may include a
configuration program containing inline characters, strings, reals or complex numbers.
Both standard and extended precision are supported for reals and complex numbers. The SDK can
replace or remove these inactive libraries without executing the program. Check the port
capabilities first, including when launching from Port 0.

Resizing or deleting an older Port 0 backup or library can move newer records.
On HP49g+ and HP50g, a supported Stock launch can move a self-contained data
library if its ID is inactive and nothing refers to it. Expect `EBUSY` for a
registered or attached ID, even in another port, or a known live reference.
Unsupported layouts and library movement on HP48gII give `ENOTSUP`.
A same-size replacement leaves the newer records in place.

Check for `HPCLANG_PORT_REMOVE_LIBRARY` before calling
`hpclang_port_library_remove(2, id)` to remove a stored Flash library. A registered
or HOME-attached ID returns `EBUSY`. Removing the directory entry preserves the
stored bytes, so the operation does not increase free Flash space.

For example, this function counts the libraries attached to HOME. The list
contains each number once, in ascending order, with both flags available.

```c
#include <hpclang/port.h>
#include <errno.h>
#include <stdlib.h>

int home_library_count(void)
{
    int capacity = hpclang_library_list(NULL, 0);
    if (capacity <= 0)
        return capacity;

    struct hpclang_library_info *libraries = malloc((size_t)capacity * sizeof *libraries);
    if (!libraries) {
        errno = ENOMEM;
        return -1;
    }
    int used = hpclang_library_list(libraries, (uint32_t)capacity);
    if (used < 0) {
        int error = errno;
        free(libraries);
        errno = error;
        return -1;
    }
    int attached = 0;
    for (int i = 0; i < used; ++i)
        if (libraries[i].flags & HPCLANG_LIBRARY_HOME_ATTACHED)
            ++attached;
    free(libraries);
    return attached;
}
```

Each list call uses about 1 KiB of temporary heap. If the catalog grows between
calls, the second call can return `ENOSPC` and preserves the output array.
Call the function again to take a fresh count.

## Migrate HPGCC source

See the [migration guide](migration.md) for per-interface decisions, precision,
ownership, text encodings and an application acceptance checklist. This guide
is also installed beside this page in the SDK.

Compatibility is provided by installed headers **and runtime implementations**.
For supported calls, keep the historical include spelling and function calls;
build the source with the hpclang toolchain and CMake package described above.
Do not add an old HPGCC include directory ahead of the SDK headers or link its
precompiled runtime libraries. This is source compatibility, not compatibility
with the old library binaries, startup code or internal structure layouts.

The SDK currently installs `hpgraphics.h`, `hpkeyb49.h`, `hpstdio.h`, `hpconio.h`,
`hpstring.h`, `hpsys.h`, `hptime.h`, `saturn.h`, `satdir.h` and `fsystem.h`. Each exposes its implemented
subset; the presence of a header does not promise every function from every
HPGCC version. An umbrella `hpgcc49.h` is not provided. Replace that include
with the individual headers needed by the application, then resolve remaining
calls against the supported declarations rather than supplying old headers.

Start with a small application and check these migration boundaries:

- Remove application definitions of `int errno`; use `<errno.h>` and the
  SDK runtime's error state.
- Review direct hardware access, inline assembly and assumptions about raw
  calculator addresses separately. Recompilation does not make them portable
  across the six calculator models.
- Check service availability and operation errors in the intended launch
  context. A successful build does not make native RPL or SD services available
  on a model that lacks them.
- HPG default fonts preserve the legacy character cell and byte input, but
  their glyphs need not be pixel-identical. The adapter uses live native fonts
  where supported and packaged newRPL fallbacks elsewhere.
- Rebuild and package the application using the SDK launcher helpers, then
  validate its input, display, persistence and return to the calculator OS.

`examples/hpgcc-timer` is a complete installed-package starting point for
legacy timing, calendar, tone and packed-BCD calls. `sys_playTone2(hz, ms)` uses
milliseconds; `sys_playTone(hz, cs)` uses hundredths of a second. Both block,
restore borrowed sound hardware state and report failure through `errno`.
`sys_bcd2str` returns borrowed text overwritten by its next call.
`sys_slowOn/Off` select economy mode and restore the original host clock;
monotonic timing continues across both transitions. These are profile selections,
not nested scopes, and failures are reported through `errno`.
The example's rendering uses the clean hpclang API;
it demonstrates mixing compatible calls with new services rather than proving
that an arbitrary historical application compiles unchanged.

## Package an HP39 Aplet

HP39g+, HP39gs and HP40gs share the historical HPGCC39 Aplet format, with a
different model launcher inside each package. Supply an extracted HPGCC 1.1
kit with HP39 support. Prepare its calculator resources using the installed helper:

```sh
python3 /path/to/sdk/share/hpclang/tools/prepare-hp39-aplet.py \
  /path/to/extracted-hpgcc39 /path/to/prepared-hpgcc39
```

The installed Python packager writes the transfer bundle. The historical binary
resources, including library 275, retain their original redistribution terms. The SDK helper adds the native Aplet Start/Reset views
and the companion Reset program.

The installed examples below accept the prepared assets directly. For example,
to try the C++ counter, copy `share/hpclang/examples/declarative-ui-cpp` out of
the SDK and run the following commands from the parent of the copy.

```sh
cmake -S declarative-ui-cpp -B build/counter -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake \
  -DCMAKE_PREFIX_PATH=/path/to/sdk -DHPCLANG_BUILD_MODEL=hp39gs \
  -DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data
cmake --build build/counter
```

Transfer `build/counter/declarative_ui_cpp-aplet/hp39gs/` and open **HP Counter**.
For HP39g+ or HP40gs, select `hp39gplus` or `hp40gs` in a fresh build directory.

| Example directory | Aplet name | Folder under the build directory |
| --- | --- | --- |
| `hello` | Hello C or Hello C++ | `hello_c-aplet/<model>/` or `hello_cpp-aplet/<model>/` |
| `declarative-ui` | HP Devices | `declarative_ui-aplet/<model>/` |
| `declarative-ui-cpp` | HP Counter | `declarative_ui_cpp-aplet/<model>/` |
| `hpgcc-window` | HP Window | `hpgcc_window-aplet/<model>/` |
| `tone` | Tone | `tone-aplet/<model>/` |

For your own project, add `APLET_NAME "My application"` to the existing
`hpclang_target_launchers(my_application ...)` call. When `HP39_APLET_ASSETS`
is set, the build packages each selected HP39/40 model. Without the assets
you can still build the launchers.

For per-model settings, a custom author or a historical writer, omit
`APLET_NAME` and use the explicit helper once per model.

```cmake
hpclang_target_launchers(my_application MODELS hp39gs)
hpclang_target_aplet(my_application
    MODEL hp39gs NAME "My application" AUTHOR "My name"
    ASSETS "${HP39_APLET_ASSETS}")
```

The helper accepts a compiled historical writer via `TOOL`. The packaging
script takes `--tool`. Both `APLET_NAME` and `NAME` accept 1–48 printable
ASCII characters. `AUTHOR` defaults to `hpclang` and accepts 1–33.
The author bound prevents the historical splash renderer from drawing before
the screen's left edge.

The resulting `my_application-aplet/hp39gs/` contains `HPGCC000.000`,
`HPCRESET.000`, `LIB275L.000` and the Connectivity Kit directory files.
For an existing `.hp` launcher, such as the one built by the unmodified
Notebook example, the installed `tools/package-aplet.py` can create the same
bundle without changing CMake. The installed Notebook example also offers an
experimental `notebook_independent_aplet` target for the three HP39/40 models.
It builds a four-file transfer set using the prepared Stock assets and runs
without library 275. The installed Notebook README gives both build commands.

### Transfer and start the HP39 Aplet

Use the calculator's USB Connectivity Kit transfer (for example, with
Conn3x/HPGComm). Keep `HP39DIR.CUR` and `HP39DIR.000` alongside the typed
objects; they are directory records for the transfer, not applications to run.
Import `HPGCC000.000` as an Aplet and `HPCRESET.000` as its Reset companion
program. Install the bundled `LIB275L.000` once if the required library is
not already installed. Start the transferred Aplet from the Aplet library
or its **Start** view. **Reset** clears the selected Aplet's custom data;
it is not a calculator reset or a normal way to exit. Build a separate package
for each of `hp39gplus`, `hp39gs` and `hp40gs`.

The same directory contains a host-side `footprint.json` report. Its `files`
map and `bundle_file_bytes` sum describe the five transfer files, including the
library and directory listings. `aplet_file_bytes` counts `HPGCC000.000`;
`embedded_launcher_bytes` counts the launcher inside it, without the eight-byte
`HPHP49-C` transfer header. `aplet_non_launcher_bytes` is the remaining Aplet
envelope and support data. The input launcher, embedded launcher and Aplet are
nested representations: do not add them together. The report is not listed for
transfer and is excluded from the bundle total. These file sizes do not measure
calculator resident allocations, transport overhead or peak installation RAM.

## Transfer and launch on HP48gII, HP49g+ or HP50g

In Stock **I/O → Transfer**, select the USB port and Kermit transfer type,
then choose **I/O → Start Server**. Send files in **binary** mode. The host
filenames below need not be the names used in calculator HOME. `HPCLANG` is
the name used by the Stock acceptance tests for the generated `.hp` object.
Finish the Kermit session before using the calculator keys. Use RPN mode for
the stack-based launch sequence.

| Calculator | Application file within `<target>-launchers/` | First-time Stock setup |
| --- | --- | --- |
| HP48gII | `hp48gii.hp` | Transfer the external ARMToolbox48 `L275_48.LIB` (received as `L275` in the tests). Recall the library to the RPN stack and store it in Port 0 (`0 STO`), then warmstart. |
| HP49g+ | `hp49gplus.hp` | Transfer the external ARMToolbox `SETUP.BIN` as `SETUP`. Put Port 2 on the RPN stack and run `SETUP`, then warmstart. |
| HP50g | `hp50g.hp` | Use the same `SETUP.BIN` and Port 2 installation sequence as HP49g+, but transfer the HP50g application file. |

After setup, recall the application object from HOME onto the stack, open
the Libraries menu, and choose **ARMTo → PrRUN**. Do not execute the raw `.bin`
or `.hpc` file, transfer an HP39 Aplet envelope to these models, or repeat
library installation on every application launch. The support files are not
SDK outputs. The tested `L275_48.LIB` is in the historical HPGCC39 kit's
`ARMToolbox` directory; the tested `SETUP.BIN` is in the
[HPCalc MLREG bundle](https://www.hpcalc.org/hp49/math/statistic/mlreg.zip).
Only its `SETUP.BIN` is used here. The generated application does not include
or replace the calculator OS.

This is the production path validated in original-ROM emulators. The HP48gII
validation uses a 256 KiB USB-capable unit profile; the repository also has a
UART transfer path. HP49g+/HP50g have an SD workflow for supported storage
cases, but SD transfer or export is not an HP48gII or HP39 feature. Development
fixtures such as `ZZE2E` are not needed for a user installation.

## Run Notebook without library 275

To try Notebook directly, open a successful [CI / Core runtime run](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml).
Select your model's Notebook download and installation instructions in the run
summary. You can also download the archive by name from the run's **Artifacts**
section.

| Model | Notebook archive |
| --- | --- |
| HP39g+ | `notebook-hp39gplus-independent` |
| HP39gs | `notebook-hp39gs-independent` |
| HP40gs | `notebook-hp40gs-independent` |
| HP48gII | `notebook-hp48gii-independent` (HOME and Port 0 launchers) |
| HP49g+ | `notebook-hp49gplus-empty-port1` (ready for an empty Port 1) |
| HP50g | `notebook-hp50g-empty-port1` (ready for an empty Port 1) |

For example, substitute the run ID to fetch the HP48gII files with GitHub CLI:

```sh
gh run download RUN_ID --repo maxmixalex/hpclang --name notebook-hp48gii-independent --dir notebook-hp48gii
```

On HP49g+ or HP50g, run `1 PVARS` before transferring the files. If it lists
`NBLSE`, stop here because Notebook uses that name. With an empty Port 1,
transfer the original `DATA.HP` as `LEASRC`. With an occupied Port 1, prepare
a file for the current layout using the Python tool in the extracted download.

If the port contains only named backups of strings or lists of strings and
characters with printable ASCII names, run `:1:NAME RCL BYTES` for each name
and record the size on stack level 1, including any half byte. From the download
directory on your computer, pass one `--backup NAME BYTES` per entry. For
example, for a single backup named `NBPAD` measuring 4513.5 bytes, run

```sh
python prepare-port1.py DATA.HP OCCUPIED.HP --backup NBPAD 4513.5
```

For other Port 1 contents, use `--offset N` with the exact nibble offset from
`hpclang_port1_append_offset()`. Transfer the resulting `OCCUPIED.HP` as
`LEASRC` and follow the installation instructions linked in the run summary.
If the port contents change first, repeat the measurement and preparation.

To build these experimental launchers yourself, use the installed Notebook
example and select the target below. Regular applications use the SDK's
default Stock launcher.

| Calculator | Notebook build target | Installation and note storage |
| --- | --- | --- |
| HP39g+, HP39gs, HP40gs | `notebook_independent_aplet` | Set `HPCLANG_NOTEBOOK_APLET_ASSETS` to the prepared HPGCC39 data directory. Transfer the four files in `independent-aplet/` together. Open **HPC Notebook** in the Aplet library. Each copy saves its own note. |
| HP48gII | `notebook_independent_port0_program` | Transfer `notebook-independent-port0.hp` to HOME, store it in Port 0, then recall it onto the RPN stack and press EVAL. This version saves and reopens the HOME note. |
| HP48gII | `notebook_independent_program` | Transfer `notebook-independent.hp` to HOME and run it with EVAL. The editor can read the existing HOME note. Saving requires the Port 0 target above or the production launcher. |
| HP49g+, HP50g | `notebook_independent_program` | Transfer the three objects in `notebook-independent/`. Code resides in Port 1 and notes are saved in HOME. To build for an occupied Port 1, configure with `-DHPCLANG_NOTEBOOK_PORT1_OFFSET=N`, where N is the exact append offset in nibbles. |

For example, with `SDK` set to the installation prefix and the ATfE tools on
`PATH`, build the writable HP48gII version from a clean directory:

```sh
cmake -S "$SDK/share/hpclang/examples/notebook" -B build/notebook-hp48gii \
  -DCMAKE_PREFIX_PATH="$SDK" \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake" \
  -DCMAKE_BUILD_TYPE=MinSizeRel -DHPCLANG_BUILD_MODEL=hp48gii
cmake --build build/notebook-hp48gii --target notebook_independent_port0_program
```

The installed `share/hpclang/examples/notebook/README.md` gives the transfer
names and RPN installation commands for each target. Use a separate build
directory for each calculator model.

## Choose services at runtime

The installed `examples/notebook` combines the declarative C UI, calculator
clock and native object persistence. It uses Aplet-owned data on HP39 Stock
and a dedicated HOME object on classic Stock, with explicit Save/Reload
actions and rejection of foreign data. Its README describes the storage and
encoding contract. All six original-ROM Stock emulator persistence cases
passed Runtime 39928737278; this is emulator evidence, not physical-device
validation.

Include `<hpclang/device.h>` and read `hpclang_device_info()` for model and
visible display dimensions. Use `hpclang_device_capability()` to decide whether
to offer an optional service in the current launch context:

```c
int state = hpclang_device_capability(HPCLANG_CAPABILITY_RPL_OBJECT_STORE);
if (state == HPCLANG_CAPABILITY_SUPPORTED) {
    /* Offer the calculator object-store action. */
}
```

Compare with `HPCLANG_CAPABILITY_SUPPORTED` explicitly. A nonzero value can
also mean `HPCLANG_CAPABILITY_CONTEXT_UNAVAILABLE`: the model can provide the
service, but this launch lacks its required native context. `UNSUPPORTED`
means that service is not provided for this model; `-1` reports an invalid
capability ID through `errno`.

Read and mutation capabilities are separate. Availability does not reserve
memory, insert an SD card, validate objects or acquire a display session.
Check each operation's result and follow its documented ownership/cleanup
contract. Model geometry does not expose framebuffer addresses or pixel packing.

### Play a calculator tone

All six models, including HP39g+, HP39gs and HP40gs, support square-wave tones.
For a confirmation beep, play 880 Hz for 100 milliseconds. The call returns
after the tone ends and restores the timer and output pin.

Copy `share/hpclang/examples/tone` from the installed SDK to your working
directory. To build a transferable HP39gs Aplet with the resources prepared
above, run:

```sh
cmake -S tone -B build/tone-39gs -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake \
  -DCMAKE_PREFIX_PATH=/path/to/sdk -DHPCLANG_BUILD_MODEL=hp39gs \
  -DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data
cmake --build build/tone-39gs
```

Use the Connectivity Kit transfer instructions above with
`build/tone-39gs/tone-aplet/hp39gs/`, including library 275, then open
**Tone** in the Aplet library. For HP39g+ or HP40gs choose
`hp39gplus` or `hp40gs` and use a separate build directory. Edit the frequency
in hertz and duration in milliseconds in `main.c` to change the beep.

```c
#include <hpclang/sound.h>
#include <stddef.h>

int main(void)
{
    return hpclang_sound_play(880, 100, NULL, NULL) == 0 ? 0 : 1;
}
```

To keep the foreground application responsive, use `hpclang_sound_start` and
collect the finished tone with `hpclang_sound_status`. The SDK takes a
frequency and duration. Sampled audio such as PCM or WAV would require a
separate playback implementation.

## SDK validation

The Core CI gate installs to a temporary prefix, relocates it, copies out the
examples and builds both languages from the installed package, including fonts
and HPC1/launcher output. It rejects compile commands referring to the source checkout
or the old install prefix. This establishes build/relocation acceptance;
calculator launch and return have separate E2E gates.
Core's installed-SDK gate also builds the historical host tool with Clang
and verifies the external examples' installable Aplets for all three
HP39 models. The SDK and E2E share both launcher and Aplet packaging tools.

The release checks rebuild Notebook for each of the six models from two
separate source/build directories. They compare the HPC1 image, matching
launcher, memory report and generated font sources. When the Aplet tool/assets
are supplied, the three HP39 model builds also compare their installable Aplet,
Reset/library/directory companions and footprint report. Each Aplet must embed
its matching launcher, and reported sizes must match the actual bundle files.
These checks use the same toolchain and configuration; ELF/debug metadata are
excluded. Reproducible packaging does not establish runtime resource limits
or calculator startup/return correctness.
