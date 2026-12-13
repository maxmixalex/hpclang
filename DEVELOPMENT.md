# Developing hpclang

[简体中文](DEVELOPMENT.zh-CN.md) · [Build an app](README.md) · [Test guide](tests/README.md) · [Roadmap](docs/development/roadmap.md)

This guide is for changes to the SDK, runtime and development tools. To write
an application with an installed SDK, use the [application guide](docs/sdk/getting-started.md).

## Set up a checkout

The CI environment is Linux x86-64. Use a Linux shell with Git LFS, Python 3.12,
Poetry 2.5.3, CMake 3.20 or newer, Make or Ninja, a host C/C++ compiler, Bash
and ShellCheck. On Windows a Linux development environment keeps the POSIX
test harness and compiler paths consistent.

```sh
git lfs install
git lfs pull
poetry env use python3.12
poetry install --no-root
poetry run poe --help
```

Run these commands from the repository root. Poetry installs the exact versions
in [poetry.lock](poetry.lock) into a virtual environment. The font archive and
some fixtures use Git LFS. An unresolved pointer cannot be packaged as a font.
Use `poetry check --lock` to verify dependency metadata after editing
[pyproject.toml](pyproject.toml).

For ARM builds and native analysis, extract Arm Toolchain for Embedded 22.1.0
and set `ATFE` to its root. The [CI setup](.github/actions/setup-atfe/action.yml)
records the archive name and location. Leave the host compiler on `PATH`.
The project driver selects the cross compiler for ARM builds.

```sh
export ATFE=/path/to/atfe
poetry run poe check
```

## Choose a task

[tools/project.py](tools/project.py) implements the tasks. `poetry run poe cpp-test`
and `poetry run python tools/project.py cpp-test` invoke the same code.
Use `poetry run poe TASK --help` for the options.

| Run after `poetry run poe` | What happens |
| --- | --- |
| `clean` | Preview reproducible outputs and their sizes. See [cleaning up](#cleaning-up). |
| `format` or `format-check` | Rewrite or check maintained C, C++ and Python sources. Pass files or directories to limit the scope. |
| `lint-check` | Run Ruff and ShellCheck. |
| `type-check` | Run strict mypy across all maintained Python files. |
| `static-check` | Check Python style, formatting, types and shell scripts. |
| `python-test` or `python-check` | Run Python tests alone or with static checks. Some fixtures build host probes. |
| `cpp-configure`, `cpp-build`, `cpp-test` | Configure, build or test the host suite under `build/unit`. CTest includes Python discovery. |
| `cpp-format` or `cpp-format-check` | Format or check C and C++ only. |
| `cpp-tidy` or `analyze` | Run clang-tidy or the ATfE static analyzer with host and ARM compilation databases. |
| `cpp-check` | Check native formatting, run both analyzers and execute host tests. |
| `docs` | Check Markdown, build the site in strict mode, then verify the rendered links in `site/`. |
| `check` | Run `static-check`, `cpp-check` and `docs`. Emulator and package tests have separate inputs. |
| `sdk` | Install the source SDK under `build/installed`. Override with `--prefix PATH`. |
| `package` | Build twice, compare the results and verify external clients before writing `dist/hpclang-sdk.zip`. |
| `e2e runtime` | Cross-compile the runtime test application for the emulator. |
| `e2e-direct runtime --family hp39` | Run the built Direct suite with x50ng. Use `--model hp39gs` to select one device or `--dist /path/to/dist` for a shared emulator. |
| `e2e-matrix runtime` or `e2e-matrix objects` | Preview CI jobs. Use `--build` to compile them or `--stock-assets` to prepare their Stock transfers. |
| `recovery-build` | Build the four independent Port 2 recovery fixtures used by Core CI. |
| `fonts check` | Regenerate in a temporary directory, compare files and audit every glyph. See the [font guide](runtime/fonts/README.md). |

A focused edit can use shorter checks before the complete run.

```sh
poetry run poe format examples/hello tools/project.py
poetry run poe cpp-test --jobs 4
poetry run poe python-check
poetry run poe docs
```

For a single simulator payload, use `poetry run poe e2e notebook --family hp39 --model hp39gs`.
Each build owns its output directory. The [test guide](tests/README.md) explains
the additional firmware and emulator requirements for execution.

The formatter reads [.clang-format](.clang-format) and the Ruff settings in
`pyproject.toml`. Ruff formats Python files and Python snippets in Markdown.
For quick Python checks from the project root, use `poetry run ruff check .`
and `poetry run mypy .`. Tracked and new non-ignored source files are included. Vendor
files and generated font assets are maintained separately. For history across
a mechanical style change, use `git blame --ignore-revs-file .git-blame-ignore-revs PATH`.

`poetry run poe docs` builds the website in a temporary directory and replaces
`site/` only after the rendered links pass. Use this task for clean builds.
Running `zensical build --clean` at the repository root clears the shared
`.cache/` directory, including downloaded Aplet resources.

## Cleaning up

Run `poetry run poe clean` from the checkout to see the directories and their
file sizes. Once builds and tests have stopped, review the list and run
`poetry run poe clean --apply` to delete those **entire directories**. Store
personal files outside them.

The command recognizes `build/unit`, `build/analysis-arm`, `build/sdk`, `site`,
Ruff and mypy caches, and bytecode-only `__pycache__` folders beside Python
sources. It skips unrecognized output directories and those containing tracked
files or links. It keeps `build/installed`, `dist`, virtual environments,
downloads, emulator state and test payloads.

## Where changes belong

| Directory | Responsibility |
| --- | --- |
| [include](include/) | Public hpclang C/C++ headers and HPGCC source adapters |
| [runtime](runtime/) | Shared services, libc integration and font assets |
| [platform](platform/) | Calculator bootstrap, platform backends and launcher code |
| [cmake](cmake/) | SDK installation, ARM toolchain, profiles and application functions |
| [examples](examples/README.md) | Applications shipped with the installed SDK |
| [tests](tests/README.md) | Host, compatibility, installed-client and calculator tests |
| [tools](tools/README.md) | Project commands, packers, CI support and font maintenance |
| [docs](docs/index.md) | Application guides, implementation references and milestone history |
| [third_party](third_party/) | Imported code with its own provenance and update process |

## Before submitting

Add a regression test in the layer that exercises the behavior. Run `check`,
then use the [validation guide](docs/development/validation.md) to select
additional hardware, emulator or release checks. A change to installed headers,
tools, examples or guides warrants `poetry run poe package`. For complete HP39
packaging pass `--aplet-tool PATH --aplet-assets DIR` with the [prepared resources](docs/sdk/getting-started.md#package-an-hp39-aplet).

Keep firmware, private calculator dumps, temporary states and build outputs
out of commits. Record the tested revision and relevant results in the pull
request. Update the [roadmap](docs/development/roadmap.md) when scope or
accepted coverage changes. See [licensing](docs/development/licensing.md) for
the rules on historical sources and third-party assets.
