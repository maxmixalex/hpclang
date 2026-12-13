"""Run controlled direct-call continuations through the standard Stock launcher."""

from __future__ import annotations

import json
import struct
from bisect import insort
from collections.abc import Callable
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from types import SimpleNamespace
from typing import Any

from fixtures import word
from recovery_verify import home_object, home_string, require_stock_pc

CASES = {
    "native": b"",
    "native-new-message": b"",
    "native-port0-attach": b"\5",
    "native-port1-user": b"",
    "native-port1-user-attach": b"\5",
    "native-port1-message": b"",
    "native-port1-attach": b"\5",
    "native-missing-message": b"\0",
    "native-remove": b"\0",
    "native-port1-remove": b"\0",
    "native-detach": b"\1",
    "native-reattach": b"\2",
    "native-cache": b"\3",
    "native-cache-lookup": b"\4",
    "native-cache-message": b"\4",
    "gosub": bytes([0x27, 0, 0x10, 0x10]),
    "gosub-rtnsxm": bytes([0x27, 0, 0x10, 0x00]),
    "gosub-rtnnc": bytes([0x37, 0, 0x05, 0, 0x03]),
    "gosubl": bytes([0xE8, 2, 0, 0x10, 0x10]),
    "gosbvl": bytes([0xF8, 0, 0, 0, 1, 1]),
}
MARKER = 0xC173A


def catalog_records(read: Callable[..., int]) -> list[tuple[int, ...]]:
    return [
        tuple(
            read(0x86120 + 16 * i + offset, width)
            for offset, width in ((0, 3), (3, 5), (8, 5), (13, 3))
        )
        for i in range(read(0x8611D, 3))
    ]


def attachment_records(read: Callable[..., int]) -> list[tuple[int, ...]]:
    home = read(0x80711)
    if not 0x80000 <= home <= 0xFFFF8 or read(home) != 0x2A96:
        raise ValueError("Invalid native HOME")
    count = read(home + 5, 3)
    if count > (0x100000 - home - 8) // 13:
        raise ValueError("Invalid native attachment extent")
    return [
        tuple(read(home + 8 + 13 * i + offset, width) for offset, width in ((0, 3), (3, 5), (8, 5)))
        for i in range(count)
    ]


def library_bindings(
    read_port: Callable[..., int], start: int, end: int, at: int, selector: int, number: int
) -> list[tuple[int, ...]]:
    matches: list[tuple[int, ...]] = []
    while start <= at <= end - 5:
        prologue = read_port(at)
        if not prologue:
            break
        span = 5 + read_port(at + 5)
        if prologue not in (0x2B40, 0x2B62) or span < 24 or at + span > end:
            raise ValueError("Invalid native RAM port object")
        if prologue == 0x2B40:
            length = read_port(at + 10, 2)
            binding = at + 14 + 2 * length
            if span < 41 + 2 * length or read_port(binding - 2, 2) != length:
                raise ValueError("Invalid native library title")
            if read_port(binding, 3) == number:
                matches.append((number, binding, selector, 0))
        at += span
    else:
        raise ValueError("Missing native RAM port terminator")
    return matches


def port1_word(bank: bytes | bytearray, address: int, width: int = 5) -> int:
    offset = address - 0x40000
    if offset < 0 or offset + width > len(bank) * 2:
        raise ValueError("Port 1 address outside the captured ERAM")
    return sum(
        ((bank[i // 2] >> (4 * (i % 2))) & 15) << (4 * n)
        for n, i in enumerate(range(offset, offset + width))
    )


def verify_bindings(
    before: list[tuple[int, ...]],
    read: Callable[..., int],
    *,
    removed: bool = False,
    bank: bytes | bytearray | None = None,
    selector: int = 0,
    number: int = 123,
) -> None:
    records = catalog_records(read)
    if [record for record in records if record[0] != number] != before:
        raise ValueError("Native call changed an existing catalog binding")
    matches = library_bindings(read, 0x80000, 0x100000, read(0x80716), 0, number)
    if bank is not None:
        if matches:
            raise ValueError("Port 1 lookup fixture also present in Port 0")

        def read_bank(address: int, width: int = 5) -> int:
            return port1_word(bank, address, width)

        matches = library_bindings(read_bank, 0x40000, 0x80000, 0x40000, selector, number)
    expected = [] if removed else matches
    if len(matches) != 1 or [record for record in records if record[0] == number] != expected:
        raise ValueError("Catalog binding does not identify the RAM port fixture")


def package(launcher: bytes, name: str) -> bytes:
    if launcher[:8] != b"HPHP49-C":
        raise ValueError("Expected a native HP49 launcher")
    obj = "".join(word(byte, 2) for byte in launcher[8:])
    if int(obj[:5][::-1], 16) != 0x2A2C or len(obj) != 5 + int(obj[5:10][::-1], 16):
        raise ValueError("Expected one complete launcher string")
    payload = b"HPCSCALL" + CASES[name]
    fixture = word(0x2A2C) + word(5 + 2 * len(payload))
    fixture += "".join(word(byte, 2) for byte in payload)
    program = word(0x2D9D) + fixture + obj + word(0x2E92) + word(275, 3) + word(0, 3)
    program += word(0x2911) + word(MARKER) + word(0x312B)
    program += "0" * (len(program) % 2)
    return b"HPHP49-C" + bytes(
        int(program[i], 16) | int(program[i + 1], 16) << 4 for i in range(0, len(program), 2)
    )


def toolbox_helper_address(
    source: Path, before: Callable[..., int], original_records: list[tuple[int, ...]]
) -> int:
    toolbox = next(row for row in original_records if row[0] == 275)
    helper_address = 0x1596FC
    if toolbox[2] == before(0x26C39):
        # ARMToolbox's native helper is 0x1852 bytes beyond its library ID.
        if not 0x40000 <= toolbox[1] < 0x80000 or toolbox[1] & 1:
            raise ValueError("Unexpected ERAM library header for ARMToolbox")
        offset = 0x20000 + (toolbox[1] - 0x40000) // 2 + 0x1852
        ram = (source / "sram").read_bytes()
        prefix = bytes.fromhex("ff5f2de901a0a0e10c099ae5020510e3")
        if offset + len(prefix) > 0x40000 or ram[offset : offset + len(prefix)] != prefix:
            raise ValueError("Missing ARMToolbox helper in Port 1")
        helper_address = 0x08000000 + offset
    return helper_address


def verify_entry(observation: bytes, stage0: bytes, helper_address: int) -> tuple[int, ...]:
    """Validate the original native entry, independently of simulated returns."""
    if len(observation) != 128:
        raise ValueError("Missing native entry observation")
    words = struct.unpack("<32I", observation)
    if (
        words[0] != 1
        or words[30] != 0x454E5452
        or words[31] != helper_address
        or words[8] != 3
        or words[3] >= 8
        or not 0 < words[4] <= 256
        or words[7] & 1023
        or words[6] & 3
        or words[1] & 3
        or not 0x08000000 <= words[1] <= 0x0807F000
        # The post-ARMSYS RTN, its caller and the RPL stream all belong to
        # the same cached PrRUN command, independently of the stack cursor.
        or not 0x80000 <= words[2] - 627 <= 0x100000 - 1175
        or words[10] != words[2] - 451
        or words[11] != words[2] + 543
        or not 0x08000000 <= words[6] <= 0x0807FFE0
    ):
        raise ValueError("Invalid native entry state")
    if observation[88:120] != stage0[:32]:
        raise ValueError("Native entry does not identify this stage0 image")
    return words


def verify_cache_lookup_program(read: Callable[..., int]) -> str:
    lookup = home_object(read, b"CACHELOOK")
    expected = (
        word(0x2D9D)
        + word(0x389B9)
        + word(0x2E92)
        + word(275, 3)
        + word(0, 3)
        + word(0x389D4)
        + word(0x312B)
    )
    actual = "".join(format(read(lookup + i, 1), "x") for i in range(len(expected)))
    if actual != expected:
        raise ValueError("ROM did not resolve PrRUN to the original Stock program encoding")
    return actual


def verify_cache_message(read: Callable[..., int]) -> bytes:
    message = home_string(read, b"CACHEMSG")
    if message != b"Invalid user RAM block":
        raise ValueError("ROM did not resolve library 275 message one")
    return message


def verify_calls(
    args: SimpleNamespace,
    build: Path,
    source: Path,
    output: Path,
    *,
    transfer: Callable[..., None],
    native_words: Callable[[bytes, bytes], Callable[..., int]],
) -> None:
    original_flash = (source / "flash").read_bytes()
    before = native_words((source / "sram").read_bytes(), original_flash)
    original_ids = [before(0x86120 + 16 * i, 3) for i in range(before(0x8611D, 3))]
    original_records = catalog_records(before)
    original_attachments = attachment_records(before)
    home_ids = [row[0] for row in original_attachments]
    if home_ids != sorted(set(home_ids)):
        raise ValueError("Expected Stock HOME attachments in increasing library number order")
    if sum(record[0] == 275 for record in original_attachments) != 1:
        raise ValueError("Call-root fixture requires one genuine library-275 attachment")
    if 123 in original_ids:
        raise ValueError("Call-root fixture requires an unregistered library 123")

    def verify_one(name: str) -> dict[str, Any]:
        encoding = CASES[name]
        stock_user_attach = name == "native-port1-user"
        sdk_user_attach = name == "native-port1-user-attach"
        user = stock_user_attach or sdk_user_attach
        number = 1023 if user else 123
        banked = name.startswith("native-port1-")
        program = "CALLBANK" if banked else "CALLROOT"
        if user:
            program = "CALLUSER"
            if number in original_ids:
                raise ValueError("User library already registered")
        registered_message = (banked and name != "native-port1-remove") or name in (
            "native-new-message",
            "native-port0-attach",
        )
        if banked and before(0x26C39) != 0x23C21:
            raise ValueError("Unexpected Stock ERAM selector")
        case = output / name
        package_dir = case / "package"
        package_dir.mkdir(parents=True)
        payload = package((build / "launchers" / f"{args.model}.hp").read_bytes(), name)
        (package_dir / "recovery.hp").write_bytes(payload)
        transfer(
            args,
            case / "run",
            source,
            package_dir,
            program,
            remote_commands=[
                "-95 CF HOME CLEAR",
                "\"0\" 1 7 START DUP + NEXT 'ENTRYOBS' STO",
                "\"0\" 1 7 START DUP + NEXT 1 124 SUB 'EXECOBS' STO",
                f"'{program}' RCL",
            ],
        )
        state = case / "run/state"
        # Check the producing run before restarting it for message/cache probes.
        # A saved ARM exception otherwise appears as a later USB/key failure.
        require_stock_pc(state)
        if user:
            registered_ram = (state / "sram").read_bytes()
            registered = native_words(registered_ram, (state / "flash").read_bytes())
            verify_bindings(
                original_records,
                registered,
                bank=registered_ram[0x20000:0x40000],
                selector=before(0x26C39),
                number=number,
            )
            initial_rows = attachment_records(registered)
            if initial_rows != sorted(initial_rows):
                raise ValueError("The SDK did not preserve Stock HOME attachment order")
            user_rows = [row for row in initial_rows if row[0] == number]
            expected_rows = [(number, 0, before(0x806E9) + 16)] if sdk_user_attach else []
            if user_rows != expected_rows:
                raise ValueError("Unexpected user library attachment after the SDK call")
        if registered_message or name == "native-missing-message":
            transfer(
                args,
                case / "message-run",
                state,
                package_dir,
                program,
                installed=True,
                execute=False,
                remote_commands=[
                    f"IFERR #{number:X}01h DOERR THEN ERRM 'NEWMSG' STO END",
                    *(
                        [f"IFERR {number}. ATTACH THEN DROP ERRM ELSE \"OK\" END 'ATTRESULT' STO"]
                        if stock_user_attach or name == "native-port1-message"
                        else []
                    ),
                ],
            )
            state = case / "message-run/state"
            require_stock_pc(state)
        if name in ("native-cache-lookup", "native-cache-message"):
            transfer(
                args,
                case / "lookup-run",
                state,
                package_dir,
                program,
                installed=True,
                execute=False,
                remote_commands=[
                    r"\{171} PrRUN \{187} 'CACHELOOK' STO"
                    if name == "native-cache-lookup"
                    else "IFERR #11301h DOERR THEN ERRM 'CACHEMSG' STO END"
                ],
            )
            state = case / "lookup-run/state"
            require_stock_pc(state)
        flash = (state / "flash").read_bytes()
        if flash != original_flash:
            raise ValueError("Call-root fixture changed Flash")
        read = native_words((state / "sram").read_bytes(), flash)
        observation = home_string(read, b"ENTRYOBS")
        words = verify_entry(
            observation,
            (build / "launchers" / f"{args.model}.bin").read_bytes(),
            toolbox_helper_address(source, before, original_records),
        )
        execution = struct.unpack("<31I", home_string(read, b"EXECOBS"))
        if (
            execution[0:3] != (30, 1, 271)
            or execution[3] != 0x2911
            or execution[4] != 125
            or not 0 < execution[5] <= 1152
            or not execution[6]
            or not execution[7]
            or execution[8] < 256
            or execution[9] != 8
            or execution[10] != words[2]
            or execution[11] != 0x45584543
            or execution[12:15] != (3, 0x806F3, 0xFFFF1)
            or execution[15] != 6
            or execution[16:20] != (3, 1, 0x2900, 7)
            or execution[20:22] != (125, 506)
            or not 0 < execution[22] <= execution[21]
            or execution[23:25] != (32, 2)
            or execution[25:29] != (20, 85, 85, 1)
            or execution[29:31] != (2, 2)
        ):
            raise ValueError("Native execution collection/guard observation is incomplete")
        (case / "entry.json").write_text(
            json.dumps(
                {
                    "version": 1,
                    "before_fixture_rewrites": True,
                    "cpu": words[1],
                    "suspended_pc": words[2],
                    "cursor": words[3],
                    "pool_pages": words[4],
                    "os_block": words[5],
                    "stage0_source": words[6],
                    "rom_helper": words[31],
                    "pool_table": words[7],
                    "hidden_launcher": words[9],
                    "caller": words[10],
                    "saved_ip": words[11],
                    "saved_registers": list(words[12:22]),
                    "stage0_prefix": observation[88:120].hex(),
                    "execution_collection": {
                        "stop": "bounded_after_simulated_store",
                        "steps": execution[2],
                        "pc": execution[3],
                        "address_uses": execution[4],
                        "guards": execution[5],
                        "observations": list(execution[6:10]),
                        "derived_uses": execution[12],
                        "derived_source": execution[13],
                        "final_adjustment": execution[14],
                        "generated_uses": execution[15],
                        "expressions": execution[16],
                        "expression_uses": execution[17],
                        "expression_pc": execution[18],
                        "expression_sources": execution[19],
                        "planned_uses": execution[20],
                        "source_cells": execution[21],
                        "changed_cells": execution[22],
                        "branches": execution[23],
                        "rejected_plans": execution[24],
                        "simulated_stores": execution[25],
                        "stored_sources": execution[26],
                        "verified_shadow_cells": execution[27],
                        "derived_d0_uses": execution[28],
                        "native_saves": execution[29],
                        "scan_reads": execution[30],
                    },
                },
                indent=2,
            )
            + "\n"
        )
        stack = read(0x806F8)
        marker = read(stack)
        if read(marker) != 0x2911 or read(marker + 5) != MARKER:
            raise ValueError("Missing post-call native marker")
        obj = read(stack + 5)
        expected = b"HPCSCALL" + encoding
        if read(obj) != 0x2A2C or read(obj + 5) != 5 + 2 * len(expected):
            raise ValueError("Call fixture object changed")
        actual = bytes(read(obj + 10 + 2 * i, 2) for i in range(len(expected)))
        if name in (
            "native",
            "native-new-message",
            "native-port0-attach",
            "native-port1-user",
            "native-port1-user-attach",
            "native-port1-message",
            "native-port1-attach",
            "native-missing-message",
            "native-remove",
            "native-port1-remove",
            "native-detach",
            "native-reattach",
            "native-cache",
            "native-cache-lookup",
            "native-cache-message",
            "gosub-rtnnc",
        ):
            valid = actual == expected
        elif name == "gosbvl":
            valid = (
                actual[:9] == expected[:9]
                and read(obj + 28) == obj + 35
                and read(obj + 33, 2) in (0x10, 0x20, 0x30)
                and read(obj + 35, 2) == 0x10
                and read(obj + 37, 1) == 0
            )
        else:
            tail = 10 if name in ("gosub", "gosub-rtnsxm") else 11
            valid = (
                actual[:tail] == expected[:tail]
                and actual[tail] in (0x10, 0x20, 0x30)
                and actual[tail + 1 :] == expected[tail + 1 :]
            )
        if not valid:
            raise ValueError("Native call operands/return payload changed")
        ids = [read(0x86120 + 16 * i, 3) for i in range(read(0x8611D, 3))]
        removed = name in (
            "native-remove",
            "native-port1-remove",
            "native-missing-message",
            "native-detach",
            "native-reattach",
            "native-cache",
            "native-cache-lookup",
            "native-cache-message",
        )
        expected_ids = original_ids if removed else sorted([*original_ids, number])
        if ids != expected_ids or len(ids) != len(set(ids)):
            raise ValueError("Native call did not produce the expected catalog")
        if banked:
            bank = (state / "sram").read_bytes()[0x20000:0x40000]
            verify_bindings(
                original_records,
                read,
                bank=bank,
                removed=removed,
                selector=before(0x26C39),
                number=number,
            )
        else:
            verify_bindings(original_records, read, removed=removed)
        expected_attachments = [
            record for record in original_attachments if name != "native-detach" or record[0] != 275
        ]
        if not removed:
            cache_start = 0x86120 + 16 * len(original_ids)
            cache_end = before(0x806E9)

            def relocated(field: int) -> int:
                if not field or field < 0x80000:
                    return field
                if not cache_start <= field <= cache_end - 15:
                    raise ValueError("Fixture HOME field is outside reviewed cache storage")
                return field + 16

            expected_attachments = [
                (number, relocated(first), relocated(second))
                for number, first, second in expected_attachments
            ]
        if name in ("native-cache-lookup", "native-cache-message"):
            original = next(r for r in original_attachments if r[0] == 275)
            current = next(r for r in attachment_records(read) if r[0] == 275)
            bottom = read(0x806E9)
            if current[2] != current[1] + 15:
                raise ValueError("New wrappers must remain adjacent")
            for old, new in zip(original[1:], current[1:], strict=False):
                if new == old or not 0x80000 <= new <= bottom - 15:
                    raise ValueError("Missing newly owned wrapper")
                if (
                    read(new) != 0x2BAA
                    or read(new + 5) != before(old + 5)
                    or read(new + 10) != before(old + 10)
                ):
                    raise ValueError("New wrapper differs from original table/switch identity")
            expected_attachments[expected_attachments.index(original)] = current
            if name == "native-cache-lookup":
                verify_cache_lookup_program(read)
            else:
                verify_cache_message(read)
        if name == "native-port0-attach":
            binding = next(record for record in catalog_records(read) if record[0] == 123)
            if binding[2] or not 0x80000 <= binding[1] < 0x100000:
                raise ValueError("Expected a direct Port 0 catalog binding")
            insort(expected_attachments, (123, 0, binding[1] + 8 + 15))
        if name == "native-port1-attach" or sdk_user_attach:
            wrapper = before(0x806E9) + 16
            header = next(record[1] for record in catalog_records(read) if record[0] == number)
            # Both fixtures have no hash table and a fifteen-nibble message offset.
            if (read(wrapper), read(wrapper + 5), read(wrapper + 10)) != (
                0x2BAA,
                header + 8 + 15,
                before(0x26C39),
            ):
                raise ValueError("HOME message wrapper does not refer to the Port 1 message table")
            insort(expected_attachments, (number, 0, wrapper))
        if (
            name == "native-port1-message"
            and home_string(read, b"ATTRESULT") != b"Bad Argument Value"
        ):
            raise ValueError("Unexpected Stock ATTACH outcome for library 123")
        if user and bank != registered_ram[0x20000:0x40000]:
            raise ValueError("Stock modified the Port 1 library storage")
        if stock_user_attach:
            if home_string(read, b"ATTRESULT") != b"OK":
                raise ValueError("Stock refused the registered Port 1 user library")
            row = next(row for row in attachment_records(read) if row[0] == number)
            header = next(record[1] for record in catalog_records(read) if record[0] == number)
            if (
                row[1]
                or not row[2]
                or (read(row[2]), read(row[2] + 5), read(row[2] + 10))
                != (0x2BAA, header + 8 + 15, before(0x26C39))
            ):
                raise ValueError("Stock did not bind the registered Port 1 message table")
            insort(expected_attachments, row)
        if attachment_records(read) != expected_attachments:
            raise ValueError("Native call did not preserve the expected HOME attachments")
        if registered_message or name == "native-missing-message":
            message = home_string(read, b"NEWMSG")
            if registered_message and message != b"hpclang library message":
                raise ValueError("Newly registered library message was not resolved")
            if name == "native-missing-message" and message == b"hpclang library message":
                raise ValueError("Unregistered library message unexpectedly resolved")
        if user:
            detached = case / "stock-detach"
            transfer(
                args,
                detached,
                state,
                package_dir,
                program,
                installed=True,
                execute=False,
                remote_commands=[
                    f"IFERR {number}. DETACH THEN DROP ERRM ELSE \"OK\" END 'DETRESULT' STO"
                ],
            )
            snapshot = detached / "state"
            require_stock_pc(snapshot)
            ram = (snapshot / "sram").read_bytes()
            flash = (snapshot / "flash").read_bytes()
            after = native_words(ram, flash)
            if home_string(after, b"DETRESULT") != b"OK":
                raise ValueError("Stock refused to detach the Port 1 user library")
            # Stock may report success but leave an out-of-order attachment in HOME.
            detached_rows = attachment_records(after)
            if any(row[0] == number for row in detached_rows):
                raise ValueError("Stock DETACH returned OK but left the user library attached")
            if (
                flash != original_flash
                or ram[0x20000:0x40000] != bank
                or catalog_records(after) != catalog_records(registered)
                or detached_rows != [row for row in initial_rows if row[0] != number]
            ):
                raise ValueError("Stock DETACH did not restore the registration-only state")
        if name == "native-detach":
            binding = next(row for row in original_records if row[0] == 275)
            if binding[2] == before(0x26C39):
                # The launcher can use free ERAM. Compare the occupied library record.
                bank = (source / "sram").read_bytes()[0x20000:0x40000]
                current_bank = (state / "sram").read_bytes()[0x20000:0x40000]
                header = binding[1]
                first = header - 14 - 2 * port1_word(bank, header - 2, 2)
                end = first + 5 + port1_word(bank, first + 5)
                if (
                    port1_word(bank, first) != 0x2B40
                    or port1_word(bank, header, 3) != 275
                    or not (header < end <= 0x80000)
                ):
                    raise ValueError("Unexpected Port 1 library extent for SDK detachment")
                for at in range(first, end):
                    if port1_word(bank, at, 1) != port1_word(current_bank, at, 1):
                        raise ValueError("SDK detachment changed the Port 1 library")
            # The producing run already proved HOME no longer contains library 275.
            restored = case / "stock-reattach"
            transfer(
                args,
                restored,
                state,
                package_dir,
                program,
                installed=True,
                execute=False,
                remote_commands=[
                    "275. ATTACH",
                    r"\{171} PrRUN \{187} 'CACHELOOK' STO",
                ],
            )
            snapshot = restored / "state"
            require_stock_pc(snapshot)
            ram = (snapshot / "sram").read_bytes()
            if (snapshot / "flash").read_bytes() != original_flash:
                raise ValueError("Stock ATTACH changed Flash")
            if ram[0x20000:0x40000] != (state / "sram").read_bytes()[0x20000:0x40000]:
                raise ValueError("Stock ATTACH changed Port 1")
            after = native_words(ram, original_flash)
            original = next(row for row in original_attachments if row[0] == 275)
            if (
                catalog_records(after) != original_records
                or attachment_records(after) != original_attachments
            ):
                raise ValueError("Stock ATTACH did not restore the original library binding")
            for wrapper in original[1:]:
                if before(wrapper) != 0x2BAA or any(
                    after(wrapper + offset) != before(wrapper + offset) for offset in (0, 5, 10)
                ):
                    raise ValueError("Stock ATTACH changed a library wrapper")
            verify_cache_lookup_program(after)
        result = {
            "case": name,
            "returned": True,
            "flash_unchanged": True,
            "rewritten_return": name
            not in (
                "native",
                "native-new-message",
                "native-port0-attach",
                "native-port1-user",
                "native-port1-user-attach",
                "native-port1-message",
                "native-port1-attach",
                "native-missing-message",
                "native-remove",
                "native-port1-remove",
                "native-detach",
                "native-reattach",
                "native-cache",
                "native-cache-lookup",
                "native-cache-message",
            ),
            "catalog_removed": removed,
            "new_library_message": registered_message,
            "missing_library_message": name == "native-missing-message",
            "home_detached": name == "native-detach",
            "stock_attached_user_library": stock_user_attach,
            "sdk_attached_user_library": sdk_user_attach,
            "stock_detached_user_library": user,
            "stock_reattached": name == "native-detach",
            "cache_roundtrip": name == "native-cache",
            "cache_lookup": name == "native-cache-lookup",
            "cache_message": name == "native-cache-message",
            "home_reattached": name
            in (
                "native-reattach",
                "native-cache",
                "native-cache-lookup",
                "native-cache-message",
            ),
        }
        print(f"PASS: {args.model}: native {name} roots and catalog checks", flush=True)
        return result

    # Each case copies the same read-only Stock baseline and owns a separate
    # emulator, USB pair and result directory. Keep relaunches within a case
    # serial. Collect in declaration order so the evidence stays reproducible.
    executor = ThreadPoolExecutor(max_workers=3)
    try:
        results = list(executor.map(verify_one, CASES))
    finally:
        executor.shutdown(wait=True, cancel_futures=True)
    (output / "result.json").write_text(json.dumps(results, indent=2) + "\n")
