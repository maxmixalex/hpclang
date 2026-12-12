# Declarative UI from C++

This small counter uses the installed SDK's C++ declaration/scope guards and
the same C layout, input and surface renderer as the larger C device-manager
example. Up and Down move the outline to the selected button. Enter activates
Add one, Reset or Quit. ON also exits. Before returning to the calculator, the
program waits up to two seconds for you to release the keys so that Stock
can resume the caller without acting on the same key. The counter uses
unsigned arithmetic and wraps at the type's maximum.

Configure with the installed SDK's toolchain and `hpclang_DIR`, as described
in the SDK getting-started guide. The default build includes the counter
and launchers. For HP39g+, HP39gs and HP40gs, add
`-DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data` when configuring.
Transfer `declarative_ui_cpp-aplet/<model>/` from the build directory and
open **HP Counter**. The program uses an explicit ASCII font and builds
without exceptions or RTTI.

`counter` is an ordinary reusable component function. Early returns close its
scope; a failed view aborts the candidate without replacing the accepted tree.
The example keeps C context and display-session teardown explicit. Its
`owned_ui_surface` adopts the C renderer and releases it on ordinary scope exit;
`get()` only borrows it for the C drawing calls. The lexical guards borrow the
UI context and do not own it. Fonts must outlive the renderer. Do not replace
or destroy its owner from a rendering callback, and use normal return rather
than `exit()` when relying on automatic C++ cleanup.

The maintained `ui_cpp_lifecycle` host test runs this entry point and view with
the real UI core and renderer. Across all six model configurations it checks
each allocation failure, display/keyboard errors, timeout retry, ON exit and
Add/Reset/Quit, then verifies cleanup and restart. Its display and keyboard
drivers and font are host fixtures; this is separate from native device testing.
