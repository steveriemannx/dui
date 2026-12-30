import tempfile
import unittest
from pathlib import Path

import check_docs
import check_english


class DocumentationChecksTest(unittest.TestCase):
    def test_valid_link_passes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "target.md").write_text("# Target\n", encoding="utf-8")
            source = root / "source.md"
            source.write_text("[target](target.md)\n", encoding="utf-8")
            self.assertEqual(check_docs.check_links(root, [source]), [])

    def test_broken_link_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "source.md"
            source.write_text("[missing](missing.md)\n", encoding="utf-8")
            errors = check_docs.check_links(root, [source])
            self.assertEqual(len(errors), 1)
            self.assertIn("missing.md", errors[0])

    def test_claude_file_is_forbidden(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "CLAUDE.md").write_text("rules\n", encoding="utf-8")
            errors = check_docs.check_required(root)
            self.assertTrue(any("CLAUDE.md" in error for error in errors))


class EnglishChecksTest(unittest.TestCase):
    def test_non_english_text_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "docs" / "bad.md"
            path.parent.mkdir(parents=True)
            path.write_text("English\n\u4e2d\u6587\n", encoding="utf-8")
            errors = check_english.check_files([path], root)
            self.assertEqual(len(errors), 1)
            self.assertIn("bad.md:2", errors[0])


if __name__ == "__main__":
    unittest.main()
