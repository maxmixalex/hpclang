"""Rebuild and audit the complete catalog without replacing any checked-in file."""

from __future__ import annotations

import argparse
import filecmp
import tempfile
from contextlib import chdir, redirect_stdout
from pathlib import Path

from fonts import audit, regenerate

ROOT = Path(__file__).resolve().parents[2]
MAX_FILE = 90 * 1024 * 1024
MAX_TOTAL = 300 * 1024 * 1024


def check_assets(expected: Path, generated: Path) -> None:
    """Compare the full file set, including missing, new and obsolete assets."""
    previous = {p.relative_to(expected) for p in expected.rglob("*") if p.is_file()}
    current = {p.relative_to(generated) for p in generated.rglob("*") if p.is_file()}
    if not current:
        raise ValueError("The font generator produced no files")
    total = 0
    differences = previous ^ current
    for name in sorted(current):
        path = generated / name
        size = path.stat().st_size
        if size > MAX_FILE:
            raise ValueError(f"Generated font file exceeds 90 MiB: {name}")
        total += size
        if name in previous and not filecmp.cmp(path, expected / name, shallow=False):
            differences.add(name)
    if total > MAX_TOTAL:
        raise ValueError(f"Generated font assets exceed 300 MiB ({total} bytes)")
    if differences:
        details = ", ".join(str(name) for name in sorted(differences)[:10])
        raise ValueError(
            f"{len(differences)} font files differ ({details}). "
            "Run 'poetry run poe fonts regenerate' and review the changes."
        )
    print(f"Verified {len(current)} generated font files ({total} bytes)")


def main(argv: list[str] | None = None) -> int:
    argparse.ArgumentParser(description=__doc__).parse_args(argv)
    from fonts import report

    # catalog.json records the package name. Keep it relative on every checkout.
    with chdir(ROOT):
        output = Path("build/font-audit")
        output.mkdir(parents=True, exist_ok=True)
        text_report = output / "all-fonts.txt"
        machine_report = str(output / "all-fonts.json")
        with tempfile.TemporaryDirectory(dir="build", prefix="font-check-") as temporary:
            status = regenerate.main(["--output-dir", temporary, "--chunk-glyphs", "512"])
            if status:
                return status
            source = ["--generated-dir", temporary]
            with text_report.open("w", encoding="utf-8") as stream, redirect_stdout(stream):
                status = audit.main(
                    [
                        *source,
                        "--json",
                        machine_report,
                        "--html",
                        str(output / "visual-report.html"),
                    ]
                )
            print(text_report.read_text(encoding="utf-8"), end="")
            if status:
                return status
            status = report.main(
                [
                    *source,
                    "--audit-json",
                    machine_report,
                    "--html",
                    str(output / "font-review-cn.html"),
                ]
            )
            if status:
                return status
            check_assets(Path("runtime/fonts/generated"), Path(temporary))
    return 0
