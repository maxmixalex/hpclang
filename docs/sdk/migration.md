# Migrate an HPGCC application

Start from the installed `examples/hpgcc-timer` for a C application or
`examples/object-cpp` for C++ ownership patterns. Follow
[Getting started](getting-started.md) to configure the relocated SDK and build
the launcher. Keep your application's source and assets; replace its historical
startup objects, linker script and precompiled HPGCC libraries with the SDK build.
Do not put historical include directories before the installed headers.
The [API contracts and ownership guide](api-conventions.md) explains result
conventions, versioned output structures and the owner/view distinction.

[Try the examples](#try-a-small-hpgcc-program) or [check individual calls](#choose-the-boundary-for-each-old-call).

## Locate migration work

Run the installed read-only checker against your application's source:

```sh
python3 /path/to/sdk/share/hpclang/tools/check-migration.py /path/to/application
python3 /path/to/sdk/share/hpclang/tools/check-migration.py --json --check /path/to/application
```

It reports source locations and concrete advice for legacy umbrella includes,
raw Saturn reads/writes, bounded line input, process-exit cleanup, tone units and
application `errno` declarations, legacy decimal settings, borrowed formatting
buffers, storage capability checks and KOS tone waiting/replacement semantics.
It also locates HPG text/letter drawing calls for encoding and font review. `HP013`
identifies the historical `sys_map_v2p` and `sys_map_p2v` address translators.
These are not public hpclang APIs. Do not substitute casts or fixed address
offsets: use the owning display, storage or object service, or redesign custom
physical-memory access explicitly. A borrowed pointer alone does not prove a
physical address or how long it remains valid.
Comments and string/character literals are
ignored. Directory scans include C/C++ sources and headers, excluding `.git`,
`build`, `.cache` and `third_party`; explicitly named files are always checked.
Excluded subdirectories are pruned before traversal, so their generated files
do not add scanning work. Directory symlinks are not followed recursively.
Unreadable included directories produce errors and exit code two, even when
other files were successfully checked; inspect `errors` before treating a JSON
report as a complete scan.
Inputs default to UTF-8 (an optional BOM is accepted). For an older Windows
project, select its known encoding explicitly, for example
`--encoding cp1252` or `--encoding gbk`. The setting applies to all input files
in that invocation; run separate commands for projects with mixed encodings.
Decoding errors remain errors; the checker never guesses an encoding, replaces
undecodable bytes or changes source files. Diagnostic columns count decoded
characters, not encoded bytes.

Normal mode returns zero even when review findings exist. `--check` returns one
for findings; unreadable/missing inputs return two in either mode. JSON output
has `schema_version`, `files`, `findings`, `errors` and `scope` fields.

This is a lexical checklist, not a compiler or compatibility certificate. It
does not expand macros, resolve types or prove resource lifetimes; it also scans
inactive preprocessor branches. A finding asks for review and may describe a
supported call with changed semantics. No findings does not establish that a
project builds, runs correctly or supports a particular calculator. Continue
with the API and launch-context checks below.

`HP007` flags `set_decimal_digits` and `set_decimal_separator`: they affect
legacy formatters, not standard `printf`. Review the explicit opt-in and format
grammar described below. The hint remains even if a source file defines the
switch: this lexical tool cannot establish include order or which formatter a
call ultimately uses, and opting in still requires a format-string audit.

`HP011` flags `kos_beep` and `kos_CheckBeepEnd`. Durations are milliseconds;
mode bit 0 permits replacement and bit 1 requests waiting. A true
`kos_CheckBeepEnd()` result can occur while a nonwaiting tone is still playing.
Use `hpclang_sound_status()` when you need to distinguish playing, completed
and failed states, and `hpclang_sound_stop()` to cancel. Check each operation's
return value. The checker does not evaluate mode expressions or prove that a
polling loop is correct, so even calls with constant modes request review.

## Choose the boundary for each old call

| Existing code | Migration action |
| --- | --- |
| `#include <hpgcc49.h>` | Replace the umbrella with the individual installed compatibility headers your source uses. The umbrella is not installed. |
| `hpgraphics.h`, `hpkeyb49.h`, `hpstdio.h`, `hpconio.h`, `hpstring.h`, `hpsys.h`, `hptime.h`, `saturn.h`, `satdir.h`, `fsystem.h` | Keep calls declared by the installed header; each header implements a subset. An undeclared call needs review, not a copied old declaration. |
| Application definition of `int errno` | Remove the definition and include `<errno.h>`. Check each operation's documented result before reading `errno`. |
| KOS filesystem handles or raw SD/controller calls | Move file operations to standard C streams and the services in `hpclang/storage.h`. Preserve operation failures and removable-media handling. |
| Raw Saturn addresses, `sat_peek`-style traversal or retained pointers into native objects | Use independent snapshots from `hpclang/object.h` and logical handles from `hpclang/object-store.h`; use `hpclang/port.h` for native port objects. |
| Direct LCD addresses, packed framebuffer writes, MMU changes or interrupt handlers | Express drawing through `hpclang/display.h` surfaces and fonts, and timing through `hpclang/time.h` / `timer.h`. A raw hardware algorithm requires a separate design review. |
| `win*` widgets | Include `win.h` or individual control headers for the HPGCC 1.1/2.0 event, focus, text, image, progress, menu, checkbox, chooser and box adapters. Preserve synchronous callbacks and borrowed resources. For a new application, the [declarative UI](declarative-ui.md) provides a separate canonical view contract. |
| Window events and timers | `winevent.h`, `wintimer.h` and `winkeys.h` provide events, timers, typed keys and modifiers; start from `examples/hpgcc-window`. Intervals are positive milliseconds. Check `hpclang_win_error()` for latched errors, including fixed-pool exhaustion; reset only after callbacks unwind. |
| `kos_beep` and completion polling | `kos.h` provides the sound subset with old-request replacement and waiting flags. Frequency is in Hz and duration is in milliseconds. A true completion query can still mean a nonwaiting tone is playing; use the flag and polling contracts in the installed header. Use `hpclang_sound_status` to distinguish runtime failures. |

Compile with the normal SDK target options and resolve diagnostics one family
at a time. Do not suppress undeclared functions or cast away mismatched pointer
types to get a link: historical structure layouts and raw address lifetimes are
not an ABI contract. The headers are the authoritative list of supported calls.

## Preserve window ownership and adapt geometry

Window controls are persistent allocations. Remove installed controls before
destroying them. A box borrows its children; destroy or detach the box before
destroying those children. Image patterns, chooser strings and bound menus are
also borrowed and must outlive their users. Call `win_box_layout` explicitly,
including on nested boxes when their geometry changes. Setters do not all
imply layout or repaint; follow each control header's contract.

Events are synchronous. A progress control's default change event is IDLE, so
an application IDLE handler may be called during a slider update. Account for
reentry when driving a state machine. Keep callback data alive through dispatch,
and defer operations that the headers prohibit during lifecycle callbacks.

If a key exits your application, wait for its release before returning to Stock.
An ON press can cancel the caller's next command. Include
`<hpclang/keyboard.h>` and call `hpclang_keyboard_wait_release(2000000)`
after `win_event_loop()`. This waits up to two seconds. Release the HPG
display with `hpg_cleanup()` even on failure. The installed
`examples/hpgcc-window` demonstrates the complete sequence.

Use `hpg_get_height(NULL)` for 64/80-line layouts. The original HPGCC 1.1
`examples/win/simple.c` places its bottom slider at y=65. Its minimal migration
uses height minus 15 for that y coordinate and height minus 40 for the two
vertical slider heights. The 80-line layout is unchanged; all controls fit on
64-line displays. This changes geometry, not the original menu or event logic.

From a source checkout, `tests/compat/check-win-simple.py` extracts the supplied
1.1 archive and records the source hash and exact migration diff. Its default
preserves original geometry; `--layout responsive` applies those three edits.
`--native` additionally builds an instrumented artifact for the Direct/Stock
harnesses. The output `application` directory builds with the installed SDK.

## Preserve numbers and text deliberately

`double` exchange is approximate. For exact classic calculator REAL values, use
`hpclang_decimal_real` with `hpclang_object_create_real_decimal` and
`hpclang_object_real_decimal`; this preserves the classic format's twelve-digit
coefficient and exponent. It does not implement arbitrary-precision arithmetic.
For an integer outside `int64_t`, use the decimal-text integer creation/copy
functions in `hpclang/object.h`. Keep this exact representation through editing
and storage if rounding is unacceptable. Test negative, zero, boundary and
out-of-range values instead of checking only small positive examples.

Standard C formatting follows the SDK's C library. To migrate a source file
that relies on HPGCC 1.1/2.0 decimal settings, opt in before its first
compatibility include:

```c
#define HPCLANG_HPGCC_LEGACY_FORMAT 1
#include <hpstdio.h>

void format_value(char *text, size_t capacity)
{
    set_decimal_digits(2);
    set_decimal_separator(',');
    snprintf(text, capacity, "%f", 1.25); /* "1,25" when capacity >= 5 */
}
```

Omitting the switch or setting it to zero preserves standard C formatting,
including when compatibility headers are included. The switch redirects call
expressions in that translation unit; settings are shared by opted-in calls
throughout the application. Named `hpclang_hpgcc_snprintf` and its related
entry points are available without macros. Prefer bounded `snprintf` and check
its return value when truncation matters. Parenthesized calls such as
`(snprintf)(...)` or `(std::snprintf)(...)`, and function addresses, retain the
standard function.

The legacy grammar is different: `%g` counts fractional places; 64-bit integers
use `%L`/`%U`; standard length modifiers, `*`, `+`, `#` and `%n` are rejected.
Precision is capped at 15 and historical malformed carry/zero-precision outputs
are corrected. Audit each format string before opting in; see the
[online formatting contract and original-source comparisons](https://maxmixalex.github.io/hpclang/development/hpgcc-compat/#historical-console-output).

Legacy HPG text and the default compatibility console use calculator bytes.
The clean `hpclang_surface_draw_text` and `hpclang_surface_draw_utf8` functions
consume UTF-8. Object strings and directory names remain explicit raw bytes;
copying their bytes into a UTF-8 view does not transcode them. Choose the encoding
at the boundary and retain byte lengths, including any embedded zero bytes.

For clean text rendering, select a font with the SDK's `hpclang_target_font`
helper. Include dynamic characters explicitly: source-string extraction cannot
predict text loaded from a file or constructed at runtime. The timer example
packages printable ASCII for its formatted result. Check both missing-glyph
behavior and the intended calculator's display size. Legacy default fonts can
use native or packaged fallback faces, so pixel-identical glyphs are not promised.

`HP012` identifies `hpg_draw_text`, `hpg_draw_letter` and their `_on` variants.
Keeping those calls preserves byte-indexed rendering; check the selected font's
mapping. Replacing them with UTF-8 drawing calls also requires converting legacy
text at the appropriate boundary. Simply casting a pointer or saving the source
file as UTF-8 does not convert text loaded from files or calculator objects.
The checker's `--encoding` option only controls how it reads source files; it
does not transcode application data or select the compiler's execution encoding.
The hint also applies to ASCII literals: this lexical checker cannot prove which
font is selected or which characters dynamic strings will contain. Explicitly
include runtime characters in generated fonts and check missing-glyph behavior.

## Enumerate native ports from C++

`hpclang/port.hpp` provides `hpclang::owned_port_iterator`, an allocation-free
owner for an independently allocated metadata snapshot. Open a candidate and
swap after success when replacing an existing snapshot:

```cpp
hpclang::owned_port_iterator candidate{hpclang_port_iterator_open(port)};
if (!candidate)
    return -1;
entries.swap(candidate); // entries is an owned_port_iterator; old snapshot closes hereafter.
```

Use `get()` with `hpclang_port_iterator_read`; initialize each entry's size and
version as required by the C interface. Names remain raw calculator bytes.
Moving transfers close responsibility, `release()` transfers it to the caller,
and destruction/reset preserves errno. Ordinary scope exit closes the snapshot;
`exit()` and `_Exit()` do not unwind automatic C++ objects. Opening Port 2 retains
the C service's recovery behavior and can write recovery metadata. The owner
does not change model/context availability or imply new port capabilities.

## Make ownership visible

`ints`, `uints` and `sys_bcd2str` return borrowed formatting buffers. Copy a result
before another call that reuses its buffer; do not free it. A native object
snapshot, by contrast, is independently owned and must be released with
`hpclang_object_release`. Closing a directory handle does not release separately
owned snapshots or metadata iterators.

The migration checker reports these formatting calls as `HP008`. It cannot
prove whether a result escapes or has already been copied, so a call nested
inside a copy operation still receives a review hint. Never adopt these
pointers into a freeing C++ owner. For example, copy into application storage
before formatting the next value; retaining two returned pointers does not
create two independent strings.

Historical window strings have distinct lifetimes. `win_text_get_text` returns
internal text valid until the next window call; copy it before retaining it,
and never free it or put it in a freeing C++ owner. In-place edits cannot grow
the string; use `win_text_set_text` for growth. The checker reports `HP014`.

`win_choose_add` and `win_choose_add_with_label` borrow the caller's option and
label pointers. Keep their storage alive while the control or application uses
them; a temporary string or a returning function's local array is insufficient.
`win_choose_get_choice` returns that borrowed option without transferring
ownership. Copy results that must outlive the original storage. These calls
receive `HP015`; the lexical checker cannot determine whether storage actually
expires, so literals and already-safe code also receive review hints.

In C++, use `owned_object` from `hpclang/object.hpp` and the directory/iterator
owners from `hpclang/object-store.hpp`. Move to transfer ownership; borrow with
`get()`. Use a temporary owner and swap after a successful replacement, or
`owned_object::receive` for compatible C producer calls, so a failed operation
does not discard the old value. These wrappers work in the SDK's no-exceptions,
no-RTTI profile.

For byte-stream files and directories, `hpclang/storage.hpp` provides C++17
`owned_stream` and `owned_stream_directory`. Adopt an independently opened
`FILE*` or `hpclang_stream_directory*`, use `get()` with the existing C I/O
functions, and move or `release()` to transfer close responsibility. Do not
adopt standard streams or a borrowed handle. The wrappers add no allocation
and preserve the C backend's model, media and encoding restrictions.

Call and check `close()` before reporting a write as saved: it returns the
underlying close result and empties the owner even on failure. Empty `close()`
is an idempotent success. Destruction, `reset()` and move assignment provide
best-effort cleanup and preserve `errno`, so they deliberately cannot report a
close error. Explicitly close a writable stream before replacing its owner.
To keep an existing handle on open failure, first adopt the new result in a
temporary owner and replace only after checking it.

Returning normally destroys automatic C++ owners. Calling `exit()` does not
unwind those scopes; release local resources explicitly before that path.
`_Exit()` skips language callbacks. SDK-owned hardware restoration does not
substitute for saving application data or running application cleanup.

For cooperative schedules, `<hpclang/timer.hpp>` provides the move-only C++17
`cooperative_timer`. Pass `hpclang::microseconds` to `start(delay, period)` and
call `poll(count)` from your loop; a zero period is one-shot. Moving disarms the
source, while move assignment discards the destination's previous schedule.
Failed start/poll calls retain the old schedule and failed polls leave `count`
unchanged. Negative durations return `-1/EINVAL`; other errors follow the C
timer/clock API. `armed()` observes the stored state without sampling time; a
due one-shot remains armed until polled. No allocation or IRQ is involved.
The installed `examples/timer-cpp` demonstrates periodic polling and moving.
Use the C API when you need durations beyond signed chrono microseconds.

The legacy `gets` / `_gets` aliases accept fixed character arrays with a known
capacity. For a pointer or variable-length buffer, call
`hpclang_hpgcc_gets(buffer, capacity)` explicitly; capacity includes the final
NUL. Check cancellation/error and partial text. Do not replace the bounded
editor with an unbounded read to preserve a historical spelling.

## Validate the actual launch context

The checker flags `FSOpen`, `FSCreate` and `FSOpenDir` as `HP009`: their SD
backend requires `HPCLANG_CAPABILITY_STREAM_STORAGE`, currently supported on
HP49g+/HP50g rather than HP39/HP40 or HP48gII. It flags native RPL directory
entry/read calls (`sat_dir_open`, `sat_dir_chdir`, object lookup/search and
real-value helpers) as `HP010`, pointing to `HPCLANG_CAPABILITY_RPL_OBJECT_STORE`.
These adapters do not access HP39 Aplet storage. Include `hpclang/device.h`
for capability queries and keep each adapter's own result/error checks.

These hints remain inside capability guards and inactive preprocessor branches:
the checker cannot prove a guard's control flow, launch context or error handling.
They cover these named entry points, not every storage API or indirect call.

Use `hpclang_device_capability` from `hpclang/device.h` to distinguish supported,
unsupported and context-unavailable services. A supported capability still
does not promise available media, free memory or a successful next operation.
Check the service call as well. HP39 Aplet services, classic RPL stores and SD
streams have different model/context requirements; do not infer availability
from the compatibility header's presence.

`sys_playTone2(hz, ms)` uses milliseconds; `sys_playTone(hz, cs)` uses hundredths
of a second. Both block and restore borrowed sound hardware. `sys_slowOn` and
`sys_slowOff` select economy and original host clock profiles; they are not
nested scopes. Report failures rather than retrying through old raw registers.

Validate a complete scenario on each intended model: input and cancellation,
displayed text, storage across relaunch, allocation/service failure and clean
return to the calculator OS. Inspect the launcher's `memory.json` alongside
runtime observations; serialized file size and reserved RAM measure different
things. A passing build or host test alone does not establish calculator behavior.

On HP49g+ and HP50g, deleting a Port 2 record leaves its bytes in place.
Plan for `ENOSPC` even after deletion. To test automatic reclamation and
startup recovery in emulation, build a matching application and recovery
library with `hpclang_target_flash_recovery`, install the library, restart
Stock and call `hpclang_port2_enroll()`. An earlier configuration program
or low RAM can block enrollment before it writes Flash. Follow the
[installation and recovery instructions](ports.md#experimental-automatic-space-recovery)
on a disposable image. Physical Flash recovery remains unverified.

## Try a small HPGCC program

The SDK includes three projects that use familiar HPGCC calls alongside
hpclang. Build each one from its own directory using the instructions in
its README.

### Measure a delay

`examples/hpgcc-timer` measures a short delay, draws its duration and exits.
The clock and sound functions in `hpsys.h` use several units.
`sys_playTone2(hz, ms)` takes milliseconds and `sys_playTone(hz, cs)` takes
hundredths of a second. Both wait until playback ends, restore borrowed
hardware state and report failure through `errno`. `sys_bcd2str` returns
borrowed text overwritten by its next call. `sys_slowOn/Off` select economy
mode and restore the original clock. Monotonic timing continues across
both transitions. Repeated calls select a profile without nesting.

### Animate a window

`examples/hpgcc-window` uses `winevent.h` and `wintimer.h` to repaint a moving
rectangle through HPG and exits after twenty 50 ms timer callbacks.
Check `hpclang_win_error()` after the loop for failures from historical void
calls. Callbacks borrow application data during synchronous dispatch.
`winkeys.h` supplies typed-key and modifier events.
`win.h` includes the persistent control adapters.

### Edit text in a console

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
numeric prefixes. Use the clean text-input parsers for whole-line validation.
Historical `gets/_gets` call aliases accept fixed `char` arrays in C and C++.
Use `hpclang_hpgcc_gets(buffer, capacity)` for pointers or dynamic buffers.
Legacy decimal formatting is explicitly selected per application translation
unit with `HPCLANG_HPGCC_LEGACY_FORMAT=1` before the compatibility include.
Omitted/zero preserves standard formatting. See [numbers and text](#preserve-numbers-and-text-deliberately)
for the distinct legacy grammar, shared settings and bounded output entry points.
