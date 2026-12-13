from __future__ import annotations

import copy
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from typing import Any, cast
from unittest.mock import patch

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
VERIFY = load_module("ui_verify", ROOT / "tests/e2e/ui/verify.py")


class UiMemoryTests(unittest.TestCase):
    def test_cli_keeps_image_budget_and_native_release_checks(self) -> None:
        # Combining the two independently developed gates must not make one
        # silently skip the other through an if/elif dispatch.
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "build").mkdir()
            (root / "build/stock-hp4950-targets.txt").write_text("hp50g\n")
            previous = Path.cwd()
            try:
                os.chdir(root)
                with (
                    patch(
                        "sys.argv",
                        [
                            "verify.py",
                            "stock",
                            "hp4950",
                            "--pool",
                            "--allocation",
                            "--native-release",
                            "--artifact",
                            "artifact",
                        ],
                    ),
                    patch.object(VERIFY, "verify") as pixels,
                    patch.object(VERIFY, "verify_budget") as budget,
                    patch.object(VERIFY, "verify_native_release") as release,
                ):
                    VERIFY.main()
                    pixels.assert_called_once()
                    budget.assert_called_once_with(
                        Path("build/hp50g-frame"), "hp50g", Path("artifact")
                    )
                    release.assert_called_once_with(
                        Path("build/hp50g-frame"),
                        6,
                        Path("build/hp50g-state"),
                        Path("build/hp50g-native-release.json"),
                    )
            finally:
                os.chdir(previous)

    def test_cli_keeps_stack_and_native_release_checks(self) -> None:
        # Keep both stack gates and native release active in the merged CI invocation.
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "build").mkdir()
            (root / "build/stock-hp4950-targets.txt").write_text("hp50g\n")
            previous = Path.cwd()
            try:
                os.chdir(root)
                with (
                    patch(
                        "sys.argv",
                        [
                            "verify.py",
                            "stock",
                            "hp4950",
                            "--pool",
                            "--stack-pointer",
                            "--stage-stack",
                            "--allocation",
                            "--native-release",
                            "--artifact",
                            "artifact",
                        ],
                    ),
                    patch.object(VERIFY, "verify") as pixels,
                    patch.object(VERIFY, "verify_stage_stack") as budget,
                    patch.object(VERIFY, "verify_stack_pointer") as stack,
                    patch.object(VERIFY, "verify_native_release") as release,
                ):
                    VERIFY.main()
                    pixels.assert_called_once()
                    stack.assert_called_once_with(Path("build/hp50g-frame"), Path("artifact"))
                    budget.assert_called_once_with(
                        Path("build/hp50g-frame"), "hp50g", Path("artifact")
                    )
                    release.assert_called_once_with(
                        Path("build/hp50g-frame"),
                        6,
                        Path("build/hp50g-state"),
                        Path("build/hp50g-native-release.json"),
                    )
            finally:
                os.chdir(previous)

    def test_stage_cli_clears_prior_pass_before_earlier_ui_gate_failure(self) -> None:
        root = self.prefix.parent
        (root / "build").mkdir()
        (root / "build/stock-hp39-targets.txt").write_text("hp39gs\n")
        output = root / "build/hp39gs-frame-stage-stack-budget.json"
        output.write_text('{"observed_bytes":3152}')
        result = subprocess.run(
            [
                sys.executable,
                str(ROOT / "tests/e2e/ui/verify.py"),
                "stock",
                "hp39",
                "--pool",
                "--artifact",
                str(root / "artifact"),
                "--stage-stack",
            ],
            cwd=root,
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("hp39gs-frame-memory-1.json", result.stderr)
        self.assertFalse(output.exists())

    def test_pool_budget_is_bound_to_linked_image_and_arena(self) -> None:
        artifact = self.prefix.parent / "artifact"
        (artifact / "launchers").mkdir(parents=True)
        payload = struct.pack("<4sIII", b"HPC1", 4097, 0, 1656) + bytes(4097)
        (artifact / "e2e.hpc").write_bytes(payload)
        layout: dict[str, Any] = {
            "version": 1,
            "page_bytes": 4096,
            "pool_capacity_pages": 256,
            "application": {
                "image_bytes": 4097,
                "code_pages": 2,
                "static_bytes": 1656,
                "boot_pages": 1,
                "stack_bytes": 8192,
                "required_rw_bytes": 36864,
                "rw_ceiling_bytes": 36864,
            },
            "launcher": {
                "stage_extent_bytes": 4096,
                "stage_and_prefix_pages": 1,
                "stage_stack_pages": 1,
                "mmu_workspace_pages": 1,
            },
            "models": {
                "hp50g": {
                    "stock_native_workspace_pages": 0,
                    "minimum_stock_pool_pages": 14,
                    "stock_pool_pages_for_rw_ceiling": 14,
                }
            },
        }
        layout_path = artifact / "launchers/memory.json"
        layout_path.write_text(json.dumps(layout))
        self.check(self.report)
        for checkpoint in (1, 2):
            Path(f"{self.prefix}-pool-{checkpoint}.json").write_text(
                json.dumps(
                    {
                        "version": 1,
                        "id": checkpoint,
                        "model": 6,
                        "rw_bytes": 36864,
                        "stage_pool_pages": 30,
                        "native_workspace_pages": 0,
                        "native_os_block": 0,
                        "pool_l2_physical": 0x08000000,
                        "physical_pages": [0x08000000 + i * 4096 for i in range(30)],
                    }
                )
            )
        report = VERIFY.verify_budget(self.prefix, "hp50g", artifact)
        self.assertEqual(report["pool_required_bytes"], 14 * 4096)
        self.assertEqual(report["pool_excess_bytes"], 16 * 4096)
        self.assertEqual(report["arena_other_bytes"], 0)
        self.check_stage_stack(artifact)
        for section, key, value in (
            ("application", "image_bytes", 4096),
            ("application", "static_bytes", 0),
            ("application", "code_pages", 1),
            ("application", "rw_ceiling_bytes", 40960),
            ("launcher", "stage_and_prefix_pages", True),
            ("launcher", "stage_extent_bytes", 4097),
        ):
            bad = copy.deepcopy(layout)
            bad[section][key] = value
            layout_path.write_text(json.dumps(bad))
            with self.subTest(key=key), self.assertRaises(AssertionError):
                VERIFY.verify_budget(self.prefix, "hp50g", artifact)
            self.assertFalse(Path(f"{self.prefix}-budget.json").exists())
        layout_path.write_text(json.dumps(layout))
        (artifact / "e2e.hpc").write_bytes(payload[:-1])
        with self.assertRaises(AssertionError):
            VERIFY.verify_budget(self.prefix, "hp50g", artifact)
        (artifact / "e2e.hpc").write_bytes(payload)
        bad = dict(self.report, words=self.report["words"].copy())
        bad["words"][6] += 8
        self.path.write_text(json.dumps(bad))
        with self.assertRaises(AssertionError):
            VERIFY.verify_budget(self.prefix, "hp50g", artifact)

    def check_stage_stack(self, artifact: Path) -> None:
        top = 0x01300000 + 30 * 4096
        row: dict[str, Any] = {
            "version": 1,
            "mode": 16,
            "region": 19,
            "writes": 100,
            "minimum": top - 3152,
            "maximum": top - 8,
            "minimum_pc": 0x01300100,
            "maximum_pc": 0x08000100,
        }
        trace = Path(f"{self.prefix}-stack-regions.jsonl")
        output = Path(f"{self.prefix}-stage-stack-budget.json")
        trace.write_text(json.dumps(row) + "\n")
        report = VERIFY.verify_stage_stack(self.prefix, "hp50g", artifact)
        self.assertEqual(report["observed_bytes"], 3152)
        self.assertEqual(report["stack_top"], top)
        low = {
            "writes": 2,
            "minimum": 0x08000400,
            "maximum": 0x080004FC,
            "minimum_pc": 0x100,
            "maximum_pc": 0x104,
        }
        native = dict(
            row,
            mode=19,
            region=128,
            minimum=0x08000400,
            maximum=0x08010000,
            low_sram=low,
        )
        for extra in (native, dict(native, low_sram=None)):
            trace.write_text(json.dumps(row) + "\n" + json.dumps(extra) + "\n")
            self.assertEqual(
                VERIFY.verify_stage_stack(self.prefix, "hp50g", artifact)["observed_bytes"],
                report["observed_bytes"],
            )
        invalid_low: tuple[object, ...] = (
            {},
            [],
            dict(low, writes=True),
            dict(low, writes=101),
            dict(low, minimum=0x080003FC),
            dict(low, maximum=0x08001000),
            dict(low, maximum_pc=-2),
            dict(low, unknown=0),
        )
        for rows in (
            [],
            [row, row],
            [dict(row, low_sram=None)],
            [dict(row, unknown=0)],
            *([row, dict(native, low_sram=bad)] for bad in invalid_low),
            [dict(row, minimum=top - 4096)],
            [dict(row, maximum=top)],
            [dict(row, writes=0)],
            [dict(row, version=True)],
            [dict(row, mode=18)],
            [dict(row, minimum=top - 3151)],
            [dict(row, region=18)],
            [row, dict(row, region=18, minimum=0x012FF000, maximum=0x012FFFFC)],
            [row, dict(row, region=20, minimum=0x01400000, maximum=0x01400004)],
            [dict(row, maximum_pc=-2)],
        ):
            trace.write_text("".join(json.dumps(r) + "\n" for r in rows))
            output.write_text(json.dumps(report))
            with self.subTest(rows=rows), self.assertRaises(AssertionError):
                VERIFY.verify_stage_stack(self.prefix, "hp50g", artifact)
            self.assertFalse(output.exists())
        output.write_text(json.dumps(report))
        trace.unlink()
        with self.assertRaises(FileNotFoundError):
            VERIFY.verify_stage_stack(self.prefix, "hp50g", artifact)
        self.assertFalse(output.exists())

    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.prefix = Path(temporary.name) / "model-frame"
        self.path = Path(f"{self.prefix}-memory-1.json")
        self.report: dict[str, Any] = {
            "version": 1,
            "id": 1,
            "words": [1, 48, 2188, 2416, 8192, 18892, 22920, 36864],
        }

    def check(self, report: dict[str, Any]) -> dict[str, Any]:
        self.path.write_text(json.dumps(report))
        return cast(dict[str, Any], VERIFY.verify_memory(self.prefix))

    def test_pool_observation_requires_distinct_stable_native_pages(self) -> None:
        with self.assertRaises(FileNotFoundError):
            VERIFY.verify_pool(self.prefix, 6)
        report: dict[str, Any] = {
            "version": 1,
            "model": 6,
            "rw_bytes": 36864,
            "stage_pool_pages": 30,
            "native_workspace_pages": 0,
            "native_os_block": 0,
            "pool_l2_physical": 0x08000000,
            "physical_pages": [0x08000000 + i * 4096 for i in range(30)],
        }

        def save(value: dict[str, Any], checkpoint: int) -> None:
            Path(f"{self.prefix}-pool-{checkpoint}.json").write_text(
                json.dumps(dict(value, id=checkpoint))
            )

        for checkpoint in (1, 2):
            save(report, checkpoint)
        self.assertEqual(VERIFY.verify_pool(self.prefix, 6), 30)
        for invalid in (
            dict(report, version=True),
            dict(report, model=5),
            dict(report, stage_pool_pages=31),
            dict(report, native_workspace_pages=2),
            dict(report, rw_bytes=32768),
            dict(report, pool_l2_physical=0x09000000),
            dict(report, physical_pages=[0x08000000] * 30),
            dict(report, physical_pages=[True, *report["physical_pages"][1:]]),
            dict(report, native_os_block=42),
        ):
            save(invalid, 1)
            with self.subTest(report=invalid), self.assertRaises(AssertionError):
                VERIFY.verify_pool(self.prefix, 6)

    def test_final_cleanup_watermark_and_heap_are_required(self) -> None:
        self.assertEqual(self.check(self.report), (2416, 8192, 18892, 22920))
        for index, value in (
            (1, 0),
            (2, 44),
            (3, 0),
            (3, 2184),
            (3, 8192),
            (3, 2417),
            (4, 16384),
            (5, 0),
            (5, 22921),
            (6, 30000),
            (7, 53248),
        ):
            with self.subTest(index=index, value=value):
                invalid = dict(self.report, words=self.report["words"].copy())
                invalid["words"][index] = value
                with self.assertRaises(AssertionError):
                    self.check(invalid)

    def test_native_allocation_cross_checks_pool_without_double_counting(self) -> None:
        pool: dict[str, Any] = {
            "version": 1,
            "model": 6,
            "rw_bytes": 36864,
            "stage_pool_pages": 32,
            "native_workspace_pages": 0,
            "native_os_block": 0x08001010,
            "pool_l2_physical": 0x08008000,
            "physical_pages": [0x08002000, 0x08003000] + [0x08008000 + i * 4096 for i in range(30)],
        }
        allocation = {
            "version": 1,
            "model": 6,
            "pointer": 0x08001010,
            "usable_bytes": 0x2FF0,
            "flags": 0x2102,
            "next": 0,
            "previous": 0,
            "metadata_bytes": 20,
            "mapped_pages": 2,
            "unmapped_usable_bytes": 0xFF0,
        }

        def save(block: dict[str, int], pages: dict[str, Any] = pool) -> None:
            for checkpoint in (1, 2):
                for kind, value in (("allocation", block), ("pool", pages)):
                    Path(f"{self.prefix}-{kind}-{checkpoint}.json").write_text(
                        json.dumps(dict(value, id=checkpoint))
                    )

        save(allocation)
        self.assertEqual(VERIFY.verify_allocation(self.prefix, 6), 32 * 4096 + 0xFF0 + 20)
        for invalid in (
            dict(allocation, version=True),
            dict(allocation, model=1),
            dict(allocation, usable_bytes=0xFFFFFFFF),
            dict(allocation, flags=0x102),
            dict(allocation, mapped_pages=3),
            dict(allocation, unmapped_usable_bytes=0x2FF0),
            dict(allocation, metadata_bytes=0),
            dict(allocation, pointer=0),
            dict(allocation, next=0x08001000),
            dict(allocation, previous=0x08080000),
            dict(allocation, extra=1),
        ):
            save(invalid)
            with self.subTest(report=invalid), self.assertRaises(AssertionError):
                VERIFY.verify_allocation(self.prefix, 6)
        invalid_pool = dict(pool, physical_pages=[134234112, *pool["physical_pages"][1:]])
        save(allocation, invalid_pool)  # a mapped page overlaps only the footer
        with self.assertRaises(AssertionError):
            VERIFY.verify_allocation(self.prefix, 6)
        # An otherwise aligned pool must not claim Stock vectors/mode stacks.
        invalid_pool = dict(pool, physical_pages=[134217728, *pool["physical_pages"][1:]])
        save(allocation, invalid_pool)
        with self.assertRaises(AssertionError):
            VERIFY.verify_allocation(self.prefix, 6)
        # Even an unmapped allocation header cannot occupy that native page.
        invalid = dict(
            allocation, pointer=0x08001000, usable_bytes=0x3000, unmapped_usable_bytes=0x1000
        )
        save(invalid, dict(pool, native_os_block=invalid["pointer"]))
        with self.assertRaises(AssertionError):
            VERIFY.verify_allocation(self.prefix, 6)
        save(allocation)
        path = Path(f"{self.prefix}-allocation-2.json")
        changed = dict(allocation, flags=0x2103, id=2)
        path.write_text(json.dumps(changed))
        with self.assertRaises(AssertionError):
            VERIFY.verify_allocation(self.prefix, 6)
        path.unlink()
        with self.assertRaises(FileNotFoundError):
            VERIFY.verify_allocation(self.prefix, 6)
        empty = dict.fromkeys(allocation, 0)
        empty.update(version=1, model=6)
        save(empty, dict(pool, native_os_block=0))
        self.assertEqual(VERIFY.verify_allocation(self.prefix, 6), 32 * 4096)

    def test_schema_and_missing_artifact_are_not_accepted(self) -> None:
        with self.assertRaises(FileNotFoundError):
            VERIFY.verify_memory(self.prefix)
        for invalid in (
            dict(self.report, version=2),
            dict(self.report, id=2),
            dict(self.report, version=True),
            dict(self.report, extra=0),
            dict(self.report, words=self.report["words"][:-1]),
            dict(self.report, words=[True, *self.report["words"][1:]]),
            dict(self.report, words=[1.0, *self.report["words"][1:]]),
        ):
            with self.subTest(report=invalid), self.assertRaises(AssertionError):
                self.check(invalid)

    def test_native_release_requires_complete_consistent_free_list(self) -> None:
        memory = {
            0x1040: 0x100,
            0x1044: 0x100,
            0x1048: 0x1200,
            0x104C: 0,
            0x1150: 0x100,
            0x1200: 0x80,
            0x1204: 0x100,
            0x1208: 0,
            0x120C: 0x1040,
            0x1290: 0x80,
        }

        def check(values: dict[int, int], low: int = 0x1080, high: int = 0x1100) -> bool:
            return cast(
                bool,
                VERIFY.free_list_covers(
                    values.__getitem__, 0x1040, 0x1000, 0x2000, 0x100, low, high
                ),
            )

        self.assertTrue(check(memory))  # coalescing may absorb the original header
        self.assertFalse(check(memory, 0x1600, 0x1700))
        for address, value in (
            (0x1040, 0xFFFFFFFC),
            (0x1040, 0x101),
            (0x1044, 0x2100),
            (0x1048, 0x1040),
            (0x1048, 0x2000),
            (0x104C, 0x1200),
            (0x1150, 0),
            (0x120C, 0),
            (0x1290, 0),
        ):
            invalid = dict(memory)
            invalid[address] = value
            with self.subTest(address=address, value=value), self.assertRaises(AssertionError):
                check(invalid)
        overlap = dict(memory)
        overlap.update(
            {0x1048: 0x1080, 0x1080: 0x80, 0x1084: 0x100, 0x1088: 0, 0x108C: 0x1040, 0x1110: 0x80}
        )
        with self.assertRaises(AssertionError):
            check(overlap)

    def test_update_observations_require_complete_unsaturated_samples(self) -> None:
        path = Path(f"{self.prefix}-memory-2.json")
        with self.assertRaises(FileNotFoundError):
            VERIFY.verify_updates(self.prefix)
        report: dict[str, Any] = {"version": 1, "id": 2, "words": [1, 5614, 1234, 9, 34]}
        path.write_text(json.dumps(report))
        self.assertEqual(VERIFY.verify_updates(self.prefix), (5614, 1234, 9, 34))
        for index, value in (
            (0, 2),
            (1, 0),
            (1, 0xFFFFFFFF),
            (2, 0),
            (2, 0xFFFFFFFF),
            (3, 0),
            (3, 8),
            (3, 10),
            (4, 0),
            (4, 1),
            (4, 32),
            (4, 33),
            (4, 36),
            (1, True),
            (1, 1.5),
            (1, -1),
            (1, 0x100000000),
        ):
            invalid = dict(report, words=report["words"].copy())
            invalid["words"][index] = value
            path.write_text(json.dumps(invalid))
            with self.subTest(index=index, value=value), self.assertRaises(AssertionError):
                VERIFY.verify_updates(self.prefix)
        for invalid in (
            dict(report, version=True),
            dict(report, version=2),
            dict(report, id=1),
            dict(report, extra=0),
            dict(report, words=report["words"][:-1]),
        ):
            path.write_text(json.dumps(invalid))
            with self.subTest(report=invalid), self.assertRaises(AssertionError):
                VERIFY.verify_updates(self.prefix)

    def test_update_processing_budgets_reject_regression_and_remove_stale_pass(self) -> None:
        path = Path(f"{self.prefix}-memory-2.json")
        output = Path(f"{self.prefix}-update-budget.json")
        report: dict[str, Any] = {"version": 1, "id": 2, "words": [1, 100_000, 5_000, 9, 34]}
        path.write_text(json.dumps(report))
        self.assertEqual(VERIFY.verify_updates(self.prefix), (100_000, 5_000, 9, 34))
        accepted = json.loads(output.read_text())
        self.assertEqual(accepted["frame_limit_us"], 100_000)
        self.assertEqual(accepted["input_limit_us"], 5_000)
        for index, value in ((1, 100_001), (2, 5_001)):
            with self.subTest(index=index):
                invalid = dict(report, words=report["words"].copy())
                invalid["words"][index] = value
                path.write_text(json.dumps(invalid))
                output.write_text(json.dumps(accepted))
                with self.assertRaises(AssertionError):
                    VERIFY.verify_updates(self.prefix)
                self.assertFalse(output.exists())
        output.write_text(json.dumps(accepted))
        path.unlink()
        with self.assertRaises(FileNotFoundError):
            VERIFY.verify_updates(self.prefix)
        self.assertFalse(output.exists())


if __name__ == "__main__":
    unittest.main()
