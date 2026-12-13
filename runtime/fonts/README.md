# Bitmap fonts

An application selects a font with `hpclang_target_font()` in CMake. The
compiler and linker use the checked-in assets under `runtime/fonts/generated/`.
Font selection and compilation use CMake, Clang and LLD. Packaging the
application as HPC1 uses the Python standard library.

The [source archive](fonts.zip) is tracked with Git LFS. It contains the
original bitmap data, licenses and provenance. The repository's maintenance
tools use it to regenerate and verify the catalog. Large Unicode faces are
split into assembly files while retaining one logical descriptor per face.

The current catalog contains **245 faces**, **1,639,485 glyph mappings** and
**3,472 assembly sources**. The `Maintenance / Font assets` workflow
confirmed semantic parity for all 245 faces in run `34792808485`.

## Bitmap-only source contract

The maintained canonical package accepts bitmap sources only: BDF, FON strikes, and newRPL BMP+mapping assets. There is no production TTF/OTF importer or outline rasterizer.

Three reviewed CJK additions whose upstream projects did not all publish suitable BDFs were curated once and then frozen as bitmap assets in the canonical package:

- `cubic-11/Cubic11-otf2bdf-9pt.bdf` — Cubic 11 v1.500, derived once from the pinned upstream TTF with `otf2bdf 3.1-4.1 -p 9`;
- `chill-bitmap/ChillBitmap7x-otf2bdf-6pt.bdf` — ChillBitmap 7px v2.500, derived once from the pinned release face with `otf2bdf 3.1-4.1 -p 6`;
- `quan-pixel/QuanPixel-May7.bdf` — native BDF from the reviewed May7 package, byte-identical to the pinned public copy used for reproducibility.

Each family carries a `PROVENANCE.txt` sidecar and the relevant upstream license text. These sidecars are retained metadata, not catalog faces. Future regeneration consumes the frozen BDFs directly and never re-rasterizes outline fonts.

Two font sources must not be conflated:

- `hpclang_font_default()`, `hpclang_font_mini()`, HP48/49/50-only `hpclang_font_big()`, and HP39gs/40gs-only `hpclang_font_editline()` expose active **native stock-ROM fonts** at runtime; they do not embed a Gallery font in the application;
- `hpclang_target_font()` selects a **custom/generated font** from the checked-in catalog.

For custom fonts, the convenience aliases are fixed as:

- `@mini` → newRPL `Font6_mediumA` (`newrpl_6a`);
- `@normal` → newRPL `Font8_StyleC` (`newrpl_8c`);
- `@large` → newRPL `Font10_StyleA` (`newrpl_10a`).

These aliases are only defaults. Applications may select any generated catalog face by ID, and the bitmap-font ABI supports arbitrary metrics and proportional advances.

## Import modes

`hpclang_target_font()` exposes exactly three repertoire modes.

### `STATIC_AUTO`

Collect the static repertoire from string literals explicitly marked with `HPCLANG_UI_TEXT()` in the target's C/C++ sources. Ordinary unmarked literals are intentionally ignored, so diagnostics, paths, format strings and unrelated metadata cannot silently enlarge the font.

```cmake
hpclang_target_font(app
    NAME ui_font
    FONT @normal
    MODE STATIC_AUTO)
```

```c
const char *title = HPCLANG_UI_TEXT("Statistics");
```

`HPCLANG_UI_TEXT()` is an identity macro at runtime. Its argument must be one or more adjacent narrow UTF-8 string literals. Dynamic/generated/localized text whose complete repertoire cannot be seen this way should use `STATIC_EXPLICIT` or `FULL` instead.

### `STATIC_EXPLICIT`

Retain the exact codepoint set supplied by the application, plus the configured fallback when one is enabled. No source-string discovery occurs.

```cmake
hpclang_target_font(app
    NAME numeric_font
    FONT @normal
    MODE STATIC_EXPLICIT
    CODEPOINTS 32 43 45 46 48 49 50 51 52 53 54 55 56 57)
```

Codepoints may be written as integer values or `U+XXXX` values.

### `FULL`

Retain the selected face's complete mapped repertoire.

```cmake
hpclang_target_font(app
    NAME full_font
    FONT some_generated_face_id
    MODE FULL)
```

The static modes synthesize a descriptor that references only the selected glyphs. Every generated glyph and bitmap lives in its own ELF section, so normal `--gc-sections` removes the rest from the final HPC1 image. `FULL` binds the generated complete-face descriptor instead.

For a standalone font, `poetry run poe fonts source compile` supports
`STATIC_EXPLICIT` and `FULL` in a source checkout. Use `hpclang_target_font()`
for `STATIC_AUTO` so CMake can scan the target's marked source literals.

## Repository maintenance

Run the following commands at the root of the hpclang source repository,
after installing the development dependencies and running `git lfs pull`.
The standalone SDK already contains the assets needed to build an application.

```sh
poetry run poe fonts source verify
poetry run poe fonts source catalog
poetry run poe fonts source inspect @normal
```

To test the generator without replacing checked-in files, write to `build/`.
The audit compares each glyph to its source and creates a JSON report. The
last command uses that report to render a Chinese review page.

```sh
poetry run poe fonts regenerate --output-dir build/font-audit/generated --chunk-glyphs 512
poetry run poe fonts audit --generated-dir build/font-audit/generated \
  --json build/font-audit/all-fonts.json --html build/font-audit/visual-report.html
poetry run poe fonts report --generated-dir build/font-audit/generated \
  --audit-json build/font-audit/all-fonts.json --html build/font-audit/font-review-cn.html
```

Run `poetry run poe fonts regenerate` with the default output directory only
when updating `runtime/fonts/generated/`. The `Maintenance / Font assets`
workflow regenerates the catalog, checks repository size and differences,
audits the results and commits any generated updates. The original
`tools/hpclang-font.py` and `tools/regenerate-font-assets.py` commands remain
available in the source repository.
