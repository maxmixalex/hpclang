"""Check repository Markdown, including root guides outside the published site."""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
import tempfile
import tomllib
from collections.abc import Iterable, Iterator
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urljoin, urlsplit

from clean import OUTPUTS, inspect_output, protected_outputs
from markdown import Markdown
from markdown.extensions.toc import slugify_unicode


class Page(HTMLParser):
    """Read links and actual heading IDs after Markdown has handled code and escapes."""

    def __init__(self, source: str, *, rendered: bool = False) -> None:
        super().__init__()
        self.links: list[str] = []
        self.anchors: set[str] = set()
        self.titles = 0
        if not rendered:
            renderer = Markdown(
                extensions=["fenced_code", "tables", "attr_list", "toc"],
                extension_configs={"toc": {"slugify": slugify_unicode}},
            )
            source = renderer.convert(source)
        self.feed(source)
        self.close()

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        if tag == "h1":
            self.titles += 1
        for key, value in attrs:
            if value is None:
                continue
            if key == "id" or (tag == "a" and key == "name"):
                self.anchors.add(value)
            if (tag, key) in (("a", "href"), ("img", "src"), ("script", "src")) or (
                tag == "link" and key == "href" and dict(attrs).get("rel") == "stylesheet"
            ):
                self.links.append(value)


def nav_files(node: object) -> Iterator[str]:
    if isinstance(node, str):
        if urlsplit(node).scheme not in {"http", "https"}:
            yield node
    elif isinstance(node, list):
        for item in node:
            yield from nav_files(item)
    elif isinstance(node, dict):
        for section in node.values():
            yield from nav_files(section)


def target_path(root: Path, page: Path, href: str, site: str) -> tuple[Path, str] | None:
    """Resolve repository links and links to pages at the project's own site."""
    if href.startswith(site):
        url = urlsplit(href.removeprefix(site))
        path = unquote(url.path)
        if not path:
            path = "index.md"
        elif path.endswith("/"):
            path = path.rstrip("/") + ".md"
        target = root / "docs" / path
    else:
        url = urlsplit(href)
        if url.scheme or url.netloc:
            return None
        path = unquote(url.path)
        target = page.parent / path if path else page
    return target.resolve(), unquote(url.fragment)


def check(root: Path, files: Iterable[str]) -> list[str]:
    root = root.resolve()
    config = tomllib.loads((root / "zensical.toml").read_text(encoding="utf-8"))["project"]
    site = str(config["site_url"]).rstrip("/") + "/"
    inventory = set(files)
    pages = {
        name: Page((root / name).read_text(encoding="utf-8"))
        for name in sorted(inventory)
        if name.endswith(".md")
    }
    errors: list[str] = []
    listed = {"docs/" + path for path in nav_files(config["nav"])}
    for name in sorted(listed - pages.keys()):
        errors.append(f"zensical.toml links to missing page {name}")
    for name, page in pages.items():
        if page.titles != 1:
            errors.append(f"{name} has {page.titles} top-level titles, expected one")
        if name.startswith("docs/") and name not in listed:
            errors.append(f"{name} is missing from zensical.toml")
        for link in page.links:
            location = target_path(root, root / name, link, site)
            if location is None:
                continue
            target, anchor = location
            if not link or not target.is_relative_to(root) or not target.exists():
                errors.append(f"{name} has a broken link to {link!r}")
                continue
            relative = target.relative_to(root).as_posix()
            if target.is_file() and relative not in inventory:
                errors.append(f"{name} links to a file outside the source inventory in {link!r}")
                continue
            if anchor and relative in pages and anchor not in pages[relative].anchors:
                errors.append(f"{name} has a missing section in {link!r}")
    print(
        f"Checked {len(pages)} Markdown files and {sum(len(p.links) for p in pages.values())} links"
    )
    return errors


def check_site(root: Path) -> list[str]:
    """Check the URLs and anchor IDs produced by the site renderer."""
    config = tomllib.loads((root / "zensical.toml").read_text(encoding="utf-8"))["project"]
    base = str(config["site_url"]).rstrip("/") + "/"
    site = (root / config.get("site_dir", "site")).resolve()
    pages = {
        path: Page(path.read_text(encoding="utf-8"), rendered=True)
        for path in sorted(site.rglob("index.html"))
    }
    errors: list[str] = []
    for source in nav_files(config["nav"]):
        path = Path(source)
        folder = path.parent if path.name == "index.md" else path.with_suffix("")
        if site / folder / "index.html" not in pages:
            errors.append(f"Missing rendered page for {source}")
    for path, page in pages.items():
        relative = path.relative_to(site).as_posix()
        page_url = urljoin(base, relative.removesuffix("index.html"))
        for link in sorted(set(page.links)):
            address = urljoin(page_url, link)
            if not address.startswith(base):
                continue
            url = urlsplit(address.removeprefix(base))
            target = (site / unquote(url.path)).resolve()
            if target.is_dir():
                target /= "index.html"
            if not target.is_relative_to(site) or not target.is_file():
                errors.append(f"{relative} has a broken rendered link to {link!r}")
            elif (
                url.fragment
                and target in pages
                and unquote(url.fragment) not in pages[target].anchors
            ):
                errors.append(f"{relative} has a missing rendered section in {link!r}")
    links = sum(len(set(p.links)) for p in pages.values())
    print(f"Checked {len(pages)} rendered pages and {links} links")
    return errors


def build_site(root: Path) -> list[str]:
    """Keep the renderer's cache isolated from Aplet and transfer resources."""
    # Zensical owns .cache beside its configuration and may clear it completely.
    # Build in a fresh project, then publish only a verified site.
    with tempfile.TemporaryDirectory(prefix=".hpclang-docs-", dir=root) as work:
        stage = Path(work)
        shutil.copyfile(root / "zensical.toml", stage / "zensical.toml")
        shutil.copytree(root / "docs", stage / "docs", symlinks=True)
        subprocess.run(["zensical", "build", "--strict"], cwd=stage, check=True)
        errors = check_site(stage)
        if errors:
            return errors
        target = root / "site"
        previous = stage / "previous"
        if target.exists() or target.is_symlink():
            try:
                if Path("site") in protected_outputs(root, [Path("site")]):
                    return ["Keeping site/ because it contains tracked or non-ignored files"]
                marker = OUTPUTS["site"] if target.is_dir() and any(target.iterdir()) else None
                inspect_output(target, marker)
            except ValueError as error:
                return [f"Keeping site/ ({error})"]
            target.rename(previous)
        try:
            (stage / "site").rename(target)
        except OSError:
            if previous.exists():
                previous.rename(target)
            raise
    return []


def main() -> int:
    from project import ROOT, sources

    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument(
        "--build", action="store_true", help="build and verify the site after checking Markdown"
    )
    mode.add_argument(
        "--rendered", action="store_true", help="check the built Zensical site instead of Markdown"
    )
    args = parser.parse_args()
    errors = check_site(ROOT) if args.rendered else check(ROOT, sources())
    if args.build and not errors:
        errors = build_site(ROOT)
    for problem in errors:
        print(problem, file=sys.stderr)
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
