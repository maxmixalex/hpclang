from __future__ import annotations

import json
import struct
import tempfile
import unittest
import zlib
from pathlib import Path
from types import SimpleNamespace
from typing import cast
from unittest.mock import patch

from test_support import load_module

ROOT = Path(__file__).resolve().parents[2]
VERIFY = load_module("recovery_verify", ROOT / "tests/e2e/port-recovery/recovery_verify.py")


class LiveTlsTests(unittest.TestCase):
    def test_live_cells_must_match_even_when_diagnostics_are_intact(self) -> None:
        image = bytes(16) + struct.pack("<2I", 0x12345679, 22)
        symbols = {"__tls_base": 16, "__tls_end": 24, "tls_probe": 0, "errno": 4}
        diagnostics = tuple([0] * 20 + [0xFFFFFFFF, 22, 0x08000014, 0x12345678, 0x12345679])
        VERIFY.verify_tls(image, symbols, 0x08000000, diagnostics)
        for offset in (16, 20):
            changed = bytearray(image)
            changed[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, "corrupted"):
                VERIFY.verify_tls(changed, symbols, 0x08000000, diagnostics)
        moved = list(diagnostics)
        moved[22] -= 4  # Still inside TLS, but it names the other cell.
        with self.assertRaisesRegex(ValueError, "owned TLS cell"):
            VERIFY.verify_tls(image, symbols, 0x08000000, tuple(moved))
        for changes in ({"errno": 8}, {"tls_probe": 1}, {"__tls_end": 28}):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                VERIFY.verify_tls(image, symbols | changes, 0x08000000, diagnostics)


class ResetSnapshotTests(unittest.TestCase):
    def test_snapshot_requires_complete_sram_and_reset_cpu_metadata(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            prefix = Path(temporary) / "before-reset"
            ram = bytes(0x80000)
            valid = {"version": 1, "pc": 0x08001000, "cpsr": 0x13, "r0": 1, "bytes": len(ram)}
            prefix.with_suffix(".sram").write_bytes(ram)
            prefix.with_suffix(".json").write_text(json.dumps(valid))
            self.assertEqual(VERIFY.reset_snapshot(prefix), (ram, valid))
            for change in (
                {"version": 2},
                {"r0": 0},
                {"r0": True},
                {"pc": 0x08001002},
                {"pc": 0x100},
                {"cpsr": 0x33},
                {"cpsr": 0x17},
                {"cpsr": 0x1B},
                {"bytes": 0},
                {"extra": 0},
            ):
                prefix.with_suffix(".json").write_text(json.dumps(valid | change))
                with self.subTest(change=change), self.assertRaises(ValueError):
                    VERIFY.reset_snapshot(prefix)
            prefix.with_suffix(".json").write_text(json.dumps(valid))
            prefix.with_suffix(".sram").write_bytes(ram[:-1])
            with self.assertRaisesRegex(ValueError, "Incomplete"):
                VERIFY.reset_snapshot(prefix)


class InstalledRecoveryTests(unittest.TestCase):
    def setUp(self) -> None:
        pack = load_module("recovery_package", ROOT / "tools/package-recovery.py")
        self.package = pack.configuration_library(
            pack.package(bytes(range(8)), 64, model="hp50g"), 1701
        )
        self.flash = bytearray(b"\xff" * 0x200000)
        for bank in range(0x140000, 0x200000, 0x20000):
            identity = 0xF0 + ((bank // 0x20000 - 2) << 8)
            self.flash[bank + 0x100 : bank + 0x105] = identity.to_bytes(5, "little")
        self.slot = 0x1E0105
        self.size = self.install(self.slot)
        title = int(VERIFY.nibbles(self.package[8:])[10:12][::-1], 16)
        self.catalog = {
            0x8611D: 1,
            0x86120: 1701,
            0x86123: 0x40000 + 2 * ((self.slot + 4) & 0x1FFFF) + 14 + 2 * title,
            0x86128: 13,
        }
        self.catalog.update({0x26BBB + 7 * i: i for i in range(16)})

    def install(self, slot: int) -> int:
        body = self.package[8:]
        size = (4 + len(body) + 3) & ~3
        self.flash[slot : slot + 4] = b"\x53" + ((size * 2 - 2) | 0x100000).to_bytes(3, "little")
        self.flash[slot + 4 : slot + 4 + len(body)] = body
        return size

    def verify(self, target: int | None = 0x140000) -> tuple[int, int]:
        return cast(
            tuple[int, int],
            VERIFY.installed_recovery(
                bytes(self.flash),
                self.package,
                1701,
                target,
                read=lambda address, count=5: self.catalog[address],
            ),
        )

    def test_exact_live_installation(self) -> None:
        self.assertEqual(self.verify(), (self.slot, self.size))

    def test_read_only_installation_has_no_erase_target(self) -> None:
        self.assertEqual(self.verify(None), (self.slot, self.size))
        with self.assertRaisesRegex(ValueError, "overlaps"):
            self.verify(0x1E0000)

    def test_deleted_copy_is_not_installation(self) -> None:
        self.flash[self.slot] = 0
        with self.assertRaisesRegex(ValueError, "exactly one live"):
            self.verify()

    def test_duplicate_live_identity(self) -> None:
        self.install(0x1C0105)
        with self.assertRaisesRegex(ValueError, "exactly one live"):
            self.verify()

    def test_same_id_with_changed_code_is_rejected(self) -> None:
        self.flash[self.slot + 4 + len(self.package[8:]) - 5] ^= 1
        with self.assertRaisesRegex(ValueError, "differs from package"):
            self.verify()

    def test_matching_payload_inside_tombstone_is_not_installation(self) -> None:
        self.flash[self.slot] = 0
        self.install(self.slot + self.size + 4)
        # A larger deleted allocation encloses the apparent live header.
        size = self.size * 2 + 4
        self.flash[self.slot + 1 : self.slot + 4] = (size * 2 - 2).to_bytes(3, "little")
        with self.assertRaisesRegex(ValueError, "exactly one live"):
            self.verify()

    def test_target_must_preserve_entire_recovery_allocation(self) -> None:
        with self.assertRaisesRegex(ValueError, "overlaps"):
            self.verify(0x1E0000)

    def test_bad_bank_identity_and_tail_fail_closed(self) -> None:
        self.flash[0x180100] ^= 1
        with self.assertRaisesRegex(ValueError, "bank identity"):
            self.verify()
        self.flash[0x180100] ^= 1
        self.flash[self.slot + self.size + 1] = 0
        with self.assertRaisesRegex(ValueError, "bank tail"):
            self.verify()

    def test_corrupt_expected_package_is_rejected(self) -> None:
        damaged = bytearray(self.package)
        damaged[-2] ^= 1
        self.package = bytes(damaged)
        with self.assertRaisesRegex(ValueError, "CRC"):
            self.verify()

    def test_wrong_catalog_object_or_bank_is_rejected(self) -> None:
        self.catalog[0x86123] += 1
        with self.assertRaisesRegex(ValueError, "another object"):
            self.verify()
        self.catalog[0x86123] -= 1
        self.catalog[0x86128] = 12
        with self.assertRaisesRegex(ValueError, "another Flash bank"):
            self.verify()

    def test_duplicate_catalog_binding_is_rejected(self) -> None:
        self.catalog.update({0x8611D: 2, 0x86130: 1701})
        with self.assertRaisesRegex(ValueError, "one recovery catalog"):
            self.verify()


class ExecutedImageTests(unittest.TestCase):
    def setUp(self) -> None:
        self.symbols = {"workspace": 64, "__image_end": 9000, "__tls_base": 40, "errno": 4}
        self.image = bytearray(9000)
        self.image[:32] = bytes(range(32))
        struct.pack_into("<I", self.image, 64, 0x48505046)
        self.address = 0x08001000
        struct.pack_into("<I", self.image, 64 + 8272 + 22 * 4, self.address + 44)

    def ram(self, offset: int) -> bytes:
        packed = "0" * offset + VERIFY.nibbles(self.image)
        packed += "0" * (40000 - len(packed))
        return bytes(int(packed[i : i + 2][::-1], 16) for i in range(0, len(packed), 2))

    def test_unmoved_image_keeps_strict_alignment(self) -> None:
        image, offset, address = VERIFY.executed_image(self.ram(8192), self.image, self.symbols)
        self.assertEqual((image, offset, address), (self.image, 8192, self.address))
        with self.assertRaisesRegex(ValueError, "alignment"):
            VERIFY.executed_image(self.ram(8193), self.image, self.symbols)

    def test_gc_move_preserves_original_execution_address(self) -> None:
        for offset in (8193, 10000):
            image, actual, address = VERIFY.executed_image(
                self.ram(offset), self.image, self.symbols, relocated=True
            )
            self.assertEqual((image, actual, address), (self.image, offset, self.address))

    def test_invalid_original_address_is_rejected(self) -> None:
        for address in (0x08001001, 0x07FFFFF8, 0x08004FF8):
            struct.pack_into("<I", self.image, 64 + 8272 + 22 * 4, address + 44)
            with self.assertRaisesRegex(ValueError, "Original.*bounds/alignment"):
                VERIFY.executed_image(self.ram(8193), self.image, self.symbols, relocated=True)

    def test_duplicate_and_truncated_images_are_rejected(self) -> None:
        ram = self.ram(8193)
        with self.assertRaisesRegex(ValueError, "ambiguous"):
            VERIFY.executed_image(ram + ram, self.image, self.symbols, relocated=True)
        with self.assertRaisesRegex(ValueError, "bounds"):
            VERIFY.executed_image(ram[:5000], self.image, self.symbols, relocated=True)


class HomeStringTests(unittest.TestCase):
    def setUp(self) -> None:
        self.memory = bytearray(0x100000)
        self.home, self.item = 0x90000, 0x90100
        self.put(0x80711, self.home)
        self.put(self.home, 0x2A96)
        self.put(self.home + 8, self.item - self.home - 8)
        self.put(self.item, 7, 2)
        for i, value in enumerate(b"HPCKEEP"):
            self.put(self.item + 2 + 2 * i, value, 2)
        self.obj = self.item + 18
        self.put(self.obj, 0x2A2C)
        self.put(self.obj + 5, 5 + 2 * len(b"kept"))
        for i, value in enumerate(b"kept"):
            self.put(self.obj + 10 + 2 * i, value, 2)

    def put(self, address: int, value: int, width: int = 5) -> None:
        for i in range(width):
            self.memory[address + i] = (value >> (4 * i)) & 15

    def read(self, address: int, width: int = 5) -> int:
        if not 0 <= address <= len(self.memory) - width:
            raise ValueError("Test read outside Saturn memory")
        return sum(self.memory[address + i] << (4 * i) for i in range(width))

    def test_value_and_changed_value_are_observed(self) -> None:
        self.assertEqual(VERIFY.home_string(self.read, b"HPCKEEP"), b"kept")
        self.put(self.obj + 10, ord("x"), 2)
        self.assertEqual(VERIFY.home_string(self.read, b"HPCKEEP"), b"xept")

    def test_missing_or_wrong_type_cannot_pass_as_empty(self) -> None:
        with self.assertRaisesRegex(ValueError, "missing"):
            VERIFY.home_string(self.read, b"ABSENT")
        self.put(self.obj, 0x2D9D)
        with self.assertRaisesRegex(ValueError, "not a string"):
            VERIFY.home_string(self.read, b"HPCKEEP")

    def test_malformed_string_extent_is_rejected(self) -> None:
        for extent in (4, 6, 0xFFFFF):
            self.put(self.obj + 5, extent)
            with self.assertRaisesRegex(ValueError, "extent"):
                VERIFY.home_string(self.read, b"HPCKEEP")

    def test_real_array_shape_and_every_element_are_verified(self) -> None:
        count = 3
        self.memory[self.obj : self.obj + 25 + 16 * count] = bytes(25 + 16 * count)
        for i, value in enumerate((0x29E8, 20 + 16 * count, 0x2933, 1, count)):
            self.put(self.obj + 5 * i, value)
        VERIFY.verify_zero_real_array(self.read, b"HPCKEEP", count)
        for offset in range(25 + 16 * count):
            saved = self.memory[self.obj + offset]
            self.memory[self.obj + offset] ^= 1
            with self.assertRaises(ValueError):
                VERIFY.verify_zero_real_array(self.read, b"HPCKEEP", count)
            self.memory[self.obj + offset] = saved
        for invalid in (0, -1, 0x100000):
            with self.assertRaises(ValueError):
                VERIFY.verify_zero_real_array(self.read, b"HPCKEEP", invalid)


class RecoveryFixture(unittest.TestCase):
    def setUp(self) -> None:
        self.slot, self.target = 0x160105, 0x140000
        self.record = bytearray(4124)
        self.record[:4] = bytes.fromhex("7e362030")
        self.record[4:12] = b"HPCSECT1"
        struct.pack_into("<3I", self.record, 12, self.slot, self.target, 4096)
        self.record[24:4120] = bytes(range(256)) * 16
        struct.pack_into("<I", self.record, 4120, zlib.crc32(self.record[1:4120]))
        self.before = bytearray(b"\xff" * 0x200000)
        self.before[self.slot : self.slot + 4124] = self.record
        self.after = self.before.copy()
        self.after[self.target : self.target + 4096] = self.record[24:4120]


class RecoveryVerifierTests(RecoveryFixture):
    def test_replay_and_already_restored(self) -> None:
        record, repeated = VERIFY.verify_flash(self.before, self.after, self.slot, self.target)
        self.assertEqual(record, self.record)
        self.assertFalse(repeated)
        _, repeated = VERIFY.verify_flash(self.after, self.after, self.slot, self.target)
        self.assertTrue(repeated)

    def test_collateral_write_and_incomplete_replay_fail(self) -> None:
        for address in (
            0,
            self.target - 1,
            self.target,
            self.target + 4095,
            self.target + 4096,
            self.slot,
            self.slot + 4123,
            0x1FFFFF,
        ):
            with self.subTest(address=address):
                changed = self.after.copy()
                changed[address] ^= 1
                with self.assertRaises(ValueError):
                    VERIFY.verify_flash(self.before, changed, self.slot, self.target)

    def test_retirement_and_interrupted_status(self) -> None:
        retired = self.after.copy()
        retired[self.slot] = 0
        record, restored = VERIFY.verify_flash(
            self.before, retired, self.slot, self.target, retire=True
        )
        self.assertEqual(record, self.record)
        self.assertFalse(restored)
        for status in range(256):
            before = self.after.copy()
            before[self.slot] = status
            with self.subTest(status=status):
                if status and status & 0x7E == status:
                    record, restored = VERIFY.verify_flash(
                        before, retired, self.slot, self.target, retire=True
                    )
                    self.assertEqual(record, self.record)
                    self.assertTrue(restored)
                else:
                    with self.assertRaises(ValueError):
                        VERIFY.verify_flash(before, retired, self.slot, self.target, retire=True)

    def test_retirement_preserves_neighbor_and_requires_target(self) -> None:
        retired = self.after.copy()
        retired[self.slot] = 0
        for address in (self.slot - 1, self.slot, self.slot + 1, self.target, self.target + 4096):
            changed = retired.copy()
            changed[address] ^= 1
            with self.subTest(address=address), self.assertRaises(ValueError):
                VERIFY.verify_flash(self.before, changed, self.slot, self.target, retire=True)
        partial = self.before.copy()
        partial[self.slot] = 0x3E
        with self.assertRaises(ValueError):
            VERIFY.verify_flash(partial, retired, self.slot, self.target, retire=True)

    def test_clean_invocation_keeps_retired_transaction(self) -> None:
        retired = self.after.copy()
        retired[self.slot] = 0
        self.assertEqual(
            VERIFY.verify_retired(retired, retired, self.slot, self.target), self.record
        )
        for address in (0, self.slot - 1, self.slot, self.slot + 1, self.target, 0x1FFFFF):
            changed = retired.copy()
            changed[address] ^= 1
            with self.subTest(address=address), self.assertRaises(ValueError):
                VERIFY.verify_retired(retired, changed, self.slot, self.target)

    def test_clean_invocation_rejects_stale_or_malformed_evidence(self) -> None:
        retired = self.after.copy()
        retired[self.slot] = 0
        for address in (self.slot, self.slot + 12, self.slot + 24, self.slot + 4120, self.target):
            changed = retired.copy()
            changed[address] ^= 1
            with self.subTest(address=address), self.assertRaises(ValueError):
                VERIFY.verify_retired(changed, changed, self.slot, self.target)
        with self.assertRaises(ValueError):
            VERIFY.verify_retired(retired[:-1], retired[:-1], self.slot, self.target)
        with self.assertRaises(ValueError):
            VERIFY.verify_retired(retired, retired, -1, self.target)

    def test_corrupt_journal_is_not_accepted_as_an_oracle(self) -> None:
        for offset in (0, 1, 3, 4, 12, 16, 20, 24, 4119, 4120):
            with self.subTest(offset=offset):
                before, after = self.before.copy(), self.after.copy()
                before[self.slot + offset] ^= 1
                after[self.slot + offset] ^= 1
                with self.assertRaises(ValueError):
                    VERIFY.verify_flash(before, after, self.slot, self.target)

    def test_truncated_state_and_bad_geometry_fail(self) -> None:
        for before, after, slot, target in (
            (self.before[:-1], self.after, self.slot, self.target),
            (self.before, self.after[:-1], self.slot, self.target),
            (self.before, self.after, self.slot, 0x140001),
            (self.before, self.after, self.target, self.target),
            (self.before, self.after, -1, self.target),
        ):
            with self.assertRaises(ValueError):
                VERIFY.verify_flash(before, after, slot, target)


class RecoveryBindingTests(RecoveryFixture):
    def setUp(self) -> None:
        super().setUp()
        self.root = self.slot + 4124
        binding = bytearray.fromhex("7e3e0040") + b"HPCAUTH1"
        binding += struct.pack(
            "<4I", self.root, self.slot, self.target, int.from_bytes(self.record[-4:], "little")
        )
        binding += struct.pack("<I", zlib.crc32(binding[1:]))
        self.before[self.root : self.root + 32] = binding
        self.after[self.root : self.root + 32] = binding
        self.after[self.root] = self.after[self.slot] = 0

    def test_exact_closure_and_later_noop(self) -> None:
        VERIFY.verify_flash(
            self.before, self.after, self.slot, self.target, retire=True, authority_slot=self.root
        )
        VERIFY.verify_retired(
            self.after, self.after, self.slot, self.target, authority_slot=self.root
        )

    def test_missing_closure_and_unrelated_changes_fail(self) -> None:
        for offset in (self.root, self.root + 1, self.root + 31, self.root + 32):
            changed = self.after.copy()
            changed[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                VERIFY.verify_flash(
                    self.before,
                    changed,
                    self.slot,
                    self.target,
                    retire=True,
                    authority_slot=self.root,
                )
        unclosed = self.after.copy()
        unclosed[self.root] = 0x7E
        with self.assertRaises(ValueError):
            VERIFY.verify_retired(
                unclosed, unclosed, self.slot, self.target, authority_slot=self.root
            )

    def test_corrupt_binding_is_not_a_valid_oracle(self) -> None:
        for offset in range(32):
            changed = self.before.copy()
            changed[self.root + offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                VERIFY.verify_flash(
                    changed,
                    self.after,
                    self.slot,
                    self.target,
                    retire=True,
                    authority_slot=self.root,
                )


class RecoveryPowerCutTests(RecoveryFixture):
    def setUp(self) -> None:
        super().setUp()
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        self.paths = [root / name for name in ("before", "after", "log")]

    def check(
        self,
        before: bytes | bytearray,
        after: bytes | bytearray,
        event: str,
        cut: tuple[int, int, int],
    ) -> bool:
        self.paths[0].write_bytes(before)
        self.paths[1].write_bytes(after)
        self.paths[2].write_text(event)
        return cast(bool, VERIFY.verify_power_cut(*self.paths, self.slot, self.target, cut))

    def test_retirement_cut_preserves_target_and_neighbor(self) -> None:
        before = self.after.copy()
        before[self.slot - 1] = 0x35
        after = before.copy()
        after[self.slot] = 0x6E
        event = (
            f"hpclang-flash-cut operation=1 address={self.slot - 1} bytes=2 "
            "value=53 mask=4096 reads=16\n"
        )
        self.paths[0].write_bytes(before)
        self.paths[1].write_bytes(after)
        self.paths[2].write_text(event)
        VERIFY.verify_retirement_cut(*self.paths, self.slot, self.target, (1, 16, 0x1000))
        for address in (self.slot - 1, self.target, self.slot + 1):
            changed = after.copy()
            changed[address] ^= 1
            self.paths[1].write_bytes(changed)
            with self.subTest(address=address), self.assertRaises(ValueError):
                VERIFY.verify_retirement_cut(*self.paths, self.slot, self.target, (1, 16, 0x1000))
        self.paths[1].write_bytes(after)
        self.paths[2].write_text(event + event)
        with self.assertRaises(ValueError):
            VERIFY.verify_retirement_cut(*self.paths, self.slot, self.target, (1, 16, 0x1000))

    def test_partial_first_program_and_evidence_rejections(self) -> None:
        # First requested word is 0x0100. Completing alternating bits leaves
        # 0xABAA; the identity and every other sector byte remain erased.
        torn = self.before.copy()
        torn[self.target : self.target + 2] = bytes.fromhex("aaab")
        event = f"hpclang-flash-cut operation=2 address={self.target} bytes=2 value=256 mask=21845 reads=16\n"
        self.check(self.before, torn, event, (2, 16, 0x5555))
        for invalid in (
            "",
            event + event,
            event.replace("reads=16", "reads=15"),
            event.replace("value=256", "value=257"),
        ):
            with self.assertRaises(ValueError):
                self.check(self.before, torn, invalid, (2, 16, 0x5555))
        for address in (0, self.target, self.target + 0x100, self.slot, len(torn) - 1):
            changed = torn.copy()
            changed[address] ^= 1
            with self.assertRaises(ValueError):
                self.check(self.before, changed, event, (2, 16, 0x5555))

    def test_partial_erase_preserves_unselected_bits(self) -> None:
        before = self.before.copy()
        before[self.target : self.target + 4096] = b"\x10\x20" * 2048
        after = before.copy()
        after[self.target : self.target + 4096] = b"\x55\x75" * 2048
        event = f"hpclang-flash-cut operation=1 address={self.target} bytes=4096 value=65535 mask=21845 reads=16\n"
        self.check(before, after, event, (1, 16, 0x5555))
        with self.assertRaises(ValueError):
            self.check(before, self.before, event, (1, 16, 0x5555))

    def test_identity_cut_distinguishes_partial_from_completed_write(self) -> None:
        event = f"hpclang-flash-cut operation=2049 address={self.target + 0x100} bytes=2 value=256 mask=65535 reads=16\n"
        self.assertTrue(self.check(self.before, self.after, event, (2049, 16, 65535)))
        torn = self.after.copy()
        torn[self.target + 0x100 : self.target + 0x102] = b"\x00\xff"
        self.assertFalse(
            self.check(self.before, torn, event.replace("mask=65535", "mask=255"), (2049, 16, 255))
        )


class RecoveryInterruptionTests(RecoveryFixture):
    def setUp(self) -> None:
        super().setUp()
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        root = Path(self.temporary.name)
        self.args = SimpleNamespace(
            before=root / "before",
            after=root / "after",
            slot=self.slot,
            target=self.target,
            elf=root / "image.elf",
            binary=root / "image.bin",
            nm="unused",
        )
        self.args.before.mkdir()
        self.args.after.mkdir()
        self.after[self.target + 0x100 : self.target + 0x102] = b"\xff\xff"
        (self.args.before / "flash").write_bytes(self.before)
        (self.args.after / "flash").write_bytes(self.after)
        self.symbols = {
            "workspace": 64,
            "guard_low": 8464,
            "stack_start": 8472,
            "stack_end": 12568,
            "guard_high": 12568,
            "__image_end": 12576,
        }
        self.start = 0x1000
        self.physical = 0x08000000 + self.start
        self.ram = bytearray(0x80000)
        image = bytes(range(64))
        self.args.binary.write_bytes(image)
        self.ram[self.start : self.start + len(image)] = image
        workspace = self.start + self.symbols["workspace"]
        struct.pack_into(
            "<Ii4I",
            self.ram,
            workspace,
            0x48504641,
            1,
            self.slot,
            self.target,
            1,
            self.physical + self.symbols["stack_start"] + 32,
        )
        self.ram[workspace + 24 : workspace + 24 + 4124] = self.record
        self.ram[workspace + 24 + 4124 : workspace + 24 + 8248] = self.record
        struct.pack_into(
            "<2I", self.ram, self.start + self.symbols["guard_low"], 0x13579BDF, 0x2468ACE0
        )
        struct.pack_into(
            "<2I", self.ram, self.start + self.symbols["guard_high"], 0x89ABCDEF, 0xFEDCBA98
        )
        struct.pack_into("<6I", self.ram, workspace + 8272 + 26 * 4, 0, 0xFFFFFFFC, 1, 2047, 0, 0)
        (self.args.after / "sram").write_bytes(self.ram)
        self.write_cpu()
        mock = patch.object(VERIFY, "symbol_offsets", return_value=self.symbols)
        mock.start()
        self.addCleanup(mock.stop)

    def write_cpu(self, *, pc: int | None = None, sp: int | None = None, cpsr: int = 0xD0) -> None:
        pc = self.physical + 16 if pc is None else pc
        sp = self.physical + self.symbols["stack_start"] + 32 if sp is None else sp
        (self.args.after / "state").write_text(
            f"[s3c2410-arm]\nreg-15={pc:#x}\nreg-13={sp:#x}\ncpsr={cpsr:#x}\n"
        )

    def test_owned_interruption_is_accepted(self) -> None:
        VERIFY.verify_interruption(self.args)

    def test_separate_reload_must_match_inspected_journal(self) -> None:
        offset = self.start + self.symbols["workspace"] + 24 + 4124
        self.ram[offset + 24] ^= 1
        (self.args.after / "sram").write_bytes(self.ram)
        with self.assertRaisesRegex(ValueError, "separate journal reload"):
            VERIFY.verify_interruption(self.args)

    def test_early_identity_or_incomplete_body_is_rejected(self) -> None:
        for offset in (0, 0x100, 4095):
            changed = self.after.copy()
            changed[self.target + offset] ^= 1
            (self.args.after / "flash").write_bytes(changed)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                VERIFY.verify_interruption(self.args)

    def test_released_execution_ownership_is_rejected(self) -> None:
        for changes in ({"pc": 0x8428}, {"sp": 0x08000000}, {"cpsr": 0x10}):
            self.write_cpu(**changes)
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                VERIFY.verify_interruption(self.args)

    def test_wrong_result_or_broken_guard_is_rejected(self) -> None:
        for offset in (
            40,
            self.symbols["workspace"],
            self.symbols["guard_low"],
            self.symbols["workspace"] + 8272 + 31 * 4,
        ):
            changed = self.ram.copy()
            changed[self.start + offset] ^= 1
            (self.args.after / "sram").write_bytes(changed)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                VERIFY.verify_interruption(self.args)


class RecoveryRestartTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        root = Path(self.temporary.name)
        self.clean, self.repaired, self.restarted = (
            root / name for name in ("clean", "repaired", "restarted")
        )
        self.catalog: list[tuple[int, ...]] = [(1, 0x12345, 0x20000, 0), (124, 0x67890, 0x22000, 1)]
        for directory in (self.clean, self.repaired, self.restarted):
            directory.mkdir()
            (directory / "flash").write_bytes(b"\xff" * 0x200000)
            self.write_native(directory, self.catalog)

    def write_native(
        self,
        directory: Path,
        catalog: list[tuple[int, ...]],
        *,
        depth: int = 0,
        pc: int = 0x8428,
        cpsr: int = 0x13,
    ) -> None:
        ram = bytearray(0x80000)
        # A contiguous native main-RAM read map, independently populated with
        # the HOME prologue, empty stack and catalog records used by the oracle.
        for page in range(128):
            struct.pack_into("<I", ram, page * 4, 0x08000000 + page * 2048)

        def write(address: int, value: int, width: int = 5) -> None:
            for i in range(width):
                offset, half = divmod(address + i - 0x80000, 2)
                shift = half * 4
                ram[offset] = (ram[offset] & ~(15 << shift)) | (((value >> (i * 4)) & 15) << shift)

        write(0x80711, 0x90000)
        write(0x90000, 0x2A96)
        write(0x806F8, 0x94000)
        write(0x806FD, 0x94000 + 5 * (depth + 1))
        write(0x8611D, len(catalog), 3)
        for index, record in enumerate(catalog):
            for value, (offset, width) in zip(
                record, ((0, 3), (3, 5), (8, 5), (13, 3)), strict=False
            ):
                write(0x86120 + 16 * index + offset, value, width)
        (directory / "sram").write_bytes(ram)
        (directory / "state").write_text(f"[s3c2410-arm]\nreg-15={pc:#x}\ncpsr={cpsr:#x}\n")

    def test_native_catalog_reordering_is_allowed(self) -> None:
        self.write_native(self.restarted, self.catalog[::-1])
        self.assertEqual(VERIFY.verify_restart(self.clean, self.repaired, self.restarted), 2)

    def test_missing_library_or_changed_binding_switch_flags_are_rejected(self) -> None:
        variants = [self.catalog[:1]]
        for field in range(4):
            altered = list(self.catalog[1])
            altered[field] ^= 1
            variants.append([self.catalog[0], tuple(altered)])
        for catalog in variants:
            with self.subTest(catalog=catalog):
                self.write_native(self.restarted, catalog)
                with self.assertRaisesRegex(ValueError, "original native library catalog"):
                    VERIFY.verify_restart(self.clean, self.repaired, self.restarted)

    def test_flash_change_is_rejected(self) -> None:
        changed = bytearray((self.restarted / "flash").read_bytes())
        changed[0x160105] = 0
        (self.restarted / "flash").write_bytes(changed)
        with self.assertRaisesRegex(ValueError, "reset changed Flash"):
            VERIFY.verify_restart(self.clean, self.repaired, self.restarted)

    def test_unfinished_return_and_nonempty_stack_are_rejected(self) -> None:
        for depth, pc in ((0, 0x08010000), (1, 0x8428)):
            with self.subTest(depth=depth, pc=pc):
                self.write_native(self.restarted, self.catalog, depth=depth, pc=pc)
                with self.assertRaises(ValueError):
                    VERIFY.verify_restart(self.clean, self.repaired, self.restarted)

    def test_rom_exception_handlers_are_not_successful_stock_return(self) -> None:
        # Native failed-startup witnesses can sit inside ROM at 0x140 in abort
        # mode. A ROM-range PC and intact catalog are insufficient evidence.
        for pc in (0x0C, 0x140, 0x8428):
            for cpsr in (0x17, 0x197, 0x1B, 0x600000DB):
                with self.subTest(pc=pc, cpsr=cpsr):
                    self.write_native(self.restarted, self.catalog, pc=pc, cpsr=cpsr)
                    with self.assertRaisesRegex(ValueError, "abort/undefined"):
                        VERIFY.verify_restart(self.clean, self.repaired, self.restarted)

    def test_normal_rom_modes_and_condition_flags_are_allowed(self) -> None:
        for cpsr in (0x10, 0x11, 0x12, 0x13, 0x1F, 0xA00000D3):
            with self.subTest(cpsr=cpsr):
                self.write_native(self.restarted, self.catalog, cpsr=cpsr)
                self.assertEqual(
                    VERIFY.verify_restart(self.clean, self.repaired, self.restarted), 2
                )


if __name__ == "__main__":
    unittest.main()
