# hpclang

[English](README.md) · [SDK 指南](docs/sdk/getting-started.md) · [示例目录](examples/README.md) · [参与开发](DEVELOPMENT.zh-CN.md)

用 C 或 C++ 为六款基于 ARM 的 HP 图形计算器写应用。hpclang 使用 LLVM 和 CMake，
默认生成一份通用应用镜像和各机型的启动器。内存紧张时，可以只针对一款机型构建。

- 显示文字和图形，播放提示音，读取按键，使用定时器。
- 用[声明式 C 界面](docs/sdk/declarative-ui.md)组织控件，处理焦点、滚动、输入和自定义绘图。
- 用 [C++ 封装](docs/sdk/getting-started.md#own-calculator-objects-in-c)管理资源，或[迁移已有的 HPGCC 程序](docs/sdk/migration.md)。
- 根据[当前设备支持的服务](docs/sdk/getting-started.md#choose-services-at-runtime)保存笔记和计算器对象。

## 编译第一个应用

在 [main 分支成功的 Core 构建](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess)中下载 **verified-sdk**。
解开浏览器下载的外层压缩包，取出 `hpclang-sdk.zip`。
[安装指南](docs/sdk/getting-started.md#distribute-or-unpack-the-sdk)介绍了如何核对校验值和从源码安装 SDK。

准备 CMake 3.20 或更新版本、Make 或 Ninja、Python 3（已验证 3.12）和 Arm Toolchain for Embedded
（ATfE，已验证 22.1.0）。把 ZIP 放在一个空目录里，进入该目录，使用 Bash 等兼容 POSIX
的终端执行下面的命令。将第一行改成你解压工具链的位置。

```sh
export ATFE=/path/to/atfe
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

两个程序都会显示约两秒钟的问候语，然后返回计算器原厂系统。
你可以在本地 `hello` 目录的 [main.c](examples/hello/main.c) 或 [main.cpp](examples/hello/main.cpp)
里[换一句问候语](examples/hello/README.md#change-the-greeting)，再执行最后一条命令。

## 在计算器上运行

| 机型 | 需要传输的文件 |
| --- | --- |
| HP 39g+、39gs、40gs | [准备 Aplet 资源](docs/sdk/getting-started.md#package-an-hp39-aplet)，在 CMake 配置命令中加入 `-DHP39_APLET_ASSETS=/path/to/data`，重新构建。传输对应机型的 Aplet 文件夹，`footprint.json` 留在电脑上。 |
| HP 48gII、49g+、50g | [配置 ARMToolbox](docs/sdk/getting-started.md#transfer-and-launch-on-hp48gii-hp49g-or-hp50g)，从 `build/hello/hello_c-launchers/` 或 `build/hello/hello_cpp-launchers/` 选择对应机型的 `.hp` 文件。 |

`.hpc` 是供启动器打包的应用镜像。常规应用运行在原厂系统上，所需的 Aplet 资源或 ARMToolbox 库需要另外准备。

## 接下来可以试什么

| 示例 | 操作 |
| --- | --- |
| [提示音](examples/tone/README.md) | 改变音调和持续时间。 |
| [清单](examples/checklist/README.md) | 按 Enter 勾选一行，再按 **2** 反转列表，观察焦点如何跟随这一项。 |
| [设备管理器](examples/declarative-ui/README.md) | 重试模拟扫描，切换波形。 |
| [C++ 计数器](examples/declarative-ui-cpp/README.md) | 用按键增加计数、清零和退出。 |
| [笔记本](examples/notebook/README.md) | 编辑、保存笔记。首次使用前请阅读相应机型的安装与备份说明。 |

笔记本还提供实验性的[独立安装包](examples/notebook/README.md#install-on-the-calculator)。
运行原厂 2.15 系统的 HP 49g+ 和 50g，默认安装包假定 Port 1 为空，传输前请先检查已有内容。
[Port 2 自动恢复](docs/sdk/getting-started.md#experimental-automatic-space-recovery)需要主动启用并配套安装对应的库。
实机闪存的写入时序和耐久性仍待验证。

## 项目与许可

六款机型都在模拟器里通过了启动和返回测试，包括通过 USB 向原厂系统传输程序。
HP 39gs 还在实机上验证了运行与返回。详见[文档网站](https://maxmixalex.github.io/hpclang/)、
[验收记录](docs/development/validation.md)和[路线图](docs/development/roadmap.md)。
[开发指南](DEVELOPMENT.zh-CN.md)介绍了仓库目录、Python 开发命令和持续集成。

hpclang 采用 [MIT 许可证](LICENSE)。字体、历史工具和第三方组件有各自的[许可与来源说明](docs/development/licensing.md)。
