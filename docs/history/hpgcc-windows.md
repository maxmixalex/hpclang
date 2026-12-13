---
search:
  exclude: true
---

# HPGCC window adapter development

The compatibility library keeps the older event loop, callbacks and persistent
controls. For applications using this API, consult the
[migration guide](../sdk/migration.md) and [accepted scope](../development/hpgcc-compat.md#win-widgetevent-library).
The [original application tests](hpgcc-programs.md#original-window-application-gate)
cover the source changes needed for the reference clients.

These notes track the original behavior, implementation sequence and
intermediate checks. Pending items describe the revision under test.

## Historical window adapter feasibility

The 2026-10-24 review reads the retained HPGCC 1.1/39g distribution's
`sources/win` headers and implementations (`/work/hpgcc39-review` locally),
then compares all four original release archives. This is static source
evidence, separate from the subsequent implementation and runtime checks below.
The installed `winevent.h`, `wintimer.h` and `winkeys.h` now expose working
event/timer/key adapters. `winwidget.h`/`wincore.h` add custom components;
text, image, progress, menu, checkbox, chooser and box controls are exposed
together through `win.h`. The implementation and validation follow-ups are
recorded separately from this original static feasibility review.

| Release | Source/header files scanned | Window-family evidence |
| --- | ---: | --- |
| 1.0.3 beta | 309 | No `win_` references or installed `win*` headers in the scanned C/C++ sources/headers. |
| 1.1 with 39g support | 685 | 104 window implementation/header files and 13 installed window headers. Also includes `examples/win/simple.c`. |
| 2.0 SP2 | 712 | All 104 window source/header files and all 13 installed headers match 1.1 after newline normalization; neither comparison has missing or changed files. |
| HPGCC3 R004.revA | 552 | No `win_` references in the scanned sources/headers. `libs_workspace/headers/gui.h` instead exposes C++ `gApplication`, `gForm`, `gControl` and related classes. This is a distinct GUI API, not evidence for `win*` aliases. |

Reproduce the comparison with Python 3.11 or newer:

```sh
python tools/audit-hpgcc-windows.py /path/to/original-archives > window-audit.json
```

The tool reads caller-supplied archives without extracting their paths or
redistributing source. Its report contains archive SHA-256 identities, the
scanned file counts, reference filenames and exact normalized comparisons.
Version 2 also lists lexical function declarations/definitions with their source
paths. Both 1.1 and 2.0 have 75 distinct implementation names and 75 declaration
names, with the same discrepancies: two checkbox getters exist only under their
correct names in source; the header declares nonexistent `win_text_is_selected`;
and the disabled-color source mistakenly defines `win_softmenu_set_colors`
again instead of declared `win_softmenu_set_disable_colors`. hpclang provides
the real checkbox names and the intended disabled-color setter.

The installed SDK export gate derives 76 names from that source inventory plus
the repaired disabled-color declaration, then forces every function reference
into C and C++ ARM links and checks the resulting ELF symbols:

```sh
ATFE=/path/to/atfe python3 tests/compat/check-win-exports.py /path/to/original-archives \
  --sdk /path/to/installed-sdk --work /new/output/path
```

This checks availability and linkage, not behavior or historical binary ABI.
The gate passes against the relocated SDK in `/work/oct24-window-exports`.
Behavioral comparisons and native acceptance are recorded separately above.
The reviewed archives are:

```text
hpgcc-1.0.3-beta-Linux.tar.bz2
7041e368bcc47b2d4014f49a8e4ef8039716057415a0091cf80912c0fa115500
hpgcc1.1-with-39g-support-windows.zip
572fd81addd205a7e2bdc1a5ff3f893abaa2ea7ba990766c7f09da6a36226020
hpgcc-2.0-SP2-Linux.tar.bz2
e4f9d632e65316101717f39c00523c2f43608a11156d4a4d4e8fae3195771029
hpgcc3_R004.revA.tar.gz
a984795493f2e4cf79001e0f95824b9c76f20df6d38a071eb8f9deb7a650165d
```

| Historical behavior and primary source | Existing service and required bridge |
| --- | --- |
| `common/win_post_event.c` snapshots the current handler chain and invokes it synchronously until a handler returns nonzero. `win_add_event_handler.c` orders higher priorities first and newer equal-priority handlers first. Changes to registration affect nested/future dispatch, not the copied outer chain. | UI actions are application messages, not this dispatcher. Preserve synchronous return values, nested dispatch and snapshot lifetimes in a separate compatibility event layer. Do not defer an event carrying borrowed stack data. |
| `common/win_init.c` installs keyboard, repaint and timer generators on the idle event in that priority order. `win_event_loop.c` repeatedly dispatches idle until quit. | A compatibility loop can drive existing keyboard, UI and clock services, but must preserve ordering, callback consumption and quit behavior. Rendering must occur outside the declarative view's pure construction phase. |
| `common/_win_timer_generator.c` invokes due timers from the idle handler. Periodic timers advance the previous deadline and may catch up repeatedly; delay timers schedule from the time after the callback. Nonzero callback results remove the timer. | Use monotonic time in foreground dispatch. The RTC coalescing adapter and asynchronous audio IRQ are not substitutes for these timer semantics. Define and test invalid intervals and callback-side cancellation before publishing adapters. |
| `common/win_remove_widget.c` deinstalls handlers and updates focus; `win_widget_destroy.c` invokes destruction and frees memory separately. | Retained compatibility objects must own state and stable UI keys, with distinct install/remove/destroy operations. Removing a declarative node alone does not satisfy old pointer ownership or an in-progress event snapshot. |
| `text/win_text_new.c` maintains editable byte text, cursor state and a blink timer; `win_text_set_text.c` copies replacement text. `checkbox` owns selection and updates menu bindings. | Labels, controlled `hpclang_ui_text_input` and `hpclang_ui_toggle` provide rendering/input foundations. A bridge must accept proposals into its own state before redeclaration, translate legacy byte text explicitly and preserve getter lifetimes. Direct aliases would change who owns the model. |
| `choose/win_choose_set_choice.c` uses a past-end selection for NULL or an unmatched choice; `win_choose_get_choice.c` then returns NULL. `winsoftmenu.h` provides up to 30 entries with enabled states and associated events. | Compose selection/menu views from existing controls while retaining no-selection, dynamic option identity, menu paging and model-specific function-key routing. A fixed six-button view is insufficient. |
| `progress/win_progress_set_value.c` clamps a double to its range. `win_progress_new.c` implements four orientations, slider key-repeat, focus changes at limits and change events. | The canvas callback can render a progress view, but the compatibility layer must retain numeric state, orientation, repeat timing and focus behavior. A painted rectangle alone is not a slider adapter. |
| `winbox.h` exposes row/column placement, weights, preferred sizes and alignment; `winimg.h` combines an HPG pattern and image. | Compare legacy layout results with row/column/scroll composition, and preserve borrowed image lifetimes and clipping through the canvas/surface backend. Preserve those grid parameters; the original API has no row/column span parameter. |

Header/source discrepancies also need explicit treatment: this distribution's
`wincheckbox.h` names `win_text_get_text` and `win_text_is_selected` in its
checkbox declarations. A declaration inventory must be checked against actual
exported implementations and application use before generating aliases.

Source fingerprints for the dispatch/timing findings (SHA-256):

```text
common/win_post_event.c
19399f4eb254d1175eedc230a4f786dfe1e27a8b9013eba91ed95f000b9e06d9
common/win_add_event_handler.c
be05eb8b7ecc671078ad2a2cb0547433c319a55d9f74235098e1727d9c30331a
common/_win_timer_generator.c
04033bf94a0c72d7df31d10ee0c39da56cd7c313c01cbe933a5436d77488c0cf
```

## Timers, idle work and repainting

The internal `win-timers` scheduler now preserves the original queue ordering,
periodic catch-up, post-callback delay, cancellation and nested processing.
It uses caller-owned slots and an injected monotonic clock; no hardware IRQ or
allocation is involved. A callback budget retains outstanding due work. Event
preflight failures retain the undelivered timer; clock/rescheduling failures
after delivery release that timer without replaying its callback. Both 1.1
and 2.0 original implementations match eight scenario traces under ASan/UBSan.
Additional focused tests cover capacity, budget, clock and overflow failures;
host/ARM analysis and six-model C/C++ launcher builds pass. The public interface
and device-clock integration are described below; widget integration remains open.

The internal `win-loop` now dispatches idle through this event bus. It retains
the original entry-time quit reset and shared quit flag for nested runs. A
handler consuming idle does not terminate the loop; requesting quit allows the
current snapshot to finish. Bounded runs leave pending timers and registrations
intact. Host integration checks the keyboard/repaint/timer priority sequence,
timed quit, consumption, nesting and failed-dispatch retry. Those generators
are controlled test callbacks. Subsequent device-input/rendering/public adapter
integration and its native evidence are described below.

The internal `win-keyboard` generator now uses the existing model-aware
historical matrix reader, with an explicit checked read result. As in the
original `_win_key_generator.c`, it updates the baseline before callbacks and
dispatches changed bit numbers in ascending order. Nested polling sees that
baseline; consumption applies to one key event. Codes remain physical matrix
positions, including HP39's distinct modifier labels, rather than text. Read
failure leaves the baseline unchanged. Dispatch failure is latched and requires
the owning loop to stop and unwind before reinitialization, since an earlier
key may already have been delivered. Host tests exercise all 60 physical inputs
on all six model mappings, mixed transitions, nesting and partial failure.
The internal `win-drivers` idle callbacks now connect this generator and the
timer pump to the loop. Their device-clock callback uses checked
`hpclang_time_read_us`, with timer intervals in microseconds. A dedicated loop
failure latch preserves the first errno across nested runs, quit and later
callbacks. This is separate from historical handler consumption; an ordinary
nonzero callback still does not quit or fail the loop. Driver failures consume
idle and propagate to the caller; the owner must unwind before reinitializing.
Host integration covers timed quit, keyboard/clock failures and insufficient
snapshot capacity during nested key dispatch. Subsequent native interaction,
repaint and public API validation are described below; widgets remain open.

The internal repaint coordinator preserves the original request lifecycle:
requests coalesce, pending clears before target preparation, repaint dispatch
is synchronous, and presentation follows even when a handler consumes the
event or requests ordinary quit. Requests raised during painting remain pending
for another frame; explicit nested repaint retains that sequencing. Checked
prepare/present hooks allow the future rendering owner to propagate failures
through the loop latch, skipping later stages without replaying drawing.
Host tests cover coalescing, re-request, nesting, consumption/quit and each
failure stage. Their hooks record calls rather than draw pixels; surface/UI
integration and calculator rendering acceptance remain unfinished.

Checked HPG frame hooks now provide a concrete repaint backend: acquire or
reuse HPG's display lease, clear the current surface, and publish/flip after
the callbacks. Existing grayscale and buffering choices remain intact, and a
foreign clean display lease returns `EBUSY`. HPG cleanup retains ownership of
release. Pixel tests use actual HPG/surface code across 2/4/16 levels and both
buffering modes, checking successive frames, stale-pixel clearing, failed-flip
front preservation and ownership conflicts. Their display session is a host
fixture; the separate native event/timer/repaint acceptance is described below. Legacy
single-buffer draw calls can publish before the final hook; no atomic-frame
guarantee is introduced. Declarative widget bridging remains separate work.

## Public events, timers and keys

`winevent.h`, `wintimer.h` and `winkeys.h` expose event/timer/key services and the repaint
request. They preserve user IDs starting at 8, synchronous callback results and
positive millisecond timer intervals. The checked `hpclang_win_error`,
`hpclang_win_step` and `hpclang_win_reset` extensions make failures of historical
void functions observable. Default limits are 64 handlers (six reserved),
256 concurrent snapshot entries and 32 timers; exhaustion latches `ENOSPC`.
Reset is rejected during callbacks and does not release HPG's shared display.
The shipped `hpgcc-window` example builds and links all six launcher variants;
native execution remains pending. The installed/relocated SDK gate now passes
for this client in C and C++23, all six launchers and three HP39 Aplet variants;
453 complete-gate release artifacts match across two clean builds.
The maintained `tests/e2e/hpgcc-window` client now passes all six Direct and all
six Stock targets: four real 30 ms callbacks, synchronous consumed user events,
four repaint cycles, independent final-frame pixels and settled native return.
This native fixture uses HPG mono double buffering. Its Runtime CI manifest now
runs the same client and pixel verifier; formal CI acceptance remains pending.
Custom components now use `win_wcore_alloc` with installation, removal,
destruction and preferred-size callbacks. Geometry, borrowed fonts, colors,
transparency, focus notifications and base painting follow the historical
interfaces. Base painting retains the preceding pattern/XOR mode for the
background, then selects foreground/font, solid pattern and PAINT mode. Clip
right/bottom endpoints remain exclusive. Host tests exercise production HPG
pixels as well as lifecycle callback ordering and event-snapshot lifetime.

Remove components before destroying them, and wait until event/timer dispatch
returns before destruction. Destruction inside callbacks and reset with installed
components return EBUSY. Membership changes inside lifecycle callbacks also
return EBUSY. Cleanup/unregistration stays available after a latched error.
Invalid geometry is rejected without changing the previous bounds; failed
construction leaves application data ownership with the caller. This is local
custom-component implementation, not acceptance of concrete historical controls,
the complete `win.h` umbrella, or original multi-control applications. Native execution gates remain open. The optional
`tests/compat/check-win-widgets.py` compiles 21 original functions from each
caller-supplied HPGCC 1.1/2.0 archive. Both match 86,172 trace lines across 384
scenarios, including focus callback order, safe current-node removal, component
properties and painting calls. It excludes the original dangling-cursor UB;
separate sanitizer tests cover the repaired removal. An intentionally wrong
transparency conversion is rejected by the comparison. The expanded
relocated SDK gate passes custom components in C/C++23, all six launchers and
three HP39 Aplet variants, with 517 byte-identical release outputs across clean
builds (process 14783, exit 0).

## Keyboard state and the installed example

An internal `win-key-state` engine now reproduces the original default key
handler's Alpha/Shift latches, held-state metadata and character tables. Its
injected synchronous post preserves one-shot clearing before typed callbacks,
modifier snapshots after those callbacks, and nested modifier notification order.
Failures of typed/modifier/repaint posts are latched after partial delivery;
a callback returning -1 remains a completed dispatch result. The public window
service now installs the original-priority (2000000000) press/release translators.
`winkeys.h` provides the historical event/state constants and typed payload fields;
callback payloads are borrowed synchronously, including independent nested payloads.
Earlier physical handlers can consume events before translation. Invalid key codes
and nested dispatch failures latch the window error; reset clears modifier state.
Character mapping retains the historical `hpkeyb49.h` numeric namespace on every
model, including HP39, rather than interpreting each model's printed key legends.
Use the canonical text-input service for model-native text interpretation.
Modifier notifications synchronously post repaint event 7, as in the original;
these posts do not run the idle frame begin/present hooks. A default repaint
handler at priority 2000000000 draws Alpha/Shift segments through HPG: white
when off, black when on/held, and gray 9 for locked Alpha. HPG's PAINT/XOR and
buffering rules apply, and earlier handlers may consume repaint. A checked
internal indicator hook propagates acquisition/segment/publication failures to
the window loop; the public void HPG function keeps its existing contract.
`tests/compat/check-win-key-state.py <archive-directory>` compiles caller-supplied
1.1/2.0 sources under ASan/UBSan and compares 94,253 trace lines, including held
Alpha, crossed shifts and nested callbacks. Both references match; a deliberately
wrong alpha mapping is rejected. Focused failure tests, host/ARM analysis and
six-model launcher compilation pass. Public integration additionally passes
ASan/UBSan checks for polled matrix transitions, one-shot Alpha, nested payload
lifetimes, preempted physical events, callback -1 results and error propagation.
The public adapter passes host analysis and six-model ARM compilation. Native
physical input and native modifier-indicator acceptance remain required; the preceding native
window evidence predates this integration. The installed window example now
uses typed digits to move the rectangle and ON to exit. Its relocated C/C++23
SDK builds, six-model launchers and three HP39 Aplet variants pass, with 453
byte-identical outputs from two clean builds (`/work/oct24-win-keys-sdk.log`).
This validates header delivery and application packaging, not physical input. The complete
SDK gate was rerun after checked indicator integration and passes the same 453
reproducible outputs, six-model launchers and three HP39 Aplet variants
(`/work/oct24-win-indicator-sdk.log`, process 71681 exit 0).

The maintained window fixture additionally passes all six Direct models with
real GPIO input: 22 press/release transitions and five expected typed callbacks
in each of single/double-buffer gray16 modes. An independent verifier checks all
pixels in 44 LCD/status captures per model and actual page exchange. One-shot
and locked Alpha, digits, left-shift lowercase and right-shift unmapped keys are
covered; a corrupted locked-Alpha status pixel is rejected. The original timer,
final-frame and settled-return checks still pass. Stock execution of this new
fixture found an HP39g+ launch-boundary failure: the first poll also observed
Stock's still-held Enter key. Saved RAM proves matrix bits 7/60 and two edges
for the first requested Alpha. The test now announces payload entry, waits for
launch-key release before installing observers, and retains the first failure
code. The fixed HP48gII Direct and HP50g Stock runs pass all input, status-frame,
page-exchange and return checks (59175 exit 0). Fixed HP39g+ Stock also passes
(69002 exit 0), including all 44 independently checked status frames. Fixed
All six corrected Stock models now pass the same checks (final process 68792
exit 0); each model retains its JSON result and all 44 frame/register pairs.
The original three-model HP39 failures remain preserved. Shipped-example native
execution, CI acceptance and full widget compatibility remain open. The integrated
136-test ASan/UBSan suite also passes (671.25 seconds), as do full formatting
and lint checks; whole-repository host/ARM analysis is still running. This is emulator GPIO evidence, not a physical-calculator test.

The installed window example passed the default animation on all six Direct
models. The original witness captured the final rectangle before HPG cleanup.
The Stock test in `tests/e2e/hpgcc-window/verify-example.py` runs the actual
launcher on HP49g+ and HP50g. It checks timer motion, typed digit input and
return to a suspended UserRPL program after timeout or ON. The example
waits for key release because ON could interrupt the caller's next command.

## Comparing event behavior with the original implementation

The useful implementation path is an owned compatibility state/event layer
above the accepted UI, beginning with dispatch and widget lifetimes, then
text/checkbox and the more stateful controls. These remain retained adapter
work, not approved omissions. The cross-version comparison establishes a common
1.1/2.0 implementation baseline; it does not establish a binary ABI or cover
HPGCC3's different GUI object model. Before acceptance, run original widget
applications with documented edits. The retained 1.1 `examples/win/simple.c`
is a concrete candidate: it combines a four-action soft menu, label, editable
text, menu-bound checkbox and all four slider orientations. Its bottom slider
starts at y=65, so 64-line models require an explicit layout/scrolling adaptation;
dropping that control would not preserve the example. Required
tests include priority/tie ordering, nested dispatch during removal, borrowed
payload lifetime, timer catch-up versus delay, removal during callbacks,
focus/menu transitions, exhausted storage and exit cleanup. Cross-model UI
pixels and Stock return must follow; passing current clean-UI tests alone is
insufficient evidence for historical semantics.

The initial internal `runtime/core/win-events` foundation now implements
synchronous snapshot dispatch with caller-provided registry/snapshot storage.
It preserves higher-priority/newer-tie ordering, nonzero callback results and
outer-snapshot stability while nested dispatch observes registry changes.
Registration or snapshot exhaustion reports `ENOSPC` before partial delivery;
reset during a callback reports `EBUSY`. Callback data is borrowed, so removal
does not permit freeing data still captured by an outer dispatch. Duplicate
removal follows the first matching callback/data in dispatch order, as the
historical implementation does even across different priorities.

The `win_events` host test passes ASan/UBSan, including callback-side mutations,
self-removal, nested exhaustion, short-circuit cleanup, extreme priorities and
borrowed stack arguments. Host and ARM analysis and C/C++ six-model launcher
builds pass. This initial module establishes dispatch semantics; the later
installed interfaces, event namespace, idle loop, timers and native validation
are described above. Complete original-widget-application compatibility remains
open.

The optional POSIX-host differential gate also compiles the original
`win_add_event_handler.c`, `win_remove_event_handler.c` and `win_post_event.c`
from each caller-supplied 1.1/2.0 archive:

```sh
python tests/compat/check-win-events.py /path/to/original-archives
```

It runs the same callback driver against the historical and new dispatchers,
under ASan/UBSan. The host glue preallocates event-table rows, replaces hardware
initialization with an empty function and supplies the host standard library.
The sole edit to the historical function sources replaces their
`alloca(int)` declaration with the host `<alloca.h>` declaration. It does not
alter dispatch, registration or removal logic. No historical source is bundled
with hpclang, and this optional gate needs the external archives and a host C
compiler with sanitizers.

Both original versions match all 4,836 trace lines from priority/duplicate,
nested mutation, self-removal and 32 deterministic 120-operation sequences.
The trace SHA-256 is
`2d552d8e4d5fce5a18f9e411c56ccb4582820c600543947073d21ec5db9f5664`.
A negative-control candidate that reverses equal-priority insertion is rejected
with a trace mismatch. This strengthens the event-order evidence; event-number
registration, hardware initialization, timers, rendering and complete original
widget applications remain outside this comparison.

The same optional gate now also compiles seven original timer functions from
each archive and supplies a controlled nanosecond clock. Eight sanitized host
scenarios establish the timer contract before implementing its bridge:

- With a 10 ms period, dispatch first reached at 35 ms and callbacks taking
  6 ms, periodic callbacks run at 35, 41 and 47 ms until the callback stops them.
  Delay-mode callbacks instead run at 35, 51 and 67 ms.
- Equal deadlines execute the most recently inserted timer first. Duplicate
  callback/data or event/data removal cancels the earliest queued match.
- The currently executing timer is absent from the queue. Removing its own
  callback/data does not prevent its rescheduling; returning nonzero does.
- A nonzero event-handler return also cancels an event timer. Nested timer
  processing can execute another due timer while the outer callback is active.

Both versions produce timer trace SHA-256
`4d5c9cdf912ba42e47307c7035fd009e1c50869512caa17b750b528d49504647`.
The clock and table setup are host glue; timer algorithms are compiled unchanged.
These scenarios use positive intervals and valid registered events. They do not
establish invalid-input, allocation-failure or hardware clock behavior, nor do
they claim that a new timer adapter exists. A bridge must retain distinct queued
and executing timer lifetimes rather than silently changing self-cancellation
or rejecting all nested timer processing.

## Progress and slider adapter (local)

`winprogress.h` implements four orientations, clamped values, configurable range,
increment and repeat delays, value-change events, focus transfer at boundaries,
and a blinking focus pattern. Setters retain HPGCC's separation from change
events and preferred-size packing. Invalid nonfinite bounds, NaN values,
nonpositive increments/delays and invalid orientations are rejected; reversed
or equal finite bounds preserve the old range. Event -1 disables notifications.
Removal cancels blink and repeat timers even from the value-change callback.
Failed preferred-size computation preserves the previous component dimensions.

Production event/timer/HPG sanitizer tests cover all four direction pixel maps,
key increments/decrements, delayed and periodic repeats, release cancellation,
focus transfer, published blink pixels, callback removal, invalid values/types
and preferred-size overflow. The first blink assertion read the back page after
presentation; the corrected check observes the front page. Failure evidence is
retained. Native execution remains open;
the installed SDK client exercises these symbols in C/C++. The complete gate
passes six-model launchers, three HP39 Aplet variants, model-specific Notebook
builds and 517 reproducible release outputs (64824 exit 0).

The optional `tests/compat/check-win-progress.py` compiles eight unchanged
original progress-control functions from each supplied HPGCC 1.1/2.0 archive.
Both match 7,011 trace lines across 24 orientation/range/focus configurations,
including preferred sizes, rendering calls, pattern bytes, key-driven events,
repeat timing, release cancellation and focus transfer. Both sides use the same
production window foundation; HPG device calls are recorded, not rendered by
this comparison. Separate production HPG tests check pixels. A deliberately
reversed horizontal increment mapping is rejected. Invalid-input extensions and
safe removal during notification are covered separately, not claimed identical
to the original implementation.

The maintained native window fixture also passes the progress controls on all
six Direct models. Each executes 16 GPIO edges and eight value-change callbacks
across both buffering modes, checks focus and resulting values, removes and
recreates controls, and captures four 60% orientations for independent complete
pixel and LCD-mode checks. Existing keyboard/page-exchange and settled-return
gates still pass. Repeat/blink timing remains covered by host tests, not this
native tap phase. All six Stock models also pass the same independent input,
pixel and settled-return gates (9966 exit 0). The full 140-test sanitizer
regression passes (10200 exit 0); submitted in cb7c7bae, CI acceptance remains pending.

## Text label and entry adapter (local integrated batch)

`wintext.h` supplies labels and editable byte strings with historical arrow-key
focus/cursor behavior, backspace, left-shift delete-at-cursor, right-shift clear,
and blinking cursor glyph 28. The entry keyboard limit is distinct from storage
capacity: programmatic replacement may exceed the limit without increasing it
or automatically repacking. Borrowed mutable strings may be shortened in place;
use the setter for growth. Aliased replacement and allocation failure preserve
valid ownership and cursor bounds. Null pointers, wrong control types, invalid limits and dimension
overflow use the window error latch.

Sanitizer tests cover editing, focus, allocation failures, aliasing and mutable
buffer shortening. Production HPG/custom-font pixel tests check glyphs, cursor
replacement and clearing after deletion. The optional source comparison compiles
all three original text source files (four public entry points) from supplied
HPGCC 1.1/2.0 archives over the same production window foundation. Both match
13,837 trace lines, including four entry limits, multiline labels, high bytes,
programmatic over-limit replacement and 512 deterministic editing actions.
Both sides use unsigned char to match the ARM byte convention. A deliberately
wrong shifted-backspace precedence is rejected. These checks exclude original
undefined allocation/alias/mutable-cursor cases, tested separately as repairs.
The installed SDK gate passes C/C++ text clients, six-model launchers, all three
HP39 Aplet variants, model-specific notebooks and 517 byte-identical release
outputs (14789 exit 0; `/work/oct24-text-sdk.log`). All six Stock text models pass (18243 exit 0). This work is now integrated
locally into `m8-flash-write`; its CI submission/acceptance remains open.

The maintained native window fixture passes text controls on all six Direct
models (68819 exit 0). Per model it exercises 52 GPIO edges across both
buffering modes: insertion limits, cursor movement, backspace, shifted deletion,
clear and focus transfer. Independent complete-frame checks verify multiline
labels and adjacent entry glyphs with a known custom font. Existing keyboard,
progress, final-frame and settled-return checks still pass. Cursor timing
remains a host gate; all six Stock models also pass. CI acceptance remains open.

## Image adapter (local integrated batch)

`win_img_new` borrows an optional HPG pattern and image. Preferred size follows
the image, or is zero without one. Painting applies the widget background and
clip, fills the pattern, then blits the image; removal detaches repaint, and
destruction retains both borrowed resources. Allocation failures use the window
error latch and release partial state.

Production HPG ASan/UBSan tests pass pattern/image composition, source clipping,
background pixels, removal and borrowed-resource reuse, plus pattern-only and
empty construction. The initial expected pattern used screen-relative coordinates
and extended beyond the small host display; corrected expectations use the
relative pattern origin and fit the display. Failed evidence is retained in
`/work/oct24-image-pattern-origin-failure.log`; passing log is
`/work/oct24-image-tests.log`. ARMv4T compilation and analysis pass. SDK clients
include image construction; the complete gate passes (55970 exit 0): C/C++,
six launchers, three Aplet variants, notebooks and 517 byte-identical release
outputs (`/work/oct24-image-sdk.log`).
Original-source differential and native image-control acceptance remain open.

The image source comparison compiles unchanged `img/win_img_new.c` from both
HPGCC 1.1 and 2.0 over the same production widget/event foundation. All 32
resource/transparency/geometry combinations match 577 trace lines (SHA256
`4bf8c7cd9944ed93bc85a1c3b58f1a0b0182518dc87c964538f2ed0c14295bde`).
The missing-pattern negative is rejected; image reference and real HPG pixel
CTest targets pass under sanitizers. Logs: `/work/oct24-image-{reference,negative}.log`
and `/work/oct24-image-reference-tests.log`. Zero-sized drawing and allocation
failures are extension boundaries, not claimed identical call traces.

The native fixture now captures image-over-pattern pixels and borrowed-image
retention at checkpoints 700/800. Six-model Direct process 1287 uses separate
source `/work/oct24-image-native-src` and artifact `/work/oct24-image-native-arm`,
so the existing text-only Stock run keeps its original binary and evidence.
All six Direct models pass (1287 exit 0). Image Stock process 82374 runs in
that separate directory. Full 143-test control regression passes (63047 exit 0,
1553.33 seconds), as does whole host/ARM analysis (89153 exit 0, 357 sources).
All six Stock models also pass; text/image are submitted in PR #11, with CI
acceptance pending. The earlier analysis setup failure is
preserved; no source analyzer ran until the missing Git metadata was corrected.

## Soft menu adapter (independent menu batch)

`winsoftmenu.h` implements 30 copied five-byte labels, six visible items,
forward/back paging, enabled states, active/disabled colors, insertion, deletion
with bounded packing and synchronous events carrying borrowed extra data and
shift states. Alpha and right-shift NXT fall through. Full add returns -1;
invalid indices and null labels use the window error latch. Construction reads
model geometry without acquiring a display; rendering anchors at the active
64- or 80-line screen bottom.

This intentionally repairs original defects: unsigned backward-page underflow,
the duplicate ordinary-color symbol in the disabled-color source, and deletion
packing that retained a destination occupancy bit when moving an empty slot.
The normal 80-line layout retains six 22-pixel cells and five-byte labels.
Host ASan/UBSan tests cover every entry, five pages, wraparound, modifiers,
disabling, copied/truncated labels, gaps, insert/delete shifts, full capacity,
removal and 64/80-line placement calls. ARMv4T compile/analysis pass. Logs:
`/work/oct24-menu-sanitizer-{build,tests}.log`. This is isolated on
`m8-menu-controls` using `/work/oct24-menu-src`; original-source comparison,
production pixels, installed SDK and native acceptance remain open.

Soft-menu follow-up verification passes production HPG pixels on both 64/80-line
screens and both buffering modes: six cells, copied labels, disabled colors and
page-two contents. Three sanitizer targets (state, original-source harness,
production pixels) pass. The optional original-source comparison covers all eight
entry points, counts 1..30, forward pages, safe backward traversal, modifiers,
enabling, colors and full-list insert/delete. Both HPGCC 1.1/2.0 match 6,840 lines
(SHA256 `ff26b00eaaf70e25d0df2f9b42ed9e1d4bd9d87bd061e2177529cb1d97ba3632`).
Only the duplicate disabled-color symbol and external alloca declaration are
adapted to link on the host; original executable behavior is retained. The
initial external-alloca link failure is preserved. Backward underflow and sparse
packing repairs remain separate tests. The wrong four-byte truncation negative
is rejected. Logs: `/work/oct24-menu-{reference,negative}.log` and
`/work/oct24-menu-reference-tests.log`.

Installed SDK acceptance passes (74007 exit 0): C/C++ menu clients, six model
launchers, three HP39 Aplet variants, notebooks and 517 byte-identical outputs,
log `/work/oct24-menu-sdk.log`. Native menu acceptance remains open.

The native menu phase uses 56 physical GPIO edges and ten selection callbacks
per model across both buffering modes, checking first/last visible options,
forward/back paging including the repaired wrap, disabled-item suppression and
payload shift states. Recreated menus use a known font for independent complete
page/disabled-color/glyph checks at checkpoints 900/901/1000/1001. The retained
text, image, progress, keyboard and settled-return gates all pass on six Direct
models (32162 exit 0). A wrong disabled-color pixel is rejected. Stock process
86659 runs in `/work/oct24-menu-src`, artifact `/work/oct24-menu-native-arm`;
Stock completion and CI acceptance remain open.

## Checkbox adapter (independent following batch)

`wincheckbox.h` supplies six actual exported checkbox functions, correcting the
historical header's unrelated text-function declarations. Labels are borrowed;
selection setters normalize booleans without implicit repaint/repack. Plain W
toggles, arrows transfer focus, and a borrowed soft menu exposes a CHK action
while focused. Unbind before destroying the menu. Focused rebinding immediately
moves that action; invalid indices/types/null labels use the window error latch.

Each installation allocates its toggle event afresh so removed descriptors can
survive a window reset without reusing stale global event IDs. Initial gained
notifications precede installation; menu publication waits until handlers exist.
An explicit bound flag distinguishes a lost binding from the next control's new
binding during removal. Singleton removal also clears its action. The renderer
retains the historical selected/unselected pattern and uses checked preferred
sizes and saturated off-clip offsets.

Focused ASan/UBSan tests pass borrowed labels, multiline sizes, normalized state,
modifier suppression, first-install menu activation, two-control focus/removal,
focused rebinding/unbinding, reset/reinstall with event-number reuse, singleton
cleanup and invalid inputs. ARMv4T compilation and analysis pass. Logs use
`/work/oct24-checkbox-{build,tests}.log`. Work is isolated on
`m8-checkbox-controls` with `/work/oct24-checkbox-src`; original-source
comparison, production pixels, SDK and native acceptance remain open.

Checkbox follow-up tests pass production HPG pixels for selected/unselected and
focused/unfocused states, label glyphs, clipping and both buffer modes. The
original-source comparison compiles all six unchanged 1.1/2.0 checkbox functions
over the shared widget/event/soft-menu foundation, adding only the historical
ULONGLONG type alias to host libc shims. Both match 7,218 trace lines (SHA256
`c13bbed5c0d2925615957b2ad755cd5a9f21b5193980f625fbc82f8feaa4843e`).
Six multiline/empty label cases, preferred sizes, boolean setters, keyboard
modifiers, focus and established menu bindings are covered. Lifecycle repairs
remain separately tested, not claimed identical to original bugs. The wrong
checkmark-pattern negative is rejected. Three sanitizer targets pass; logs are
`/work/oct24-checkbox-{reference,negative}.log` and
`/work/oct24-checkbox-reference-tests.log`.

Installed SDK gate passes (60235 exit 0), including all six checkbox symbols in
C/C++, six-model launchers, three HP39 Aplet variants, notebooks and 517
byte-identical outputs (`/work/oct24-checkbox-sdk.log`). Native checkbox
acceptance remains open.

Native checkbox checks pass all six Direct models (25391 exit 0), with 32 GPIO
edges per model across both buffers: W toggle, arrows, CHK selection, removal
preserving successor bindings, focused rebinding and unbinding. Independent
whole-frame captures check selected/unselected patterns, focus and labels in
both buffering modes. A wrong focus pixel is rejected. Previous menu/image/text/
progress/key/settled-return gates still pass. Stock process 73812 runs separately
in `/work/oct24-checkbox-src` using `/work/oct24-checkbox-native-arm`; Stock
completion and CI acceptance remain open.

## Selection control (independent local batch)

`winchoose.h` provides all nine chooser functions. Options and labels are
borrowed, paired descriptors; removal retains historical numeric selection
while shifting both strings together. Allocation failure preserves state.
Negative or out-of-range indices represent no choice; appending can make a
past-end index valid. Setters do not imply packing or ordinary repaint.

Plain W cycles choices; a focused CHOOS menu action opens a modal list. Up/down
wrap, F5 cancels and F6 commits. The popup adapts to 64/80-line displays and
scrolls long lists. It overlays the installed application menu and consumes
keyboard events instead of removing/reinstalling widgets from lifecycle
callbacks. Focus loss, successful list mutations, setters, rebinding and removal
close it. Bound menus and strings must outlive their references. Each installation
allocates a fresh event number; first-focus publication waits until installation.

Three focused ASan/UBSan targets pass: paired state/allocation rollback,
production event/focus/lifecycle interaction, and production HPG pixels for
40-item lists on both display heights and buffering modes. ARM compile/analysis
pass. Logs: `/work/oct24-choose-{adapter,pixels}-*.log`; initial pixel expectation
failure is retained separately. Installed SDK 38518 exits 0: 517 reproducible outputs, C/C++, six launchers,
three Aplet variants and notebooks pass (`/work/oct24-choose-sdk.log`).

All nine unchanged original 1.1/2.0 functions compare over the same production
window foundation: 1,337 matching state/keyboard lines, SHA256
`f419ec0019d7557102368b019f38802113552eef0d63215cd0b26ab73cf86580`.
Host shims provide libc aliases and declarations, without executable patches.
Cases cover empty/duplicate options, label sizes, numeric/no-choice setters,
borrowed results, W modifiers, established menu binding and removal selection.
Original stale labels and first-focus/modal lifecycle defects are not required
behavior; repaired rendering/lifecycle have independent tests. A wrong returned
index is rejected by this comparison. Four focused sanitizer targets pass.

Six-model Direct acceptance passes (67716 exit 0): 104 GPIO edges/model exercise
confirm/cancel, empty lists, wrap, focus/removal/rebinding and 40-option scrolling.
Independent content/status pixels and footer edges pass in both buffer modes;
footer native-font glyphs are outside this checker. A wrong selected-row pixel
is rejected. Every saved return record passes. Stock 51380 uses the same fixed
artifact; full 150-test regression 29287 and analysis 29830 run. Logs use
`/work/oct24-choose-*`. Stock and CI acceptance remain open.
