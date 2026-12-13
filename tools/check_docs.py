"""Check repository Markdown, including root guides outside the published site."""

from __future__ import annotations

import sys
import tomllib
from collections.abc import Iterable, Iterator
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit

from markdown import Markdown
from markdown.extensions.toc import slugify_unicode


class Page(HTMLParser):
    """Read links and actual heading IDs after Markdown has handled code and escapes."""

    def __init__(self, source: str) -> None:
        super().__init__()
        self.links: list[str] = []
        self.anchors: set[str] = set()
        self.titles = 0
        renderer = Markdown(
            extensions=["fenced_code", "tables", "attr_list", "toc"],
            extension_configs={"toc": {"slugify": slugify_unicode}},
        )
        self.feed(renderer.convert(source))
        self.close()

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        if tag == "h1":
            self.titles += 1
        for key, value in attrs:
            if value is None:
                continue
            if key == "id" or (tag == "a" and key == "name"):
                self.anchors.add(value)
            if (tag, key) in (("a", "href"), ("img", "src")):
                self.links.append(value)


def nav_files(node: object) -> Iterator[str]:
    if isinstance(node, str):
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


def main() -> int:
    from project import ROOT, sources

    errors = check(ROOT, sources())
    for problem in errors:
        print(problem, file=sys.stderr)
    return int(bool(errors))


if __name__ == "__main__":
    sys.exit(main())
