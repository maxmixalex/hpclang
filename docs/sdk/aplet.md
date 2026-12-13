# HP 39g+, HP 39gs and HP 40gs

To run an Aplet, transfer the **whole folder for your model**. If it already contains `HPGCC000.000`,
[skip to transfer](#transfer-and-start-the-hp39-aplet). The `.hp` file from a regular build still needs packaging.

## Prepare the Aplet files once

Continue in the [Hello build folder](getting-started.md#build-hello) with `SDK` still set.
Download [HPGCC 1.1 with 39G support](https://sourceforge.net/projects/hpgcc/files/hpgcc/HPGCC-1.1%20with%2039G%20support%20for%20Windows/) separately.
Put the installer beside the `hello` folder. On Linux or WSL, install `innoextract`
and run these commands to read its files without running the installer.

```sh
innoextract -s -d hpgcc39 HPGCC-1.1-p1_with_39G_support_WinSetup.exe
python3 "$SDK/share/hpclang/tools/prepare-hp39-aplet.py" hpgcc39 prepared
```

Already extracted the kit? Use its folder in place of `hpgcc39` in the second
command. Reuse `prepared/data` for future projects.

## Build the Aplet

```sh
cmake -S hello -B build/hello -DHP39_APLET_ASSETS="$PWD/prepared/data"
cmake --build build/hello
```

Open `build/hello/hello_c-aplet/` for C or `build/hello/hello_cpp-aplet/` for C++.

| Calculator | Folder to open |
| --- | --- |
| HP 39g+ | `hp39gplus/` |
| HP 39gs | `hp39gs/` |
| HP 40gs | `hp40gs/` |

## Transfer and start the HP39 Aplet

1. Back up existing data. Connect by USB and open your model's folder in a Connectivity Kit client such as Conn3x or HPGComm.
2. Keep `HP39DIR.CUR` and `HP39DIR.000` with the transfer files. Leave `footprint.json` on the computer.
3. If library 275 is missing, install `LIB275L.000` once.
4. Import `HPGCC000.000` as an Aplet and `HPCRESET.000` as its companion program.
5. Open **Hello C** in the Aplet library and choose **Start**. The greeting appears for about two seconds.

**Reset clears the selected Aplet's saved data.** Use **Start** to run it.
An Aplet built for one model only works on that model.

[Missing files?](troubleshooting.md) · [Package your own Aplet](build-options.md#name-an-aplet) · [Try Checklist](examples.md#build-a-checklist)
