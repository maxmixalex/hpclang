"""Validate the Markdown rules applied to guides, examples and site navigation."""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from check_docs import build_site, check, check_site


class LinkTests(unittest.TestCase):
    def setUp(self) -> None:
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / "docs").mkdir()
        (self.root / "zensical.toml").write_text(
            '[project]\nsite_name = "Test"\nsite_url = "https://example.org/sdk/"\n'
            'nav = [{"Home" = "index.md"}, {"Learn" = [{"How" = "guide.md"}]}]\n',
            encoding="utf-8",
        )
        (self.root / "docs/index.md").write_text("# Home\n[Read](guide.md#first-steps)\n")
        (self.root / "docs/guide.md").write_text(
            "# Guide\n## First steps\n## 测试\n", encoding="utf-8"
        )
        self.files = ["docs/index.md", "docs/guide.md", "README.md"]
        self.readme = self.root / "README.md"
        self.readme.write_text("# Example\n")

    def test_external_navigation_is_not_a_local_page(self) -> None:
        config = self.root / "zensical.toml"
        config.write_text(
            config.read_text().replace(
                "nav = [", 'nav = [{"Source" = "https://github.com/example/project"}, '
            )
        )
        self.assertEqual(check(self.root, self.files), [])
        self.assertEqual(build_site(self.root), [])

    def test_resolves_guides_site_urls_and_unicode_headings_outside_code(self) -> None:
        self.readme.write_text(
            "# Example\n"
            "[Guide](https://example.org/sdk/guide/#first-steps)\n"
            "[Home](https://example.org/sdk/)\n"
            "[Chinese](docs/guide.md#%E6%B5%8B%E8%AF%95)\n"
            "[Other](https://other.example/page)\n"
            "`[code](missing)`\n\n```sh\n# comment\n[also](missing)\n```\n"
        )
        self.assertEqual(check(self.root, iter(self.files)), [])

    def test_rendered_paths_match_site_prefix_and_actual_heading_ids(self) -> None:
        site = self.root / "site"
        (site / "guide").mkdir(parents=True)
        (site / "index.html").write_text(
            '<h1 id="start">Home</h1><a href="guide/#first-steps">Read</a>'
            '<a href="https://example.org/sdk/guide/#%E6%B5%8B%E8%AF%95">Chinese</a>'
            '<a href="https://elsewhere.example/">External</a>'
        )
        (site / "guide/index.html").write_text(
            '<h1 id="first-steps">Read</h1><a href="../#start">Home</a>'
            '<a id="测试"></a><img src="../chart%201.png">',
            encoding="utf-8",
        )
        (site / "chart 1.png").touch()
        self.assertEqual(check_site(self.root), [])
        (site / "guide/index.html").write_text('<h1 id="other">Read</h1><img src="../missing.png">')
        problems = check_site(self.root)
        self.assertEqual(len(problems), 3)
        self.assertTrue(any("missing.png" in line for line in problems))
        self.assertTrue(any("guide/#first-steps" in line for line in problems))

    def test_site_requires_local_scripts_and_stylesheets(self) -> None:
        site = self.root / "site"
        (site / "guide").mkdir(parents=True)
        (site / "guide/index.html").write_text("<h1>Guide</h1>")
        (site / "index.html").write_text(
            '<h1>Home</h1><link href="guide.css" rel="stylesheet">'
            '<script src="/sdk/bookmarks.js"></script>'
            '<script src="https://elsewhere.example/script.js"></script>'
        )
        errors = check_site(self.root)
        self.assertEqual(len(errors), 2)
        self.assertTrue(any("guide.css" in error for error in errors))
        self.assertTrue(any("bookmarks.js" in error for error in errors))
        (site / "guide.css").touch()
        (site / "bookmarks.js").touch()
        self.assertEqual(check_site(self.root), [])

    def test_build_isolates_downloads_and_only_replaces_a_verified_site(self) -> None:
        subprocess.run(["git", "init", "-q"], cwd=self.root, check=True)
        (self.root / ".gitignore").write_text("site/\n")
        assets = self.root / ".cache/hp39-aplet"
        assets.mkdir(parents=True)
        (assets / "input").write_bytes(b"preserve")
        page = self.root / "site/index.html"
        page.parent.mkdir()
        page.write_text('<meta name="generator" content="zensical-old">')
        stale = page.parent / "stale.html"
        stale.touch()
        self.assertEqual(build_site(self.root), [])
        self.assertEqual((assets / "input").read_bytes(), b"preserve")
        self.assertEqual(list(assets.parent.iterdir()), [assets])
        self.assertFalse(stale.exists())
        before = page.read_bytes()
        self.assertIn(b"Home", before)

        (self.root / "docs/index.md").write_text("# New version\n")
        with patch("check_docs.check_site", return_value=["broken link"]):
            self.assertEqual(build_site(self.root), ["broken link"])
        self.assertEqual(page.read_bytes(), before)
        self.assertFalse(list(self.root.glob(".hpclang-docs-*")))

    def test_missing_site_does_not_pass_as_an_empty_build(self) -> None:
        errors = check_site(self.root)
        self.assertEqual(len(errors), 2)
        self.assertIn("Missing rendered page for guide.md", errors)

    def test_rejects_missing_targets_and_sections(self) -> None:
        self.readme.write_text(
            "# Example\n[Gone](docs/gone.md)\n[Typo](docs/guide.md#oops)\n"
            "![Missing image](broken.png)\n[Outside](../)\n"
        )
        errors = check(self.root, self.files)
        self.assertEqual(len(errors), 4)
        for link in ("docs/gone.md", "#oops", "broken.png", "../"):
            self.assertTrue(any(link in error for error in errors))

    def test_rejects_local_build_files_that_would_be_missing_on_ci(self) -> None:
        (self.root / "build").mkdir()
        (self.root / "build/report.txt").touch()
        (self.root / "LICENSE").touch()
        self.files.append("LICENSE")
        self.readme.write_text("# Example\n[Build](build/report.txt)\n[License](LICENSE)\n")
        errors = check(self.root, self.files)
        self.assertEqual(len(errors), 1)
        self.assertIn("build/report.txt", errors[0])

    def test_checks_navigation_and_title_count(self) -> None:
        self.files.remove("docs/guide.md")
        self.files.append("docs/orphan.md")
        (self.root / "docs/orphan.md").write_text("## No title\n")
        self.readme.write_text("# Example\n# Other\n")
        errors = "\n".join(check(self.root, self.files))
        self.assertIn("missing page docs/guide.md", errors)
        self.assertIn("docs/orphan.md is missing from zensical.toml", errors)
        self.assertIn("has 0 top-level titles", errors)
        self.assertIn("has 2 top-level titles", errors)
