# Get the SDK

The SDK contains the headers, runtime sources, fonts, packaging tools and
examples. You also need the [build tools](getting-started.md#get-the-tools).
The support files for your calculator come from [separate downloads](getting-started.md#run-it).

## Download a build

Sign in to GitHub. Open the newest successful [CI / Core runtime build on main](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess)
and download **verified-sdk** under **Artifacts**. Extract the outer archive.
Use the inner `hpclang-sdk.zip` with [Build Hello](getting-started.md#build-hello).

GitHub keeps the download for seven days. If it has expired,
[install from source](#install-from-source).

### Download with GitHub CLI

Replace `RUN_ID` with the number at the end of the run's URL.
The command writes `release/hpclang-sdk.zip`.

```sh
gh run download RUN_ID --repo maxmixalex/hpclang --name verified-sdk --dir release
```

### Verify and unpack

Before unpacking, compare `cmake -E sha256sum release/hpclang-sdk.zip` with
**Verified SDK** in the build summary. Older builds print the digest in the
**Verify installed SDK with external applications** step.

To choose your own location, create an empty folder. Using CMake to unpack
the ZIP keeps the executable permissions on Unix.

```sh
cmake -E make_directory /path/to/unpacked-sdk
cmake -E chdir /path/to/unpacked-sdk cmake -E tar xf /absolute/path/to/release/hpclang-sdk.zip
```

Set `SDK` to that folder. It contains `share/hpclang` and a manifest
with each file's size, SHA-256 and permissions. You can move the entire folder.

## Install from source

Install Git and Git LFS. From the folder where you want to build Hello, run

```sh
git clone https://github.com/maxmixalex/hpclang.git
git -C hpclang lfs pull
SDK="$PWD/sdk"
cmake -S hpclang -B build/sdk-install
cmake --install build/sdk-install --prefix "$SDK"
```

Continue with [Build Hello](getting-started.md#build-hello). Set `ATFE` and `PATH`,
then jump to the `cmake -E copy_directory` line.

Installation needs no compiler. Application builds compile the runtime with
the selected toolchain. Keep `runtime/fonts/fonts.zip` with the SDK.
Installation checks for unresolved Git LFS pointers. See `docs/licensing.md`
in the package for the font terms.

## Package a local SDK

From a source checkout, run
`python3 tools/package-sdk.py --prefix /path/to/sdk --output release/hpclang-sdk.zip`.
Use an ordinary CMake installation with no symbolic links. The packer prints
the ZIP digest, fixes timestamps and stores files without recompressing them.
The bundled font archive stays compressed.

### SDK validation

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

The [release checks](https://maxmixalex.github.io/hpclang/development/validation/#installed-sdk-release-reproducibility)
cover relocation, application builds and Aplet contents. Launch and return
on the calculator are checked separately.
