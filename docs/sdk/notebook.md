# Run Notebook without library 275

Notebook is a small editor. Type a note, choose **Save**, leave the app
and reopen it. The normal SDK build stores notes in the Aplet on HP 39/40
and in HOME on HP 48/49/50. The HP 48gII standalone HOME version is read-only.

This page covers **experimental standalone downloads**.
For the regular version, follow the [Notebook README](https://github.com/maxmixalex/hpclang/tree/main/examples/notebook#install-on-the-calculator)
or open `share/hpclang/examples/notebook/README.md` in the SDK.

**Back up your calculator first.** On HP 49g+ and 50g with Stock 2.15,
the default download assumes an empty Port 1.
[Check the port](#check-port-1-before-transferring) before sending anything.

## Download your model

Sign in to GitHub and open a successful [CI / Core runtime run](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess).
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

## Check Port 1 before transferring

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

## Build from source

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
