# 参与 hpclang 开发

[English](DEVELOPMENT.md) · [编写应用](README.zh-CN.md) · [测试指南](tests/README.md) · [路线图](docs/development/roadmap.md)

这里介绍如何修改 SDK、运行库和仓库工具。只想给计算器写应用时，可以直接看 [SDK 使用指南](docs/sdk/getting-started.md)。

## 准备开发环境

CI 使用 Linux x86-64。请准备 Git LFS、Python 3.12、Poetry 2.5.3、CMake 3.20
或更新版本、Make 或 Ninja、主机 C/C++ 编译器、Bash 和 ShellCheck。
在 Windows 上开发时，建议在 Linux 开发环境里运行这些命令，便于复用测试脚本和编译器路径。

进入仓库根目录，拉取大文件并安装开发依赖。

```sh
git lfs install
git lfs pull
poetry env use python3.12
poetry install --no-root
poetry run poe --help
```

Poetry 按照 [poetry.lock](poetry.lock) 在虚拟环境中安装依赖。字体包和部分测试数据使用
Git LFS。只有指针文件时无法打包 SDK。修改 [pyproject.toml](pyproject.toml) 的依赖后，
用 `poetry check --lock` 核对锁文件。

交叉编译和原生代码分析需要 Arm Toolchain for Embedded 22.1.0。
[CI 配置](.github/actions/setup-atfe/action.yml)记录了压缩包名称和下载位置。
把 `ATFE` 指向解压目录，`PATH` 里的默认编译器留给主机测试用。项目脚本会为 ARM 构建单独选择工具链。

```sh
export ATFE=/path/to/atfe
poetry run poe check
```

## 常用命令

[tools/project.py](tools/project.py) 统一实现这些任务。`poetry run poe cpp-test`
和 `poetry run python tools/project.py cpp-test` 调用同一份代码。
使用 `poetry run poe 任务名 --help` 查看参数。

| 接在 `poetry run poe` 后面的命令 | 用途 |
| --- | --- |
| `clean` | 列出可重建的检查目录和大小。[清理说明](#清理检查产物)列出了具体范围。 |
| `format`、`format-check` | 改写或检查 C、C++ 和 Python 格式。可以追加文件或目录限制范围。 |
| `lint-check` | 运行 Ruff 和 ShellCheck。 |
| `type-check` | 用严格模式的 mypy 检查整个项目的 Python 源码。 |
| `static-check` | 检查 Python 代码风格、格式、类型和 Shell 脚本。 |
| `python-test`、`python-check` | 单独跑 Python 测试，或连同静态检查一起跑。部分测试会编译主机程序。 |
| `cpp-configure`、`cpp-build`、`cpp-test` | 在 `build/unit` 配置、构建或运行主机测试。CTest 也会发现并执行 Python 测试。 |
| `cpp-format`、`cpp-format-check` | 只格式化或检查 C 和 C++。 |
| `cpp-tidy`、`analyze` | 读取主机和 ARM 的实际编译参数，分别运行 clang-tidy 和 ATfE 静态分析器。 |
| `cpp-check` | 检查 C/C++ 格式、运行两种分析和主机测试。 |
| `docs` | 检查 Markdown，严格构建网站，再核对 `site/` 里的链接和标题锚点。 |
| `check` | 运行 `static-check`、`cpp-check` 和 `docs`。模拟器和打包测试另有输入要求。 |
| `sdk` | 默认安装源码 SDK 到 `build/installed`，可用 `--prefix 路径` 指定位置。 |
| `package` | 两次构建并比对结果，验证外部应用后生成 `dist/hpclang-sdk.zip`。 |
| `e2e runtime` | 为模拟器交叉编译运行库测试程序。 |
| `e2e-direct runtime --family hp39` | 用 x50ng 执行上一步编译的程序。用 `--model hp39gs` 只测一款机型，用 `--dist /path/to/dist` 指定共用的模拟器目录。 |
| `e2e-matrix runtime`、`e2e-matrix objects` | 查看 CI 任务清单。用 `--build` 编译应用，用 `--stock-assets` 准备原厂系统的传输文件。 |
| `recovery-build` | 编译 Core 工作流使用的四种独立 Port 2 恢复测试程序。 |
| `fonts check` | 在临时目录重新生成字库，核对仓库里的文件并逐个检查字形，详见[字体指南](runtime/fonts/README.md)。 |

小范围修改可以先跑相应的任务。

```sh
poetry run poe format examples/hello tools/project.py
poetry run poe cpp-test --jobs 4
poetry run poe python-check
poetry run poe docs
```

只想为一款机型编译模拟测试程序时，可以运行 `poetry run poe e2e notebook --family hp39 --model hp39gs`。
为每个构建指定单独的输出目录。运行测试所需的固件和模拟器见[测试指南](tests/README.md)。

格式规则在 [.clang-format](.clang-format) 和 `pyproject.toml` 中。Ruff 会排版 Python 源码和 Markdown 里的 Python 示例。
在仓库根目录也可以直接运行 `poetry run ruff check .` 和 `poetry run mypy .`。
检查覆盖 Git 已跟踪的源码和未被忽略的新源码。第三方代码和自动生成的字体文件单独维护。
追溯修改记录时，可用 `git blame --ignore-revs-file .git-blame-ignore-revs 路径` 跳过统一排版的提交。

`poetry run poe docs` 在临时目录中重新生成网站，检查页面和链接通过后再替换 `site/`。
请用这条命令重新构建文档。在仓库根目录直接运行 `zensical build --clean` 会清空共享的
`.cache/` 目录，其中包括下载的 Aplet 资源。

## 清理检查产物

在仓库根目录运行 `poetry run poe clean` 查看各目录的文件大小和总用量。等构建和检查结束后，
确认清单，再用 `poetry run poe clean --apply` 删除列出的**整个目录**。请把个人文件放在这些目录之外。

清理范围包括 `build/unit`、`build/analysis-arm`、`build/sdk`、`site`、Ruff 与 mypy 的缓存，
以及源码旁只含 Python 字节码的 `__pycache__`。命令会跳过无法识别的目录，也会保留含 Git 跟踪文件或符号链接的目录。
默认安装目录 `build/installed`、`dist`、虚拟环境、下载资源、模拟器和测试存档都会保留。

## 文件放在哪里

| 目录 | 内容 |
| --- | --- |
| [include](include/) | 对外的 C/C++ 头文件和 HPGCC 源码适配接口 |
| [runtime](runtime/) | 通用运行库、libc 集成和字库 |
| [platform](platform/) | 计算器引导、平台后端和启动器 |
| [cmake](cmake/) | SDK 安装、ARM 工具链、机型配置和应用构建函数 |
| [examples](examples/README.md) | 随 SDK 安装的示例应用 |
| [tests](tests/README.md) | 主机、兼容性、安装后使用和计算器端测试 |
| [tools](tools/README.md) | 项目命令、打包器、CI 支持和字体维护工具 |
| [docs](docs/index.md) | 应用指南、实现参考和里程碑记录 |
| [third_party](third_party/) | 单独维护来源和更新流程的第三方源码 |

## 提交前

在能覆盖这次修改的层级添加回归测试。运行 `check`，再按[验收指南](docs/development/validation.md)
补充模拟器、硬件或发布测试。修改 SDK 随包交付的头文件、工具、示例或指南后，请运行
`poetry run poe package`。完整验证 HP39 系列打包时，还要传入
`--aplet-tool 路径 --aplet-assets 目录`，详见 [Aplet 资源准备](docs/sdk/getting-started.md#package-an-hp39-aplet)。

固件、私人 ROM 备份、临时状态和构建产物留在本地。请在拉取请求中注明测试版本和相关结果。
范围或验收结论改变时，更新[路线图](docs/development/roadmap.md)。
历史代码和第三方资源的使用要求见[许可说明](docs/development/licensing.md)。
