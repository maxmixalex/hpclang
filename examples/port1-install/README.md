# Install a Port 1 library on HP49g+ or HP50g

This example installs library 1023, titled `X`, with one message and no
commands or configuration program. A C application prepares the library.
After `PrRUN` returns, the calculator's UserRPL program stores, registers and
attaches it. Registration and attachment happen **after C exits**. The return
value of `main` only describes preparation.

## Build and transfer

Use the installed SDK and Arm Toolchain for Embedded as described in the
getting-started guide. From a copy of this example directory, run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake \
  -DCMAKE_PREFIX_PATH=/path/to/sdk
cmake --build build
```

Use a calculator with ARMToolbox library 275 installed and `PrRUN` available.
Transfer `build/port1_install-launchers/hp49gplus.hp` or
`build/port1_install-launchers/hp50g.hp` in binary mode to HOME under the
unused name `XYZP1`. If you choose another name, change the quoted name in
the program below. The application includes the library file.

## Run from HOME

In RPN mode, select HOME. Enter this UserRPL program and press EVAL.

```text
« "HPCP1" 0.
  IF 'XYZP1' RCL PrRUN
  THEN 1 STO 1023. ATTACH
  ELSE DROP
  END
»
```

The program puts a marker and a real zero above the caller's stack. C checks
both values and looks for 1023 in the catalog, HOME and all three ports. A
stored copy can exist without a catalog entry. Any conflict or lookup error
stops preparation. Reading Port 2 can trigger recovery of an earlier interrupted
Flash write.

C validates the embedded transfer file, replaces the marker with the library,
then sets the flag to real one. UserRPL consumes the flag. With a zero it drops
the remaining temporary value and skips both commands. With a one, `1 STO`
installs and registers the library in Port 1, then `1023. ATTACH` attaches it
to HOME. Successful installation and a skipped retry both preserve earlier
stack values.

Stock can also register other libraries already stored in Port 1 during
`1 STO`. In the HP49g+ and HP50g tests the catalog gained those entries,
while HOME gained only library 1023.

## Check the result

On a calculator that had no previous library 1023, run the following command
to read the first message. It leaves `hpclang library message` on the stack.

```text
IFERR #3FF01h DOERR THEN ERRM END
```

Message lookup checks registration. To exercise attachment separately, run
`1023. DETACH` and then `1023. ATTACH` for the copy you installed. Detaching
leaves the library in Port 1.

The two Stock commands can fail separately. If `STO` fails, execution stops
before `ATTACH`. If `ATTACH` fails after storage, check which copy is registered
before retrying attachment. Running the installer again skips an existing
library and leaves it in place.
