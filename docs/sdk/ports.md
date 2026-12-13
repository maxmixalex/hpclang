# Native storage and calculator libraries

The available operations depend on the calculator, the launcher and the port.
For ordinary files on an SD card, use the byte-stream API described in the
[application guide](getting-started.md#choose-services-at-runtime). This guide
covers native calculator backups, libraries and recovery.

| Device | Native storage in scope |
| --- | --- |
| HP 39g+, 39gs, 40gs | Aplet data and supported variable services |
| HP 48gII | Port 0 in internal RAM |
| HP 49g+, 50g | Port 0 in RAM, Port 1 in extended RAM and Port 2 in Flash |

Check the runtime capability mask before making a change. Back up valuable data
and use a disposable emulator image to test recovery. Physical Flash timing
and endurance remain unverified. See [results and ownership](api-conventions.md)
for versioned records, error handling and resource lifetimes.

## Query a port

Initialize the descriptor before calling the query function.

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

## Recover Port 2 writes

Normal Port 2 access on HP49g+ and HP50g finishes recognized interrupted
writes. Check `HPCLANG_PORT_RECOVER` before requesting the same check explicitly
with `hpclang_port2_recover()`. A clean port needs no Flash writes. Deletion
alone leaves the old bytes in place.

### Experimental automatic space recovery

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

## Find a classic Stock library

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
