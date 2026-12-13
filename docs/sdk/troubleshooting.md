# Fix a build or transfer problem

## I can't download the SDK

Sign in to GitHub and open a successful **CI / Core runtime** run on main.
Look under **Artifacts** for **verified-sdk**. Downloads expire after seven days.
You can also [install from source](installation.md#install-from-source).

## CMake can't find hpclang

Check for `$SDK/share/hpclang`. If you see another ZIP, extract the inner
`hpclang-sdk.zip`. If you opened a new shell, set `SDK` to the full path of
the folder containing `share` and run [Build Hello](getting-started.md#build-hello) again.

## The build uses the wrong Clang

Run `command -v clang`. It should point inside the Arm toolchain.
Put its `bin` first on `PATH` and configure in a fresh build directory.
CMake remembers compiler paths from the first configuration.

## I have a .hp file but no Aplet

For HP 39g+, 39gs and 40gs, [prepare the Aplet files](aplet.md).
Use the `prepared/data` folder for `HP39_APLET_ASSETS`, then rebuild.
Look in `hello_c-aplet/`. The `hello_c-launchers/` folder holds intermediate files for these models.

## The library menu is missing a command

On HP 48gII, 49g+ and 50g, check the [ARMToolbox installation](armtoolbox.md#install-armtoolbox-once)
for your model. Finish the Kermit session and warmstart after installing the library.
Use the Libraries menu in RPN mode.

## The app closes after two seconds

Hello exits on its own after two seconds. If you saw the greeting, it worked.
Try [Checklist](examples.md#build-a-checklist) for an app that waits for your input.

## The app needs more memory

Try a [single-model build](build-options.md#build-for-one-model) in a separate
directory. For a larger project, [check its memory report](memory.md) before changing the budget.
