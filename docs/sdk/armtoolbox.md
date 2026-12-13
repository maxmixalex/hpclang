# HP 48gII, HP 49g+ and HP 50g

Send the **one `.hp` file for your model** and launch it with **PrRUN**. To run [Hello](getting-started.md),
open `build/hello/hello_c-launchers/` or `build/hello/hello_cpp-launchers/`.

| Calculator | File | First use only |
| --- | --- | --- |
| HP 48gII | `hp48gii.hp` | ARMToolbox48 |
| HP 49g+ | `hp49gplus.hp` | ARMToolbox |
| HP 50g | `hp50g.hp` | ARMToolbox |

## Send the files

1. Back up your data. If **ARMTo → PrRUN** is already available, send just the app.
   Otherwise get the support file for your model [below](#install-armtoolbox-once) and send it in the same session.
2. Connect by USB. On the calculator, select **I/O → Transfer**, **USB** and **Kermit**, then **I/O → Start Server**.
3. In your computer's Kermit client, send the files in **binary** mode to HOME.
   Use `HPCLANG` for the app and the name below for the support file. Choose unused names to avoid overwriting data.
4. Finish the transfer session before using the calculator keys. Switch to RPN mode.

## Install ARMToolbox once

Skip this step if **PrRUN** is already available. The support files come from separate downloads.

### HP 48gII

Use `ARMToolbox/L275_48.LIB` from the extracted
[HPGCC 1.1 kit with 39G support](https://sourceforge.net/projects/hpgcc/files/hpgcc/HPGCC-1.1%20with%2039G%20support%20for%20Windows/). Send it as `L275`.
Recall `L275` onto the stack, enter `0`, press **ENTER** and **STO** to install in Port 0.

### HP 49g+ and HP 50g

Use only `SETUP.BIN` from the
[MLREG archive](https://www.hpcalc.org/hp49/math/statistic/mlreg.zip). Send it as `SETUP`.
Enter `2.` (including the decimal point), press **ENTER** to select Port 2, then run `SETUP`.

## PrRUN on the calculator

If you just installed either library, hold **ON** and press **F3** to restart the calculator (warmstart).

Recall `HPCLANG` from HOME onto the stack. Open the Libraries menu (**Right Shift**, **2**) and
choose **ARMTo → PrRUN**. Hello displays a greeting for about two seconds
and returns to the calculator.

[Having trouble?](troubleshooting.md) · [Try another app](examples.md)
