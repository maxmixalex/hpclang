# 第一个计算器程序

先在电脑上编译，最后再连接计算器。运行成功后，屏幕左上角会显示 **Hello C**，约两秒后自动返回原系统。

## 准备工具

在 Linux 或 Windows 的 WSL 中准备好 CMake 3.20 或更新版本、Make 或 Ninja、Python 3。
解压 [Arm 嵌入式工具链 22.1.0](https://github.com/arm/arm-toolchain/releases/tag/release-22.1.0-ATfE)，找到里面有 `bin/clang` 的目录。

登录 GitHub，打开[主线最近一次成功的构建](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess)，在 **Artifacts** 下下载 **verified-sdk**。
解压外层压缩包，把里面的 `hpclang-sdk.zip` 放进一个空目录。
下载过期时，可以[从源码安装](installation.md#install-from-source)。

## 编译程序

在这个空目录打开 Bash。把第一行的 `/path/to/atfe` 换成刚才找到的工具链目录。

```sh
export ATFE="/path/to/atfe"
export PATH="$ATFE/bin:$PATH"
SDK="$PWD/sdk"
cmake -E make_directory "$SDK"
cmake -E chdir "$SDK" cmake -E tar xf "$PWD/hpclang-sdk.zip"
cmake -E copy_directory "$SDK/share/hpclang/examples/hello" hello
cmake -S hello -B build/hello -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake" \
  -DCMAKE_PREFIX_PATH="$SDK"
cmake --build build/hello
```

编译后保持终端开启，选择自己的机型。传输前先备份计算器上的重要数据。
`.hpc`、`.bin` 和 `.elf` 都留在电脑上。

- [HP 39g+、39gs、40gs](#hp-39g39gs40gs) 需要再打包一次，传输整个 Aplet 文件夹。
- [HP 48gII、49g+、50g](#hp-48gii49g50g) 直接选对应的 `.hp` 文件。

## HP 39g+、39gs、40gs

这三款需要一整套 Aplet 文件。如果已经有包含 `HPGCC000.000` 的目录，可以直接传输。

第一次打包时，下载[带 39G 支持的 HPGCC 1.1](https://sourceforge.net/projects/hpgcc/files/hpgcc/HPGCC-1.1%20with%2039G%20support%20for%20Windows/)，把安装包放在 `hello` 文件夹旁边。
安装 `innoextract` 后，运行下面两行提取资源。以后可以复用 `prepared/data`。

```sh
innoextract -s -d hpgcc39 HPGCC-1.1-p1_with_39G_support_WinSetup.exe
python3 "$SDK/share/hpclang/tools/prepare-hp39-aplet.py" hpgcc39 prepared
```

让 CMake 把资源和程序一起打包。

```sh
cmake -S hello -B build/hello -DHP39_APLET_ASSETS="$PWD/prepared/data"
cmake --build build/hello
```

打开 `build/hello/hello_c-aplet/`，按机型选 `hp39gplus`、`hp39gs` 或 `hp40gs`。

1. 用 Conn3x 或 HPGComm 通过 USB 打开对应目录。保留两个 `HP39DIR` 目录文件，`footprint.json` 留在电脑上。
2. 如果还没有 275 号库，先安装一次 `LIB275L.000`。
3. 把 `HPGCC000.000` 作为 Aplet 导入，`HPCRESET.000` 作为配套程序导入。
4. 到计算器的 Aplet 列表里打开 **Hello C**，选择 **Start**。**Reset 会清除该 Aplet 保存的数据**。

## HP 48gII、49g+、50g

打开 `build/hello/hello_c-launchers/`，只取对应的一个文件。

| 型号 | 程序文件 |
| --- | --- |
| HP 48gII | `hp48gii.hp` |
| HP 49g+ | `hp49gplus.hp` |
| HP 50g | `hp50g.hp` |

如果库菜单里已有 **ARMTo → PrRUN**，只需发送程序。首次安装还要准备一个库文件。

- HP 48gII 用 [HPGCC 1.1](https://sourceforge.net/projects/hpgcc/files/hpgcc/HPGCC-1.1%20with%2039G%20support%20for%20Windows/) 里的 `ARMToolbox/L275_48.LIB`，发送时取名 `L275`。
- HP 49g+ 和 50g 用 [MLREG 压缩包](https://www.hpcalc.org/hp49/math/statistic/mlreg.zip)里的 `SETUP.BIN`，发送时取名 `SETUP`。

1. 在计算器的 **I/O → Transfer** 选择 USB 和 Kermit，打开 **I/O → Start Server**。
2. 在电脑上用 Kermit 以二进制模式发送到 HOME。程序取名 `HPCLANG`，首次安装时同时发送库文件。遇到同名文件先备份。
3. 结束传输，切到 RPN 模式。

**首次安装库**时，按自己的机型操作。

- 48gII 将 `L275` 调到栈上，输入 `0`，依次按 **ENTER**、**STO**。
- 49g+ 和 50g 输入 `2.`（包含小数点），按 **ENTER**，再运行 `SETUP`。

安装库后按住 **ON** 再按 **F3** 热启动。

**运行程序**时，从 HOME 调出 `HPCLANG` 到栈上，依次按 **右 Shift** 和 **2** 打开库菜单，选择 **ARMTo → PrRUN**。

## 改成自己的问候语

把 `hello/main.c` 里的 `"Hello C"` 换成 `"Hello HP"`，运行 `cmake --build build/hello`。
重新传输对应程序，就能看到新的文字。想试试键盘交互，可以接着做[清单示例](examples.md#build-a-checklist)。
