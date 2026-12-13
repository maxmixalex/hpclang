"""Validate the Markdown rules applied to guides, examples and site navigation."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from check_docs import check


class LinkTests(unittest.TestCase):
    def setUp(self) -> None:
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / "docs").mkdir()
        (self.root / "zensical.toml").write_text(
            '[project]\nsite_url = "https://example.org/sdk/"\n'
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
