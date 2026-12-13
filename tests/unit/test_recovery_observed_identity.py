from __future__ import annotations

import hashlib
import sys
import unittest
from pathlib import Path

from test_support import load_module

SOURCE = Path(__file__).resolve().parents[1] / "e2e/port-recovery"
sys.path.insert(0, str(SOURCE))
RESERVATION = load_module("reservation_verify", SOURCE / "reservation.py")
changed_library_title = RESERVATION.changed_library_title


def unpack(data: bytes | bytearray) -> list[int]:
    return [nibble for byte in data for nibble in (byte & 15, byte >> 4)]


def packed(values: list[int]) -> bytes:
    values = list(values)
    if len(values) % 2:
        values.append(0)
    return bytes(values[i] | values[i + 1] << 4 for i in range(0, len(values), 2))


class ObservedIdentityTests(unittest.TestCase):
    def setUp(self) -> None:
        self.make_library(RESERVATION.LIBRARY_ID)

    def make_library(self, library_id: int) -> None:
        self.pack = RESERVATION.packager()
        image = bytes.fromhex("1eff2fe1") + bytes(12) + b"HPCBIND1" + bytes(8)
        image += b"HPCROOT1" + bytes(40)
        empty = self.pack.immediate(0x2D9D) + self.pack.immediate(0x312B)
        configuration = (
            self.pack.immediate(0x2D9D)
            + self.pack.immediate(0x389B9)
            + self.pack.immediate(0x389D4)
            + self.pack.immediate(0x312B)
        )
        program = self.pack._recovery_program(
            self.pack.package(image, len(image), model="hp50g", fresh_copy=True)
        )
        self.library = self.pack._configuration_library(
            configuration, library_id, (empty,) * 6 + (program,)
        )
        layout = self.pack.recovery_layout(
            self.library, (("admission", 6, image, 16, True),), identity_offset=32
        )
        self.position = layout["identity_object_nibble"]
        self.library = self.pack.seal_recovery_identity(self.library, self.position)

    def check_identity(self, library: bytes) -> bytes:
        data = unpack(library[8:])
        span = 5 + sum(data[5 + i] << (4 * i) for i in range(5))
        descriptor = packed(data[self.position : self.position + 96])
        self.assertEqual(descriptor[:8], b"HPCROOT1")
        self.assertEqual(int.from_bytes(descriptor[8:12], "little"), span)
        self.assertEqual(int.from_bytes(descriptor[12:16], "little"), self.position)
        canonical = data[:span]
        canonical[self.position + 32 : self.position + 96] = [0] * 64
        canonical[-4:] = [0] * 4
        self.assertEqual(hashlib.sha256(packed(canonical)).digest(), descriptor[16:])
        crc = 0
        for nibble in data[5 : span - 4]:
            for bit in range(4):
                carry = (crc ^ (nibble >> bit)) & 1
                crc >>= 1
                if carry:
                    crc ^= 0x8408
        self.assertEqual(sum(data[span - 4 + i] << (4 * i) for i in range(4)), crc)
        return descriptor

    def test_marker_is_included_in_identity_and_native_crc(self) -> None:
        original = self.check_identity(self.library)
        observed = RESERVATION.observed_library(
            self.pack, self.library, identity_nibble=self.position
        )
        changed = self.check_identity(observed)
        self.assertNotEqual(changed[16:], original[16:])
        self.assertGreater(len(observed), len(self.library))
        # All command bytes before the descriptor remain exact. The configuration
        # marker is appended after the commands, without changing their addresses.
        self.assertEqual(
            unpack(observed[8:])[10 : self.position],
            unpack(self.library[8:])[10 : self.position],
        )
        self.assertEqual(
            observed,
            RESERVATION.observed_library(self.pack, self.library, identity_nibble=self.position),
        )

    def test_explicit_ids_preserve_binding_without_global_changes(self) -> None:
        for library_id in (769, 1791, RESERVATION.LIBRARY_ID):
            with self.subTest(library_id=library_id):
                self.make_library(library_id)
                observed = RESERVATION.observed_library(
                    self.pack, self.library, identity_nibble=self.position, library_id=library_id
                )
                self.check_identity(observed)
                data = unpack(observed[8:])
                header = 14 + 2 * (data[10] + 16 * data[11])
                self.assertEqual(sum(data[header + i] << (4 * i) for i in range(3)), library_id)
                wrong_id = 1701 if library_id != 1701 else 769
                with self.assertRaisesRegex(ValueError, "requested binding"):
                    RESERVATION.observed_library(self.pack, self.library, library_id=wrong_id)
        self.assertEqual(RESERVATION.LIBRARY_ID, 1701)

    def test_invalid_id_rejected_before_fixture_creation(self) -> None:
        for library_id in (4, 768, 1792, True, 769.0, "769"):
            with (
                self.subTest(library_id=library_id),
                self.assertRaisesRegex(ValueError, "user-library range"),
            ):
                RESERVATION.run_reservation(
                    None,
                    None,
                    transfer=None,
                    emulator=None,
                    completed=None,
                    verify_busy_reads=None,
                    library_id=library_id,
                )

    def test_wrong_owned_coordinate_is_rejected(self) -> None:
        for position in (0, self.position - 1, self.position + 1, len(self.library) * 2):
            with self.subTest(position=position), self.assertRaises(ValueError):
                RESERVATION.observed_library(self.pack, self.library, identity_nibble=position)

    def test_changed_title_preserves_code_but_has_valid_native_crc(self) -> None:
        altered = changed_library_title(self.library)
        self.assertEqual(len(altered), len(self.library))
        before, after = unpack(self.library[8:]), unpack(altered[8:])
        span = 5 + sum(after[5 + i] << (4 * i) for i in range(5))
        self.assertEqual(before[:12], after[:12])
        self.assertNotEqual(before[12], after[12])
        self.assertEqual(before[13 : span - 4], after[13 : span - 4])
        crc = 0
        for nibble in after[5 : span - 4]:
            crc = (crc >> 4) ^ (((crc ^ nibble) & 15) * 0x1081)
        self.assertEqual(sum(after[span - 4 + i] << (4 * i) for i in range(4)), crc)
        with self.assertRaises(AssertionError):
            self.check_identity(altered)
        damaged = bytearray(self.library)
        damaged[20] ^= 1
        for invalid in (b"", self.library[:-1], bytes(damaged)):
            with self.subTest(invalid=invalid[:12]), self.assertRaises(ValueError):
                changed_library_title(invalid)


if __name__ == "__main__":
    unittest.main()
