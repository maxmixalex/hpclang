"""Keep the commands readers copy from the site and repository in sync."""

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def shell_blocks(name: str) -> list[str]:
    text = (ROOT / name).read_text(encoding="utf-8")
    return re.findall(r"^```sh\n(.*?)^```$", text, re.MULTILINE | re.DOTALL)


class GuideTests(unittest.TestCase):
    def test_hello_and_aplet_commands_match_across_languages(self) -> None:
        (hello,) = shell_blocks("docs/sdk/getting-started.md")
        self.assertIn("cmake --build build/hello", hello)
        for readme in ("README.md", "README.zh-CN.md"):
            with self.subTest(readme=readme):
                self.assertIn(hello, shell_blocks(readme))
        self.assertEqual(
            shell_blocks("docs/sdk/quick-start-zh.md"),
            [hello, *shell_blocks("docs/sdk/aplet.md")],
        )
