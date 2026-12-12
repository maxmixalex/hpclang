# Window event and timer example

This C client uses `winevent.h`, `wintimer.h` and `winkeys.h` to animate a rectangle for
twenty timer callbacks, then returns to Stock. The interval is 50 milliseconds;
repaint event 7 draws through the existing HPG backend. It demonstrates the
event/timer/key adapter. Typed digits 0–9 change the rectangle's vertical
position; ON exits early. The character mapping uses the historical
`hpkeyb49.h` numeric namespace on every model, including HP39; it does not
reinterpret model-specific key legends. Default repaint draws the Alpha/Shift status segments; their printed icons
vary by model. `win.h` also provides persistent control adapters; this example
focuses on the event/timer/key foundation. The installed migration guide covers
control ownership and screen-height adaptation.

Build as an ordinary hpclang SDK example with `find_package(hpclang)` and the
ARMv4T toolchain. The target produces an HPC1 payload and all six launchers.
For HP39g+, HP39gs and HP40gs, add
`-DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data` when configuring.
Transfer `hpgcc_window-aplet/<model>/` from the build directory and open
**HP Window**. See the SDK guide for asset preparation.

The installed-SDK gate builds this source as C and C++23 after relocating the
package, packages all three HP39 Aplet variants, and compares release outputs
from two clean builds.

Try the example twice. Let it run for a second, then start it again and
press **2** to move the rectangle down six pixels. Press **ON** to exit
before the timer ends. Before returning, the example waits up to two seconds
for all keys to come up so that ON does not cancel the caller's next command.
The Stock test on HP49g+ and HP50g checks both paths, including the pixels
and the two values left on the caller's stack.

Historical void functions report errors through `hpclang_win_error()`. The
example checks it after the loop and explicitly releases HPG's display lease.
Callbacks and application data must outlive active dispatch snapshots. The
bounded adapter currently supports 58 application handlers plus six internal
idle/key/indicator handlers, 256 simultaneous snapshot entries and 32 timers. Exhaustion
latches `ENOSPC`; `hpclang_win_reset()` clears registrations only when inactive.
