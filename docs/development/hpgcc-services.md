# HPGCC console and system services

For an existing application, start with the [migration guide](../sdk/migration.md).
The [compatibility map](hpgcc-compat.md#current-m84-acceptance-map) lists the
accepted behavior. This reference collects the adapter contracts, the
historical implementations they follow and the tests behind them.

Use the [console](#historical-console-output) and [input](#historical-formatted-input-entry-points)
sections for formatted I/O. The [tone](#historical-tones-and-packed-bcd) and
[RTC](#rtc-tick-compatibility-requirements) sections describe hardware ownership
and restoration. Intermediate verification notes refer to their original builds.

## Owned LCD enable and historical delays

HPGCC3's `lcd_off/lcd_on` implementation stops and resumes the LCD controller's
ENVID bit. The clean equivalent is `hpclang_display_set_enabled` within an owned
display session: bounded frame waiting, retained pages, and host-state restoration
on exit. It does not change the application clock or put the CPU to sleep.

HPGCC 1.1/2.0 `sys_sleep(duration)` is a timer-based milliseconds delay in the reviewed
implementation. Its ordinary behavior maps to the clean monotonic delay service;
the historical name is not evidence of a missing low-power CPU suspend service.
The implementation multiplies duration by 1,000,000 because `sys_updateTimer`
accumulates **nanoseconds**, not microseconds: its 12 MHz base-clock conversion
uses 250/3 nanoseconds per tick. This confirms the original `millis` declaration.

The `hpsys.h` adapter now provides `sys_sleep`, `sys_waitTicks`, `sys_updateTimer`,
`sys_RTC_seconds`, `sys_delta_seconds` and `sys_tm_RTC`. `sys_sleep` preserves milliseconds
without the historical 32-bit intermediate multiplication overflow.
`sys_waitTicks` implements the documented 750 kHz duration, rounded up to
microseconds, without requiring slow mode or changing interrupt/PWM registers.
Both delays inherit the clean service's early return if the clock is unavailable.
`sys_RTC_seconds` uses a coherent civil snapshot and reports failure as `-1` with errno.
The one-day difference helper accepts seconds in 0..86399 and reports invalid
inputs as `-1/EINVAL`. `sys_timer_t`, its two initializer macros and
`sys_updateTimer` preserve elapsed/accumulated nanoseconds and restart through
`inited = 0`. Timer indices 0..4 are logical stopwatches sharing the clean
monotonic source; they do not select or reconfigure hardware PWM channels.
The private `last_val` field is widened for a monotonic sample, so the structure
is source-compatible for ordinary stopwatch use, not binary-compatible or a raw
PWM-counter view. Failed samples, regression and overflow leave state unchanged.
Timer setup/restore, clock changes and raw hardware helpers are not yet supplied.
Host tests cover unit conversion, maximum unsigned durations, midnight wrap and
RTC errors; the standalone HPGCC System E2E also exercises both delay spellings and RTC
access, with both lower and upper delay bounds to catch unit mismatches.
All six Direct and all six Stock targets pass locally with the corrected
milliseconds conversion and stopwatch checks, including independent report
pixel verification. The separate System Services payload also passes that
full matrix. Runtime and Quality CI are accepted on `c2fb66fe`.
The relocated installed SDK also builds its C/C++ examples, all six native
launchers and three HP39 Aplet families, including `examples/hpgcc-timer`. Historical
integer aliases are shared across `hpsys.h`, `hpkeyb49.h` and `saturn.h`.

The additional `sys_tm_RTC(struct tm *)` adapter uses the same civil RTC service,
computes weekday and year-day, and reports unknown DST through `tm_isdst = -1`.
Its historical void signature is retained: failure sets errno and leaves the
output unchanged. `hptime.h` forwards standard SDK libc time types and this
adapter; it does not promise the historical time library's binary ABI. Host
tests cover leap/century dates and failure preservation. The calendar check
passes all six Direct and all six Stock targets with independent report pixel
verification and normal Stock return. The relocated installed-SDK build also
passes with the calendar example; Runtime and Quality CI are accepted on `c2fb66fe`.

## Historical console output

Including `hpconio.h` selects a lazy default output backend for `printf`, `puts`,
`putchar` and other standard-stream writes. Header initialization registers the
backend without allocating a console or acquiring the LCD. An explicit
`hpclang_stdio_bind` takes precedence as a whole; unbinding resumes the default.
`hpstdio.h` alone retains its existing file/standard-C interface and does not
select a display backend. Define `HPCLANG_HPCONIO_NO_AUTOINIT` before including
`hpconio.h` to opt out of automatic registration, then call
`hpclang_hpgcc_console_enable()` when appropriate.

The output group adds `home`, `getx/gety`, `gotoxy`, `clreol`, `_clear_screen`,
`screen_width/height`, `get/set_tabsize` and `beep`. Coordinates are zero-based;
queries return `-1` on failure, and void calls report errors through errno.
Invalid coordinates and nonpositive tab widths are rejected. Tabs advance to
the next configured stop without reproducing the historical modulo bug; very
large widths take bounded work. Output uses calculator byte glyph IDs, including
0x80–0x9f, with the existing HPG 4×6 native/fallback font policy. It is not UTF-8.
Geometry fits complete cells within the visible display (32 columns on the
current 131-pixel targets), avoiding the old partial cell/status-column overlap.

Text and HPG share a display lease. Individual characters preserve surrounding
graphics, and scrolling moves graphics together with text. Output wraps
immediately at the final column, including scrolling after the last screen cell.
Single-buffer output publishes immediately; HPG double-buffer modes still need
`hpg_flip`. A separately owned clean display session yields `EBUSY`. Normal HPG
cleanup restores the borrowed display. Historical `gets/_gets` spellings use
the bounded adapters described below. Legacy decimal formatting requires an
explicit compatibility switch, as selected by the user. Including
compatibility headers alone does not enable it; standard C formatting remains
the default. Define `HPCLANG_HPGCC_LEGACY_FORMAT=1` before the first `hpstdio.h`,
`hpconio.h` or `hpclang/hpgcc-format.h` include in an application translation
unit. Omitted or zero leaves all standard calls unchanged. For example:

```c
#define HPCLANG_HPGCC_LEGACY_FORMAT 1
#include <hpstdio.h>

int main(void)
{
    char text[32];
    set_decimal_digits(2);
    set_decimal_separator(',');
    snprintf(text, sizeof(text), "%f", 1.25); /* text is "1,25" */
    return 0;
}
```

The switch aliases unqualified calls to printf/fprintf/sprintf/snprintf and
all four va_list variants. Named `hpclang_hpgcc_*` entry points remain available
without the switch. Function addresses and parenthesized names remain standard;
C++ can use `(std::snprintf)(...)` for standard formatting in an opted-in unit.
Include the compatibility header after any application configuration of this
switch. `sprintf` retains standard C's destination-capacity obligation; use
`snprintf` for bounded output. Stream variants write through the supplied FILE
(or stdout) without replacing its binding, and propagate write errors without
clearing stream error flags.
The caller-supplied original-source probe can be reproduced on a POSIX host:

```sh
python3 tests/compat/check-decimal-reference.py /path/to/archives --candidate --report decimal-reference.json
python3 tests/compat/check-decimal-reference.py /path/to/archives --candidate --sweep --report decimal-sweep.json
```

It hash-checks the 1.1/2.0 formatter sources and asserts 20 traces per version
under ASan/UBSan. Explicit precision restores the global setting; legacy `%g`
counts fractional places and uses a three-digit exponent when selected.
The trace also records historical defects (including a zero return count).
These observations do not require copying defects into the safe adapter.
The expanded sweep checks 5,300 cases: 5,208 outputs match exactly and 92
explicitly pinned cases correct historical zero-precision or fractional-carry
defects. Examples are `12e+001` corrected to `1e+001` at zero precision and
`0.100e+002` corrected to `1.00e+002` after carry. Return counts are corrected
throughout. Scientific scaling preserves the original multiplication order;
the gate rejects the former division-based implementation's rounding differences.
Host integer/power/libm shims mean ARM numerical edge cases remain unverified.
The internal bounded conversion core is implemented locally in
`runtime/core/hpgcc-format.c`; its host sanitizer and ARM compile/analysis checks
pass. It formats one f/e/E/g value without changing standard stdio. The core
uses two-stage half-away rounding, caps settings/precision at 15, rejects
negative settings and NUL separators, and returns the required character count
with snprintf-style truncation. Nonfinite values produce `inf`, `-inf` or `nan`.
The internal bounded parser now matches these original traces, including mixed
arguments and padding, with corrected return lengths. It accepts the historical
s/c/d/i/u/x/X/p/b/U/L/f/e/E/g/percent conversions, numeric width/precision and
-/0 rules. As in the original, string alignment reverses numeric alignment,
string/integer precision is ignored, and numeric zeros precede the sign.
Unsupported grammar (including standard length modifiers, dynamic widths and
`%n`) returns `EINVAL`; count/width overflow returns `EOVERFLOW`. Errors retain
terminated partial output. Host sanitizers, ARM compile/analysis and a mutated
alignment negative pass locally. Public aliases and stream wrappers additionally
pass six C/C++ default/off/on sanitizer targets and file/stdout/embedded-NUL/
padding/write-error coverage. Active C/C++ calls compile for ARMv4T; stream
runtime analysis passes. The installed SDK probe now builds four mixed C/C++
translation units and all six launcher packages using only installed headers and
runtime sources:

```sh
ATFE=/path/to/atfe python3 tests/compat/check-hpgcc-format-sdk.py \
  --sdk /path/to/installed-sdk --work /new/format-evidence
```

Its `artifact` directory works with the ordinary Direct/Stock harness. The
maintained `hpgcc-format` runtime suite checks default and opted-in calls,
precision, bounds, standard-stream binding, embedded NUL, stderr errors and
recovery. All six Direct models pass locally with settled return, including the repaired
finite-overflow boundary; all six Stock cases also pass in
`/work/oct26-format-boundary-native` (71812). The earlier queue 66389 completed all six Direct and six Stock models
with the pre-boundary artifact and remains separate evidence. Six ARM analyses, suite
planning and maintained builds pass. Final formatted source rebuilds match the
native ELF/HPC byte-for-byte. Target validation found that the selected picolibc
`fwrite` fails to set the stream error flag on callback failure; using `fputc`
preserves both error reporting and `ferror`. A display marker supplies the
existing return verifier's required application-to-Stock transition. Earlier
failures remain recorded in the roadmap. Strict multiplication-boundary guards
also prevent large finite values from becoming infinity during rounding; a
32,784-finite-case host sweep passes, and the old SDK is rejected by the new
native regression. Full host integration passes all 162 tests at the boundary
checkpoint; the later scientific scaling change passes nine targeted sanitizer
tests, two ARM analyses and installed SDK packaging. Its updated native suite
adds scientific rounding/carry regressions; all six Direct and six Stock cases
pass with settled return in `/work/oct26-format-scientific-native`. The earlier pre-boundary matrix
completed all 12 cases, but does not validate the latest numerical fixes.
Host Clang analysis passes seven sources and 26 configurations after the stream
fixture replaced unchecked rewind calls with checked fseek. Remote acceptance
remains pending. Default standard printf is unchanged.

Historical 1.1/2.0 digit/separator behavior and HPGCC3 formatting must be reviewed
separately rather than treated as one shared contract.

Console validation: host sanitizers, ARM analysis, all six Direct targets and HP39g+,
HP48gII, HP49g+ and HP50g Stock pass locally. The installed mixed C/C++ console
example also passes relocation, six-model launchers and three HP39 Aplet
packaging families. HP39gs/40gs Stock also pass; CI acceptance is pending.

### Keyboard input and bounded text

The default read callback now supplies blocking `getchar` input without echo.
It consumes the existing physical event stream and applies the current model's
Alpha/Shift rules, retaining text mode across calls without resetting keyboard
timings or its queue. Enter returns LF and deletion returns BS. ON cancellation
reports `EOF` with `ferror`, errno `ECANCELED`, and no `feof`; `clearerr(stdin)`
allows subsequent input. Unrepresentable Unicode reports `EILSEQ` instead of a
silently substituted byte. This intentionally replaces the old hardcoded 49
keyboard table. An explicit standard-stream binding bypasses the default read
callback entirely. Six-model host mapping tests, font regressions, ARM analysis
and all six Direct and all six Stock physical-key checks pass locally,
as does the updated installed-SDK relocation/packaging gate.
`fgets` can
consume these bytes, but it does not implement an interactive line editor.

`hpclang_hpgcc_gets(buffer, capacity)` adds a bounded interactive byte line.
Capacity includes the terminating NUL. It starts empty, echoes accepted bytes,
accepts CR/LF, permits backspace, and rejects excess input while still allowing
correction. Cancellation/error returns NULL with terminated partial text;
nonempty ordinary EOF returns that text. Invalid or unknown capacity fails
before consuming input. The default console temporarily saves its visible
image so deletion can undo scrolling and restore earlier graphics. Each edit
is published even in an HPG double-buffer mode, synchronizing its back page.
Allocation failure can occur before editing. With explicit standard-stream
callbacks, it uses those streams and emits BS-space-BS for deletion without
acquiring a display. Host sanitizers, installed-SDK relocation/packaging and
HP39g+/HP50g Direct and Stock physical-key editing checks pass, including independent
pixel comparison after overflow rejection, backspace and scrolling. Wider
native acceptance is pending.

Including `hpconio.h` supplies `gets(array)` and `_gets(array)` call macros for
fixed `char` arrays, including struct members, in C and C++. Their declared
array extent becomes the editor capacity; the argument is evaluated once.
Pointer expressions (including interior pointers, function results and a choice
between buffers) have no declared array extent and fail with `EINVAL` before
consuming input or changing the buffer. Use `hpclang_hpgcc_gets(pointer, capacity)`
for those cases and variable-length arrays. This avoids relying on compiler
object-size inference, which can lose member bounds through pointer expressions.
These aliases do not export an unbounded function symbol or support taking its
address. Define `HPCLANG_HPCONIO_NO_GETS_ALIASES` before including the header to
disable both macros. The maintained console E2E now calls the historical name
for its guarded four-byte buffer, overflow rejection, backspace and scroll-undo
checks; all six Direct and all six Stock targets pass locally with independent
console/editor pixels and normal return. The installed-SDK C++ input client
exercises both spellings and passes relocation/packaging validation.

`hpstdio.h` exposes `readint()` and `readdouble()` without enabling default
stdio merely by including the header. Calling either uses the bounded editor
and respects explicit stream ownership. Their 32-byte local storage admits 31
input bytes; excess characters are rejected while backspace remains available.
Both accept a numeric prefix, matching the historical `atoi/atof` use:
`123tail` reads as 123. Integer conversion is decimal; double conversion uses
C `strtod` syntax. Unlike the reviewed historical floating parser, this accepts
leading whitespace and standard C hexadecimal/infinity/NaN forms, and applies
the exponent of a valid prefix even when trailing text follows it. Historical
floating-parser arithmetic and malformed-exponent quirks are not reproduced.
No conversion returns zero with `EINVAL`. Integer overflow
returns `INT_MIN/INT_MAX` with `ERANGE`; double range errors follow `strtod`.
Input error/cancel returns zero with its error; empty EOF returns zero with
stream EOF available to the caller. Successful conversion preserves errno.
For full-line validation and separate result/status, use the clean text-input
parsers. Host sanitizer acceptance covers prefix/boundary/range/error behavior;
ARM build/analysis, HP39g+ Direct and HP50g Stock physical-key numeric input,
and installed-SDK relocation/packaging pass locally. Wider native and CI
acceptance of these two adapters remains pending.

The integer family also supplies `readuint`, `readhex`, `readlonglong` and
`readulonglong`, with the shared `LONGLONG/ULONGLONG` typedefs. Source review of
HPGCC 2.0's `atoui_base/atoull_base/atoi_base/atoll_base` establishes digit-prefix
parsing from the first byte, without skipping whitespace or accepting `+`.
Signed decimal forms accept a leading `-`; unsigned forms do not. `readhex`
accepts mixed-case bare hexadecimal digits: `0xff` therefore converts the
initial zero only. These rules also correct the initial `readint` adapter's
overly permissive use of `strtol`. All integer forms saturate at their type's
limit with `ERANGE`, replacing historical overflow behavior. Host sanitizers
cover signed/unsigned limits, invalid prefixes and read errors. ARM analysis
and HP39g+/HP50g Direct plus HP50g Stock physical-key acceptance pass locally.
The relocated SDK builds and packages a C++ client using all six numeric entry
points and the shared historical integer typedefs. The combined Display payload
exhausted HP39g+ Stock memory in its 16-level display check before reaching
console input. Console/input tests now form a separate `hpgcc-console` runtime
suite; the split console passes HP48gII/HP49g+/HP50g Direct/Stock and HP39g+
Stock, including independent pixels and normal return. Split Display passes
HP39g+ Stock with its original allocation and gray-level assertions. Remaining
target and CI acceptance is pending.

`hpstring.h` and `hpconio.h` also expose the 1.0/1.1/2.0 `ints/uints` helpers.
Bases 2–36 use lowercase digits. Other bases retain the historical `"0"` result,
with a minus sign for negative signed input. Returned text is borrowed static
storage: `uints` and nonnegative `ints` share a buffer; negative `ints` has its
own buffer. Copy text before another call can overwrite it. Calls allocate
nothing and preserve errno. `INT_MIN` is handled without the old signed-negation
overflow. All bases and signed/unsigned boundaries pass host sanitizers and ARM
analysis; HP39g+/HP50g Direct, HP50g Stock and updated installed-example
relocation/packaging checks pass locally.
The reviewed HPGCC3 source does not provide these same helpers.

## Historical formatted-input entry points

`hpstdio.h` provides `_scanf`, `_sscanf` and `_vsscanf`, as declared by HPGCC
2.0 `sources/hplib/hpstdio.h`. The original `examples/scanf.c` date/time format
is covered by a regression test. String conversions delegate to standard C
`vsscanf`; standard `scanf`, `sscanf` and `vsscanf` names remain unchanged.
This does not reproduce the old `_vsscanf.c` parser's documented incomplete
features or conversion bugs.

`_scanf` retains the historical read-one-line-then-parse behavior, using the
existing bounded console editor with a 1024-byte buffer. It accepts at most
1023 calculator bytes; further typed characters follow the editor's full-line
behavior until deletion or submission. EOF without input, cancellation and
input failure return `EOF`, preserving the editor's error indication. Use
conversion widths for destination arrays, as with standard C scanning.

Local sanitizer tests cover the original date/time conversion, `va_list`,
field widths, suppression, scansets, `%n`, partial conversion and input failure.
ARMv4T compilation and analysis pass; `_scanf` has a 1056-byte own frame,
excluding nested editor/libc stack use. The installed-SDK gate compiles and
links `tests/sdk/formatted-input.c` as both C and C++ after relocating the SDK
to a path containing spaces. It validates their HPC1 images and six-model
launchers alongside the existing SDK examples. Two clean builds produce 257
byte-identical release outputs. All six Direct and all six Stock executions
of the installed C/C++ fixture subsequently pass independent source/artifact,
result and settled-return audits. PR #32 is accepted and merged as `2f60c739`;
its exact-head CI passes seven workflows and 203 jobs, with one intentional
evidence-publisher skip. These results cover the formatted-input entry points,
not physical-hardware qualification or completion of the whole M8.4 stage.

## Historical tones and packed BCD

`hpsys.h` supplies `sys_playTone2(frequency_hz, duration_ms)` and
`sys_playTone(frequency_hz, duration_cs)`, where `cs` means hundredths of a
second. Both use the owned sound service, block until completion and restore
borrowed PWM/pin state. Their historical void signatures report errors through
`errno`; no raw timer setup or slow CPU mode is required. A nonzero frequency
with zero duration is a no-op. Zero frequency is invalid. Centisecond values
that cannot fit in the service's 32-bit millisecond duration fail with `ERANGE`
before playing.

The reviewed 1.1 `sys_playTone2` implementation establishes Hz and milliseconds.
The older `sys_playTone` headers warn that parameter interpretation may be
wrong: its cycle count implies hundredths of a second, but its delay assumes
600 kHz while the historical tick service uses 750 kHz. The adapter implements
the nominal units, not that clock error, arithmetic overflow or raw pin writes.

`kos_beep` has a separate mode contract. HPGCC's wrapper waits
on `kos_CheckBeepEnd`, whose result is affected by the supplied mode flags.
HP50g ROM inspection indicates that bit 1 selects completion waiting, while
bit 0 permits a later request to replace the active tone. The admission check
uses the active request's flags, so treating `override` as an ignored Boolean
would change overlapping-call behavior. Controlled native-state probes on all
six models confirm the completion-query truth table and rejection of a new
request while the active flags prohibit replacement. The low-level driver
returns -1 in that case, but the public KOS entry discards it and returns zero.
These probes restore the native state and return normally; they do not start
tones or verify real asynchronous timing and permitted preemption. The adapter
must apply this completion/preemption policy to the owned asynchronous service
described below; blocking `hpclang_sound_play` alone does not implement it.

Current asynchronous tone implementation (emulator gates accepted in #25):
`hpclang_sound_start`, `hpclang_sound_status` and `hpclang_sound_stop` now use
PWM2 output plus an interrupt-only watchdog deadline. Stock can already own
PWM3/PWM4, so the production service does not assume either channel is free.
Admission checks that the watchdog is idle and mapped correctly, disables
reset output, and borrows an isolated IRQ vector and stack. A real IRQ stops
the tone while application code is busy; status queries do not drive expiry.
The foreground collector restores the IRQ bank and vector after completion,
which cannot safely happen while the handler is executing on that stack.
Explicit cancellation and runtime exit also release the lease. Power-profile
changes and blocking playback reject an outstanding asynchronous lease.

The clock serializes monotonic state under interrupt masking, and the handler
uses a masked clock-read path while preserving interrupted `errno`. Shared
register tests cover deadline chunking, admission rollback, replacement,
cancellation and restoration. The emulator watchdog overlay now converts PCLK
cycles to microsecond scheduling and preserves fractional cycles; independent
arithmetic and register-model tests pass under sanitizers. Earlier investigation
and intermediate results are retained in the [roadmap](roadmap.md).

Public async replacement, autonomous stop, cancellation and restoration pass
all six Direct and all six Stock models locally. Normal exit and `_Exit` each
pass all six Direct targets;
both exit paths also pass HP50g Stock. The exit
fixtures inspect real cleanup before power, launcher or host restoration can
hide missing releases. A negative control that skips cleanup fails at that
boundary. Runtime CI now schedules both exit variants across all six Stock
models and all three Direct families, retaining the blocking-exit suite.
These gates pass on accepted head `752b8999`, merged in #25 as `3c484673`.
Both [PR Runtime](https://github.com/maxmixalex/hpclang/actions/runs/40709124150)
and [push Runtime](https://github.com/maxmixalex/hpclang/actions/runs/40709112604)
pass all three variants (`system-services`, `system-services-exit` and
`system-services-immediate`): three Direct families covering six models and
six individual Stock models, 54 jobs across the two runs. The test executes
async and KOS assertions before its PASS marker; exit wrappers inspect cleanup
before launcher restoration. Relevant runtime, headers and test source blobs
match accepted main. Earlier unrelated or intermittent CI failures retain their
own investigation status; these passes do not prove their causes fixed.

HP39g+, HP39gs and HP40gs are included in these tone gates. This is square-wave
tone/beep playback, not a PCM/WAV file player. Native emulator results do not
establish audible output from physical hardware.

`kos.h` exposes the accepted tone compatibility subset, `kos_beep` and
`kos_CheckBeepEnd`. `kos_beep` accepts Hz in 1..15000 and nonzero milliseconds;
the identical validation instructions in all six ROMs establish these bounds
and the historical invalid-argument return of -51. The adapter also sets
`errno=EINVAL`. Bits above the low two do not affect waiting or replacement.

| Mode low bits | Call waits | Later KOS request may replace this tone |
| --- | --- | --- |
| 0 | No | No |
| 1 | No | Yes |
| 2 | Yes | No |
| 3 | Yes | Yes |

If the old KOS request forbids replacement, the new request returns zero
without playing and waits according to the **old** mode, matching the ROM
wrapper. `kos_CheckBeepEnd` is false only while a KOS tone with its waiting bit
set is active; true does not necessarily mean silence. Completion queries
collect finished resources. Clock failures also terminate the Boolean query
with true and set `errno`; callers needing a distinct error result should use
`hpclang_sound_status` instead. `kos_beep` returns -1 with `errno` on runtime
resource/clock failure, making these additional service errors observable.

Cancellation uses `hpclang_sound_stop`. A canonical start replaces the client
identity as well as the tone, so old KOS mode bits cannot leak into later
playback. KOS will not implicitly replace a canonical tone: it returns -1 /
`EBUSY`. The same foreground-only interrupt ownership constraints documented
in `hpclang/sound.h` apply. This subset does not expose raw KOS syscalls.

Host sanitizer checks cover all sixteen low-nibble states crossed with four
incoming modes, overlapping waits, failure propagation, invalid inputs and
client identity. All six Direct models pass native KOS waiting-duration,
actual PWM replacement/rejection, busy-loop autonomous completion and restored
hardware checks. All six Stock models also pass. Both KOS-entry normal exit
and immediate exit pass all six Direct/Stock models locally, including hardware
restoration before launcher return. These emulator gates are accepted in #25;
other M8.4 historical API/application coverage remains open.

Packed-BCD adapters follow the 1.1/2.0 contracts:

- `sys_bcd2bin(value)` converts the low **two** nibbles. Its macro evaluates the
  argument once; a callable symbol is also available for function pointers.
- `sys_bcd2bin_nibbles(value, count)` uses the absolute count, capped at eight.
  Zero count returns zero; even `INT_MIN` is handled without signed overflow.
- `sys_bcd2str(value)` formats up to eight digits without leading zeros and
  returns a borrowed static buffer; zero produces `"0"`. Copy the text before
  another call. The function is not reentrant.

These helpers preserve historical nonvalidating nibble behavior: values 10..15
contribute their numeric value to base-ten accumulation, and string conversion
maps them to `:` through `?`. They are not hexadecimal formatting routines.
HPGCC 1.0's `sys_bcd2str` instead returns character values in ARM registers;
that ABI requires migration to the string interface. Its `sys_bcd2bin` also
omits the high-nibble shift; the adapter does not reproduce this numeric bug.
HPGCC3 declares the nibble conversion but comments out the string declaration.

Host tests cover conversion edges, borrowed text, tone units, overflow and error
propagation. The HPGCC System E2E exercises both tone spellings with measured
duration bounds, BCD results and independent report pixels. The separate sound
service tests cover hardware ownership and restoration.
Both tone spellings and BCD checks pass all six Direct and all six Stock targets
locally, including normal Stock return. The relocated installed SDK builds the
updated example for C/C++ launcher and Aplet acceptance. Runtime and Quality CI
are accepted on `c2fb66fe`.

## Historical slow-mode selection

The `sys_slowOn` and `sys_slowOff` source adapters are separate from RTC ticks.
They select the owned ECONOMY and HOST profiles respectively, matching the
1.0/1.1/2.0 application's slow/normal-speed intent. ECONOMY uses at most 12 MHz
and retains an already slower host clock. HOST restores the configuration
saved when entering ECONOMY; it does not force the historical assumed normal
speed or fixed LCD divider. Repeated calls are idempotent profile selection,
not nested scopes. The historical void signatures report service errors through
`errno`, including `EBUSY` during sound playback. Runtime exit restores the
borrowed profile even if the application omits `sys_slowOff`. This does not
provide raw `sys_clksave/restore`, PLL control or overclocking adapters.
All six Direct and all six Stock targets pass repeated profile selection,
frequency bounds, monotonic continuity and host-frequency restoration, with
independent report pixels and normal return. The relocated SDK also builds the
updated example, six-model launchers and three HP39 Aplet families. Runtime and
Quality CI are accepted on `c2fb66fe`.

## RTC tick compatibility requirements

The `sys_setRTCTickPeriod`, `sys_isRTCTick` and `sys_waitRTCTicks`
adapters form one stateful interface; `sys_waitRTCTicks` is not a fixed-unit
delay. The reviewed four-generation implementations establish these contracts:

- A period selector `n` in 1..127 means `(n + 1) / 128` seconds. The software
  default is 15 (8 Hz). Odd half-microsecond periods must not accumulate drift.
- In 1.1/2.0/3, setting a valid selector returns the previous selector; zero or
  values above 127 query the current selector without changing it. Version 1.0
  has a void setter instead. The later software selector does not establish
  what period an unrelated caller has written directly to hardware.
- `sys_isRTCTick` consumes one pending indication. Multiple expirations before
  a poll coalesce into one indication; there is no accumulated tick count.
- `sys_waitRTCTicks(count)` repeatedly consumes indications; nonpositive counts
  return immediately. A preexisting pending tick can satisfy the first count,
  so multiplying count by the period is not equivalent.

The historical implementation changes TICNT and clears the RTC bit in SRCPND.
The adapters now use the physical tick latch with an explicit polling lease.
A query does not access hardware. A valid setter returns zero on failure with
`errno`, leaving its software selector unchanged; polling returns -1 on error,
and a failed poll terminates the void wait function. Unknown models report
`ENOSYS`; conflicting RTC modes report `ENOTSUP` or `EBUSY`. The cooperative
timer's accumulated-expiration count is not substituted for this latch.

The internal physical-tick lease engine now saves the host divider/enable and
tick interrupt mask, retains a pending indication across period changes, and
consumes one indication per poll. Release restores the saved configuration;
an initial indication survives only if the application never consumed it.
Unrelated source/selected-pending bits and mask changes are preserved. FIQ
routing, RTC test/reset modes and an inconsistent selected interrupt are
rejected before writes. Host tests cover all 256 selector byte values,
coalescing, pending consumption/preservation, disabled host ticks, repeated
release and conflicts, including ASan/UBSan. The previous sub-period hardware
phase cannot be restored when reprogramming the divider. The three public
adapters are wired into the SDK, with optional cleanup on normal exit and
`_Exit`. Interface and both exit-path host tests pass under ASan/UBSan, and
ARM applications/launchers build. All six Direct targets and HP50g Stock pass
the pending-first-wait, coalescing and physical-period E2E checks; HP50g's final
Stock state restores TICNT to its host value after the app leaves selector 127
owned. A maintained Direct return gate now compares RTCCON, TICNT and the tick
source's routing/mask before frontend restoration or resumed Stock can conceal
a missing release. All six Direct targets pass this gate. An HP50g `_Exit`
variant also passes; a deliberate omission of cleanup is rejected with
`rtc-tick-state`. The relocated installed SDK builds the timer example using
all three adapters, C/C++ clients, six model-specific notebooks and three HP39
Aplet families. All six Stock models now pass the full interface/timing payload,
independent report-pixel checks and normal return. Host/ARM Clang analysis passes
across the batch's 265 sources and 777 distinct configurations. Runtime and
Quality CI are accepted on `413e5891`; the HPGCC system jobs pass in all three
Direct families and all six Stock models.

## SD media discovery and replacement

The current local adapter adds `FSInit`, `FSRestart` and `FSShutdown` and retains
the original card CID and mounted MBR slots. `FSVolumeInserted` returns
`FS_NOCARD` on absence and persistent `FS_CHANGED` on replacement, including an
unformatted replacement after initial FAT acquisition. `FSInit` is idempotent;
it does not silently adopt a different card. `FSVolumeMounted` describes the
initialized volume set, not live insertion. Call `FSRestart` to adopt the new
card and reset the adapter's working directories. Initial acquisition still
requires a supported FAT card.

Restart/shutdown close and free all adapter-owned files and directories, even
when the removed card makes close report an error. `FSClose` likewise consumes
an owned handle on close failure; do not retry it using the old pointer.
Caller-owned directory-entry metadata still needs `FSReleaseEntry`. These
operations leave independently owned clean storage clients and the shared
controller lease alone; the runtime restores the controller at application
exit. A returning CID never makes stale handles valid again.

Host ASan/UBSan checks execute the production adapter, namespace and FatFs core
through removal, blank-card replacement, return, stale-handle rejection and
restart with clean-client coexistence. A seven-observation trace matches the
unchanged HPGCC3 volume-insertion/presence functions. Installed/relocated ARM
builds include both original filesystem examples with `FSShutdown` retained.
The maintained Storage payload passes all six Direct models and HP49g+/HP50g
Stock SD launch/return, including A→B→A card changes and independent raw-card
content checks. This uses the same SD transport selected by Storage CI; the
USB harness does not prepare the media-swap fixtures. ARM static analysis of
both changed runtime units and the Storage entry passes. CI acceptance for
this addition remains pending; these results do not complete M8.4.

Historical HPGCC 2.0 `sources/fsystem/fsystem.h` and HPGCC3
`libs_workspace/headers/fsystem.h` distinguish `FS_NOCARD` from `FS_CHANGED`
and describe reinitialization after a card change. Those declarations do not
establish a safe Stock syscall sequence for every model. HPGCC3's
`libs_workspace/fsystem/common/sddriver/sddriver.c` reads GPF3 for card presence;
newRPL's `firmware/sys/target_50g/sddriver.c` independently identifies GPF3
presence and active-low GPD3 write protection. x50ng models the same pins.

| Capability | Clean equivalent / model | Adapter | Validation / remaining work |
| --- | --- | --- | --- |
| Query an absent card, insert it, retry before controller acquisition | HP49g+/HP50g: fresh GPIO sampling; no pin reconfiguration or repeated Stock `CHECKINSERT`. HP39/40 and HP48: `ENOSYS` | `FSVolumeInserted` uses the clean media query | Host register-transition and ownership tests; formal regression accepted on `256e8496` |
| Observe write protection before acquisition | HP49g+/HP50g: GPD3 sampled per attempt; absent media does not require a protection read | Existing open/attribute/volume adapters inherit the mounted policy | Host polarity/change/error tests; formal regression accepted on `256e8496` |
| Remove/replace a mounted card and recover stale handles | HP49g+/HP50g: observed absence or transfer failure invalidates the mount; new path operations remount and stale objects fail without flushing old data | Stream adapters inherit recovery; #41 implements `FSInit`/`FSRestart`/`FSShutdown` and persistent `FS_CHANGED`, with current integration CI pending | Host replacement/stale-handle/driver tests and six-model Direct plus HP49/50 Stock Storage pass; formal CI accepted on `56e4a9dd`. The EINT3 extension is accepted on `cada0f2e`: 68 host tests, HP49g+/HP50g Direct/Stock raw-image swap tests and all six CI workflows pass. A manual hardware-check package is provided, with physical execution nonblocking |

Pre-acquisition sampling and the owned removal latch are separate stages of
the same media lifecycle. Emulator tests establish stale-handle rejection and
remount behavior; the later physical card test remains a nonblocking follow-up.
