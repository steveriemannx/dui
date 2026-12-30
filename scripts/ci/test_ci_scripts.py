import tempfile
import unittest
from pathlib import Path

import check_docs
import check_english
import check_cmake
import check_ownership_gate
import ownership_audit
import check_release_version
import check_secrets
import check_supply_chain
import compare_benchmarks
import package_sdk
import smoke_examples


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


class CMakeChecksTest(unittest.TestCase):
    def test_directory_scope_command_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "CMakeLists.txt"
            path.write_text("include_directories(${CMAKE_SOURCE_DIR})\n")
            errors = check_cmake.check_directory_scope([path], root)
            self.assertEqual(len(errors), 1)
            self.assertIn("directory-scope", errors[0])

    def test_target_scope_command_passes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "CMakeLists.txt"
            path.write_text(
                'target_include_directories(dui PRIVATE "${CMAKE_SOURCE_DIR}")\n'
            )
            self.assertEqual(check_cmake.check_directory_scope([path], root), [])

    def test_undocumented_option_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "CMakeLists.txt"
            path.write_text('option(DUI_NEW_OPTION "New option" OFF)\n')
            doc = root / "Build.md"
            doc.write_text("# Build\n", encoding="utf-8")
            errors = check_cmake.check_options_documented([path], root, doc)
            self.assertEqual(len(errors), 1)
            self.assertIn("DUI_NEW_OPTION", errors[0])
            doc.write_text("# Build\n| DUI_NEW_OPTION | OFF | test |\n", encoding="utf-8")
            self.assertEqual(check_cmake.check_options_documented([path], root, doc), [])


class SecretScanTest(unittest.TestCase):
    def test_private_key_marker_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "leak.txt"
            path.write_text("-----BEGIN " + "PRIVATE KEY-----\nabc\n", encoding="utf-8")
            errors = check_secrets.check_files([path], root)
            self.assertEqual(len(errors), 1)
            self.assertIn("private key", errors[0])

    def test_token_pattern_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "leak.py"
            path.write_text('token = "ghp_' + "a" * 36 + '"\n', encoding="utf-8")
            errors = check_secrets.check_files([path], root)
            self.assertEqual(len(errors), 1)
            self.assertIn("GitHub", errors[0])

    def test_normal_code_passes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / "code.cpp"
            path.write_text("int main() { return 0; }\n", encoding="utf-8")
            self.assertEqual(check_secrets.check_files([path], root), [])


class ReleaseVersionChecksTest(unittest.TestCase):
    def _write_fixture(self, root: Path, version: str, changelog: str) -> None:
        (root / "CMakeLists.txt").write_text(
            f"project(dui VERSION {version} LANGUAGES CXX)\n", encoding="utf-8"
        )
        (root / "CHANGELOG.md").write_text(changelog, encoding="utf-8")

    def test_matching_tag_and_dated_changelog_passes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self._write_fixture(
                root,
                "0.1.0",
                "## [Unreleased]\n\n## [0.1.0] - 2026-12-30\n",
            )
            self.assertEqual(check_release_version.check_release(root, "v0.1.0"), [])

    def test_mismatched_tag_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self._write_fixture(
                root,
                "0.1.0",
                "## [Unreleased]\n\n## [0.1.0] - 2026-12-30\n",
            )
            errors = check_release_version.check_release(root, "v0.2.0")
            self.assertTrue(any("does not match" in e for e in errors))

    def test_missing_dated_section_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self._write_fixture(root, "0.1.0", "## [Unreleased]\n")
            errors = check_release_version.check_release(root, "v0.1.0")
            self.assertTrue(any("dated" in e for e in errors))

    def test_invalid_tag_format_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self._write_fixture(root, "0.1.0", "## [Unreleased]\n")
            errors = check_release_version.check_release(root, "0.1.0")
            self.assertTrue(any("vX.Y.Z" in e for e in errors))


class SupplyChainChecksTest(unittest.TestCase):
    def test_missing_pin_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            deps = root / "cmake" / "dui_deps.cmake"
            deps.parent.mkdir(parents=True)
            deps.write_text('set(_skia_patch_revision "dui.1")\n', encoding="utf-8")
            errors = check_supply_chain.check_dependency_pins(root)
            self.assertTrue(any("upstream commit" in e for e in errors))

    def test_matching_pin_passes(self) -> None:
        commit = "a" * 40
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            deps = root / "cmake" / "dui_deps.cmake"
            deps.parent.mkdir(parents=True)
            deps.write_text(
                f'set(_skia_upstream_commit "{commit}")\n'
                f'set(_skia_patch_revision "dui.1")\n'
                f'set(_skia_url "https://github.com/google/skia/archive/{commit}.zip")\n',
                encoding="utf-8",
            )
            self.assertEqual(check_supply_chain.check_dependency_pins(root), [])

    def test_missing_license_link_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            doc = root / "docs" / "ThirdParty.md"
            doc.parent.mkdir(parents=True)
            doc.write_text("[x](../licenses/missing.txt)\n", encoding="utf-8")
            (root / "licenses").mkdir()
            (root / "licenses" / "present.txt").write_text("x", encoding="utf-8")
            errors = check_supply_chain.check_license_links(root)
            self.assertTrue(any("missing.txt" in e for e in errors))


class SdkPackagingTest(unittest.TestCase):
    def test_manifest_checksums_round_trip(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            stage = Path(tmp) / "stage"
            (stage / "lib").mkdir(parents=True)
            payload = b"dui sdk payload\n"
            (stage / "lib" / "libdui.a").write_bytes(payload)
            manifest = package_sdk.collect_manifest(
                stage, {"name": "dui", "version": "0.1.0"}
            )
            package_sdk.write_manifest_and_checksums(stage, manifest)
            self.assertEqual(package_sdk.verify_checksums(stage), [])
            self.assertIn(
                package_sdk.sha256_file(stage / "lib" / "libdui.a"),
                (stage / "SHA256SUMS").read_text(encoding="utf-8"),
            )
            (stage / "lib" / "libdui.a").write_bytes(b"tampered\n")
            errors = package_sdk.verify_checksums(stage)
            self.assertTrue(any("mismatch" in error for error in errors))


class BenchmarkComparisonTest(unittest.TestCase):
    def _report(self, metric: float, platform: str = "macos") -> dict:
        return {
            "schema_version": 1,
            "metadata": {
                "platform": platform,
                "render_backend": "raster",
                "build_type": "Release",
                "architecture": "arm64",
            },
            "metrics": {
                "xml_parse": {"unit": "us", "median_us": metric},
            },
        }

    def test_within_threshold_passes(self) -> None:
        errors, notes = compare_benchmarks.compare(
            self._report(100.0), self._report(110.0), 0.25
        )
        self.assertEqual(errors, [])
        self.assertEqual(len(notes), 1)

    def test_regression_is_reported(self) -> None:
        errors, _ = compare_benchmarks.compare(
            self._report(100.0), self._report(150.0), 0.25
        )
        self.assertTrue(any("regression" in error for error in errors))

    def test_missing_metric_is_reported(self) -> None:
        current = self._report(100.0)
        current["metrics"] = {}
        errors, _ = compare_benchmarks.compare(self._report(100.0), current, 0.25)
        self.assertTrue(any("missing metric" in error for error in errors))

    def test_environment_mismatch_is_reported(self) -> None:
        errors, _ = compare_benchmarks.compare(
            self._report(100.0), self._report(100.0, "linux"), 0.25
        )
        self.assertTrue(any("environment mismatch" in error for error in errors))


class ExampleSmokeChecksTest(unittest.TestCase):
    def test_finds_plain_and_macos_bundle_executable(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            build = Path(tmp)
            plain = build / "bin" / "hello"
            plain.parent.mkdir(parents=True)
            plain.write_text("#!/bin/sh\n", encoding="utf-8")
            plain.chmod(0o755)
            self.assertEqual(smoke_examples.find_example(build, "hello"), plain)

            bundle = build / "bin" / "hello_gen.app" / "Contents" / "MacOS" / "hello_gen"
            bundle.parent.mkdir(parents=True)
            bundle.write_text("#!/bin/sh\n", encoding="utf-8")
            bundle.chmod(0o755)
            self.assertEqual(smoke_examples.find_example(build, "hello_gen"), bundle)

    def test_missing_example_returns_none(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            self.assertIsNone(smoke_examples.find_example(Path(tmp), "missing"))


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


class OwnershipGateTest(unittest.TestCase):
    def test_new_finding_fails_and_removals_do_not_offset(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src = root / "src"
            src.mkdir(parents=True)
            target = src / "sample.cpp"
            target.write_text(
                "void f() {\n"
                "    Widget* first = new Widget();\n"
                "    delete first;\n"
                "}\n",
                encoding="utf-8",
            )
            baseline = root / "baseline.json"
            check_ownership_gate.write_baseline(baseline, root)
            self.assertEqual(check_ownership_gate.check_gate(root, baseline), [])

            target.write_text(
                "void f() {\n"
                "    Widget* second = new Widget();\n"
                "}\n",
                encoding="utf-8",
            )
            errors = check_ownership_gate.check_gate(root, baseline)
            self.assertTrue(any("new ownership finding" in e for e in errors))
            self.assertTrue(any("new Widget()" in e for e in errors))

    def test_reviewed_update_passes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src = root / "src"
            src.mkdir(parents=True)
            (src / "sample.cpp").write_text(
                "void f() { auto* item = new Item(); delete item; }\n",
                encoding="utf-8",
            )
            baseline = root / "baseline.json"
            check_ownership_gate.write_baseline(baseline, root)
            self.assertEqual(check_ownership_gate.check_gate(root, baseline), [])


class OwnershipAuditTest(unittest.TestCase):
    def test_complete_classification_passes(self) -> None:
        current = [
            {"file": "src/sample.cpp", "rule": "manual-new", "snippet": "new A()", "occurrence": 1}
        ]
        audit = {
            "files": {
                "src/sample.cpp": {
                    "findings": [
                        {
                            "rule": "manual-new",
                            "snippet": "new A()",
                            "occurrence": 1,
                            "classification": "owner",
                            "note": "test",
                        }
                    ]
                }
            }
        }
        self.assertEqual(ownership_audit.validate(audit, current, Path(".")), [])

    def test_missing_and_stale_findings_are_reported(self) -> None:
        current = [
            {"file": "src/sample.cpp", "rule": "manual-new", "snippet": "new A()", "occurrence": 1}
        ]
        missing = ownership_audit.validate({"files": {}}, current, Path("."))
        self.assertTrue(any("unclassified" in error for error in missing))
        stale = ownership_audit.validate(
            {
                "files": {
                    "src/sample.cpp": {
                        "findings": [
                            {
                                "rule": "manual-new",
                                "snippet": "new A()",
                                "occurrence": 1,
                                "classification": "owner",
                                "note": "test",
                            }
                        ]
                    }
                }
            },
            [],
            Path("."),
        )
        self.assertTrue(any("stale" in error for error in stale))

    def test_invalid_classification_is_reported(self) -> None:
        audit = {
            "files": {
                "src/sample.cpp": {
                    "findings": [
                        {
                            "rule": "manual-new",
                            "snippet": "new A()",
                            "occurrence": 1,
                            "classification": "unknown",
                            "note": "test",
                        }
                    ]
                }
            }
        }
        errors = ownership_audit.validate(audit, [], Path("."))
        self.assertTrue(any("invalid classification" in error for error in errors))
