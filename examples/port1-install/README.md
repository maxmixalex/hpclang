# Install a Port 1 library on HP49g+ or HP50g

This example installs library 1023, titled `X`, with one message and no
commands or configuration program. Choose one of the two installers. The
native example stores, registers and attaches the library in C. The smaller
UserRPL example hands the last two commands to the calculator. A separate
remover checks the file and uninstalls the example from C.

## Build and transfer

Use the installed SDK and Arm Toolchain for Embedded as described in the
getting-started guide. From a copy of this example directory, run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake \
  -DCMAKE_PREFIX_PATH=/path/to/sdk
cmake --build build
```

Use Stock 2.15 with ARMToolbox library 275 installed and `PrRUN` available.
Choose the file named after your model. In both examples, checking Port 2 for
conflicts can finish an interrupted Flash write.

## Install directly from C

Transfer `build/port1_native-launchers/hp49gplus.hp` or
`build/port1_native-launchers/hp50g.hp` in binary mode to an unused name
such as `XYZP1` in HOME. In RPN mode, run

```text
HOME 'XYZP1' RCL PrRUN
```

The example leaves a status string above your previous stack entries.

| Status | Meaning |
| --- | --- |
| `Installed` | Library 1023 is stored, registered and attached to HOME. |
| `Already attached` | This exact copy is already active. |
| `Check library 1023` | A copy conflicts or the catalog or port could not be verified. Inspect the existing library before proceeding. |
| `Port 1 unavailable` | The current launch lacks a required Port 1 operation. |
| `Not stored` | The application could not create the record. Check free space. |
| `Stored only` | The library was stored, but registration failed. |
| `Registered only` | The library is registered, but attachment failed. |

The three operations commit separately. Fix the problem and run the same
installer again. It resumes only if the Port 1 file matches byte for byte,
no other port holds that number and any registration points to this copy.
It never replaces another library. If there is too little memory to push
a status string, check the result below before retrying.

## Install through UserRPL

Transfer `build/port1_install-launchers/hp49gplus.hp` or
`build/port1_install-launchers/hp50g.hp` in binary mode to HOME under the
unused name `XYZP1`. If you choose another name, change the quoted name in
the program below. The application includes the library file.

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
stops preparation.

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

In the UserRPL example the two Stock commands can fail separately. If `STO` fails, execution stops
before `ATTACH`. If `ATTACH` fails after storage, check which copy is registered
before retrying attachment. The UserRPL example skips any existing library.

## Remove the example

Use the remover only for the copy of library 1023 that you installed. It
compares the whole file, including its message, and refuses a different
library with the same ID. An identical file from another source is
indistinguishable from the example.

Transfer the file for your model from `build/port1_remove-launchers` to
an unused HOME name such as `XYZRM`. In RPN mode run

```text
HOME 'XYZRM' RCL PrRUN
```

The remover detaches the matching copy from HOME, unregisters it and
removes the Port 1 record. It leaves the launcher files in HOME.

| Status | Meaning |
| --- | --- |
| `Removed` | The matching library was removed. |
| `Already removed` | Library 1023 was absent. |
| `Check library 1023` | The file, port or registration could not be matched. |
| `Port 1 unavailable` | A required operation is unavailable on this launch. |
| `Still attached` | Detachment failed. The library remains attached. |
| `Still registered` | Detachment completed, but the catalog entry remains. |
| `Still stored` | The inactive record remains in Port 1. |

If the library is still in use, finish the operation using it before retrying.
The remover checks the file again and resumes at the first unfinished step.
