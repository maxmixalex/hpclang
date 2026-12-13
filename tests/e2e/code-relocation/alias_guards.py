"""Compose alias selector resolution with mapping-qualified dependency validation."""

from __future__ import annotations

import ctypes as c
from collections.abc import Callable
from typing import Any


def verify_alias_selectors(
    lib: c.CDLL,
    read: Callable[..., int],
    ram: bytes,
    flash: bytes,
    cpu: int,
    banks: list[dict[str, Any]],
    profile: dict[str, int],
) -> tuple[list[dict[str, Any]], list[dict[str, Any]], list[dict[str, Any]]]:
    read_fn = c.CFUNCTYPE(c.c_int, c.c_void_p, c.c_uint32, c.POINTER(c.c_uint8))
    mapped_fn = c.CFUNCTYPE(c.c_int, c.c_void_p, c.c_uint32, c.c_uint32, c.POINTER(c.c_uint8))
    dependency_fn = c.CFUNCTYPE(c.c_int, c.c_void_p, c.c_uint32, c.c_uint8)

    class Reader(c.Structure):
        _fields_ = [("read", read_fn), ("context", c.c_void_p)]

    lib.hpclang_rpl_execution_instruction_preserved.argtypes = [
        c.POINTER(Reader),
        c.POINTER(c.c_uint32),
        c.POINTER(c.c_uint32),
        c.c_uint32,
        c.c_uint32,
        c.POINTER(c.c_uint32),
        dependency_fn,
        c.c_void_p,
    ]

    class MappedReader(c.Structure):
        _fields_ = [("read", mapped_fn), ("context", c.c_void_p)]

    class Program(c.Structure):
        _fields_ = [(name, c.c_uint32) for name in ("selector", "dispatch", "body")]

    class Route(c.Structure):
        _fields_ = [(name, c.c_uint32) for name in ("flags", "io", "ram", "eram", "port")]

    lib.hpclang_rpl_stock_bank_route_capture.argtypes = [
        c.POINTER(Reader),
        c.POINTER(Route),
        dependency_fn,
        c.c_void_p,
    ]
    lib.hpclang_rpl_stock_bank_route_check.argtypes = [c.POINTER(Route), c.c_uint32, c.c_uint32]

    class MapState(c.Structure):
        _fields_ = [("pages", c.c_uint32 * 256), ("owners", c.c_uint8 * 256)]
        _fields_ += [
            (name, c.c_uint32) for name in ("lower", "upper", "overlay_page", "overlay_physical")
        ]

    class Effects(c.Structure):
        _fields_ = [
            ("map", MapState),
            ("sentinel", c.c_uint32),
            ("writes", c.c_uint32 * 256),
            ("cache", c.c_uint32 * 4),
        ]

    lib.hpclang_rpl_bank_effects_capture.argtypes = [
        c.POINTER(Reader),
        c.POINTER(Effects),
        dependency_fn,
        c.c_void_p,
    ]

    class Geometry(c.Structure):
        _fields_ = [("physical", c.c_uint32), ("bytes", c.c_uint32)]

    lib.hpclang_rpl_bank_effects_select.argtypes = [
        c.POINTER(Effects),
        c.POINTER(Geometry),
        c.c_uint32,
        c.c_uint32,
        c.POINTER(Effects),
    ]
    lib.hpclang_rpl_rom_bank_capture_guarded.argtypes = [
        c.POINTER(Reader),
        c.POINTER(Reader),
        c.c_uint32,
        c.c_uint32,
        c.c_uint32,
        c.POINTER(Geometry),
        dependency_fn,
        c.c_void_p,
        dependency_fn,
        c.c_void_p,
    ]

    from rom_profile import Profile

    class Sources(c.Structure):
        _fields_ = [(name, c.POINTER(Reader)) for name in ("saturn", "native", "rom")]
        _fields_ += [("profile", c.POINTER(Profile))]
        _fields_ += [
            (name, c.c_uint32)
            for name in (
                "saturn_mapping",
                "native_mapping",
                "rom_mapping",
                "code_first",
                "code_end",
                "configurations",
            )
        ]

    class Plan(c.Structure):
        _fields_ = [
            ("program", Program),
            ("bank", c.c_uint32),
            ("configuration", c.c_uint32),
            ("geometry", Geometry),
            ("effects", Effects),
        ]

    class Workspace(c.Structure):
        _fields_ = [("prior", Effects), ("banks", Geometry * 16), ("next", Plan)]

    from bank_cpu import Effects as CpuEffects

    class Transition(c.Structure):
        _fields_ = [("mapping", Plan), ("cpu", CpuEffects)]

    class TransitionWorkspace(c.Structure):
        _fields_ = [("planning", Workspace), ("selected", Plan)]

    plan_dependency = c.CFUNCTYPE(c.c_int, c.c_void_p, c.c_uint32, c.c_uint32, c.c_uint8)
    lib.hpclang_rpl_bank_plan_prepare.argtypes = [
        c.POINTER(Sources),
        c.c_uint32,
        c.POINTER(Workspace),
        c.POINTER(Plan),
        plan_dependency,
        c.c_void_p,
    ]
    lib.hpclang_rpl_bank_plan_prepare_p.argtypes = [
        *lib.hpclang_rpl_bank_plan_prepare.argtypes[:2],
        c.c_uint,
        *lib.hpclang_rpl_bank_plan_prepare.argtypes[2:],
    ]
    lib.hpclang_rpl_bank_transition_prepare.argtypes = [
        c.POINTER(Sources),
        c.c_uint32,
        c.c_uint,
        c.POINTER(TransitionWorkspace),
        c.POINTER(Transition),
        plan_dependency,
        c.c_void_p,
    ]
    lib.hpclang_rpl_bank_check_ram_shift.argtypes = [
        c.POINTER(Sources),
        c.c_uint32,
        c.c_uint32,
        c.c_uint32,
        c.POINTER(TransitionWorkspace),
        plan_dependency,
        c.c_void_p,
    ]

    class Guard(c.Structure):
        _fields_ = [(name, c.c_uint32) for name in ("mapping", "field", "expected", "width")]

    class Builder(c.Structure):
        _fields_ = [
            ("guards", c.POINTER(Guard)),
            ("capacity", c.c_uint32),
            ("count", c.c_uint32),
            ("error", c.c_int),
        ]

    lib.hpclang_rpl_flashptr_bank_guarded.argtypes = [
        c.POINTER(Reader),
        *([c.c_uint32] * 3),
        c.POINTER(c.c_uint32),
        dependency_fn,
        c.c_void_p,
    ]
    lib.hpclang_rpl_code_bank_entry_inspect.argtypes = [
        c.POINTER(Reader),
        c.c_uint32,
        c.c_uint32,
        c.c_uint32,
        c.c_uint,
        c.POINTER(Program),
        dependency_fn,
        c.c_void_p,
    ]
    lib.hpclang_rpl_reference_guards_begin.argtypes = [
        c.POINTER(Builder),
        c.POINTER(Guard),
        c.c_uint32,
    ]
    lib.hpclang_rpl_reference_guards_observe.argtypes = [
        c.POINTER(Builder),
        c.c_uint32,
        c.c_uint32,
        c.c_uint8,
    ]
    lib.hpclang_rpl_reference_guards_validate.argtypes = [
        c.POINTER(MappedReader),
        c.POINTER(Guard),
        c.c_uint32,
    ]
    changed: dict[tuple[int, int], int] = {}

    def nibble_impl(_: object, address: int, value: c._Pointer[c.c_uint8]) -> int:
        value[0] = changed.get((1, address), read(address, 1))
        return 1

    nibble = read_fn(nibble_impl)

    def state_value(address: int) -> int:
        return (ram[cpu - 0x08000000 + address // 2] >> (4 * (address & 1))) & 15

    def native_impl(_: object, address: int, value: c._Pointer[c.c_uint8]) -> int:
        value[0] = changed.get((2, address), state_value(address))
        return 1

    native = read_fn(native_impl)

    def rom_value(address: int) -> int:
        return (flash[address // 2] >> (4 * (address & 1))) & 15

    def physical_rom_impl(_: object, address: int, value: c._Pointer[c.c_uint8]) -> int:
        value[0] = changed.get((3, address), rom_value(address))
        return 1

    physical_rom = read_fn(physical_rom_impl)

    def mapped_impl(_: object, mapping: int, address: int, value: c._Pointer[c.c_uint8]) -> int:
        return (
            nibble(None, address, value)
            if mapping == 1
            else native(None, address, value)
            if mapping == 2
            else physical_rom(None, address, value)
            if mapping == 3
            else 0
        )

    mapped = mapped_fn(mapped_impl)

    reader, mapped_reader = Reader(nibble, None), MappedReader(mapped, None)
    rows = []
    # Derive D0 from validated program syntax on every capture. Code and mutable
    # data share one guard set. Interpreter/device identity remains external.

    def verify_selector(switch: int, selector: int, expected: int) -> None:
        guards, builder = (Guard * 1024)(), Builder()
        assert lib.hpclang_rpl_reference_guards_begin(c.byref(builder), guards, 1024) == 0
        observed = []

        def observe_impl(_: object, address: int, value: int) -> int:
            observed.append((1, address))
            return int(
                lib.hpclang_rpl_reference_guards_observe(c.byref(builder), 1, address, value)
            )

        observe = dependency_fn(observe_impl)

        def observe_native_impl(_: object, address: int, value: int) -> int:
            observed.append((2, address))
            return int(
                lib.hpclang_rpl_reference_guards_observe(c.byref(builder), 2, address, value)
            )

        observe_native = dependency_fn(observe_native_impl)

        def observe_rom_impl(_: object, address: int, value: int) -> int:
            observed.append((3, address))
            return int(
                lib.hpclang_rpl_reference_guards_observe(c.byref(builder), 3, address, value)
            )

        observe_rom = dependency_fn(observe_rom_impl)

        bank = c.c_uint32(99)

        def resolve() -> int:
            program = Program()
            result = lib.hpclang_rpl_code_bank_entry_inspect(
                c.byref(reader), 0, 0x40000, switch, 0, c.byref(program), observe, None
            )
            if result:
                return int(result)
            assert program.selector == 0x8605E + selector * 5
            result = lib.hpclang_rpl_flashptr_bank_guarded(
                c.byref(reader), program.selector, 0x860CC, 0, c.byref(bank), observe, None
            )
            if result != 1:
                return int(result)
            effects = Effects()
            result = lib.hpclang_rpl_bank_effects_capture(
                c.byref(Reader(native, None)), c.byref(effects), observe_native, None
            )
            window = effects.map
            if result:
                return int(result)
            for i in range(256):
                assert window.pages[i] == sum(state_value(i * 8 + j) << (4 * j) for j in range(8))
                assert window.owners[i] == ram[cpu - 0x08000000 + 0x808 + i]
            route = Route()
            result = lib.hpclang_rpl_stock_bank_route_capture(
                c.byref(Reader(native, None)), c.byref(route), observe_native, None
            )
            if result:
                return int(result)
            value = sum(
                changed.get((1, program.selector + i), read(program.selector + i, 1)) << (4 * i)
                for i in range(5)
            )
            result = lib.hpclang_rpl_stock_bank_route_check(c.byref(route), program.selector, value)
            if result:
                return int(result)
            geometries = (Geometry * 16)()
            result = lib.hpclang_rpl_rom_bank_capture_guarded(
                c.byref(Reader(physical_rom, None)),
                c.byref(Reader(native, None)),
                profile["geometry_operands"],
                profile["geometry_bases"],
                profile["flash_bytes"],
                geometries,
                observe_rom,
                None,
                observe_native,
                None,
            )
            if result:
                return int(result)
            assert [(g.physical, g.bytes) for g in geometries] == [
                (row["physical"] or 0, row["valid_bytes"]) for row in banks[:16]
            ]
            selected = Effects()
            lower = (value >> 5) & 3
            result = lib.hpclang_rpl_bank_effects_select(
                c.byref(effects), geometries, lower, bank.value, c.byref(selected)
            )
            predicted = selected.map.pages
            if result:
                return int(result)
            if (lower, bank.value) == (window.lower, window.upper):
                assert list(predicted) == list(window.pages)
            else:
                expected_pages = [
                    window.pages[i]
                    if window.owners[i]
                    else banks[bank.value if (i // 64) & 1 else lower]["pages"][i % 64]
                    for i in range(256)
                ]
                if window.overlay_page:
                    expected_pages[window.overlay_page : window.overlay_page + 2] = [
                        window.overlay_physical,
                        window.overlay_physical + 0x800,
                    ]
                assert list(predicted) == expected_pages
            native_reader, rom_reader = Reader(native, None), Reader(physical_rom, None)
            qualified = Profile(**profile)
            sources = Sources(
                c.pointer(reader),
                c.pointer(native_reader),
                c.pointer(rom_reader),
                c.pointer(qualified),
                1,
                2,
                3,
                0,
                0x40000,
                0x860CC,
            )
            workspace, plan = Workspace(), Plan()

            def plan_observe_impl(_: object, mapping: int, address: int, value: int) -> int:
                observed.append((mapping, address))
                return int(
                    lib.hpclang_rpl_reference_guards_observe(
                        c.byref(builder), mapping, address, value
                    )
                )

            plan_observe = plan_dependency(plan_observe_impl)

            assert (
                lib.hpclang_rpl_bank_plan_prepare(
                    c.byref(sources), switch, c.byref(workspace), c.byref(plan), plan_observe, None
                )
                == 0
            )
            assert bytes(plan.program) == bytes(program) and plan.bank == bank.value
            assert plan.configuration == value and bytes(plan.geometry) == bytes(
                geometries[bank.value]
            )
            assert bytes(plan.effects) == bytes(selected)
            for fault_mapping, fault_address in (
                (1, switch),
                (1, program.selector),
                (2, 0xB9C * 2),
                (3, profile["geometry_operands"] * 2),
                (2, 0),
                (2, 0x400 * 2),
                (2, 0x404 * 2),
                (2, 0xC4C * 2),
            ):
                for fault in (-73, 73):

                    def fail_impl(
                        _: object,
                        mapping: int,
                        address: int,
                        value: int,
                        *,
                        fault: int = fault,
                        fault_mapping: int = fault_mapping,
                        fault_address: int = fault_address,
                    ) -> int:
                        return fault if (mapping, address) == (fault_mapping, fault_address) else 0

                    fail = plan_dependency(fail_impl)

                    c.memset(c.byref(plan), 0xA5, c.sizeof(plan))
                    untouched = bytes(plan)
                    status = lib.hpclang_rpl_bank_plan_prepare(
                        c.byref(sources), switch, c.byref(workspace), c.byref(plan), fail, None
                    )
                    assert status < 0 and (status == -73 if fault < 0 else status != 73)
                    assert bytes(plan) == untouched
            # A unique table match alone cannot override the control-bit meaning.
            saved_changes = changed.copy()
            other = 4 if bank.value == 2 else 2
            for i in range(5):
                changed[(1, 0x860CC + bank.value * 5 + i)] = read(0x860CC + other * 5 + i, 1)
                changed[(1, 0x860CC + other * 5 + i)] = read(0x860CC + bank.value * 5 + i, 1)
            accept = plan_dependency(lambda *_: 0)
            assert (
                lib.hpclang_rpl_bank_plan_prepare(
                    c.byref(sources), switch, c.byref(workspace), c.byref(plan), accept, None
                )
                < 0
            )
            assert bytes(plan) == untouched
            changed.clear()
            changed.update(saved_changes)
            sources.native_mapping = sources.saturn_mapping
            assert (
                lib.hpclang_rpl_bank_plan_prepare(
                    c.byref(sources), switch, c.byref(workspace), c.byref(plan), plan_observe, None
                )
                < 0
            )
            assert bytes(plan) == untouched
            return 1

        assert resolve() == 1
        dependencies = sorted(set(observed))
        assert bank.value == expected and len(dependencies) == 5024 and builder.count <= 1024
        assert (
            lib.hpclang_rpl_reference_guards_validate(c.byref(mapped_reader), guards, builder.count)
            == 0
        )
        for mapping, address in dependencies:
            changed[(mapping, address)] = (
                read(address, 1)
                if mapping == 1
                else state_value(address)
                if mapping == 2
                else rom_value(address)
            ) ^ 1
            assert (
                lib.hpclang_rpl_reference_guards_validate(
                    c.byref(mapped_reader), guards, builder.count
                )
                < 0
            )
            changed.clear()
        # A legitimate configuration change must invalidate the old result,
        # then resolve the new unique bank when captured afresh.
        alternate = 4 if expected == 2 else 2
        field = 0x8605E + selector * 5
        for i in range(5):
            changed[(1, field + i)] = read(0x860CC + alternate * 5 + i, 1)
        assert (
            lib.hpclang_rpl_reference_guards_validate(c.byref(mapped_reader), guards, builder.count)
            < 0
        )
        observed.clear()
        assert lib.hpclang_rpl_reference_guards_begin(c.byref(builder), guards, 1024) == 0
        assert resolve() == 1
        assert bank.value == alternate
        assert (
            lib.hpclang_rpl_reference_guards_validate(c.byref(mapped_reader), guards, builder.count)
            == 0
        )
        changed.clear()
        assert (
            lib.hpclang_rpl_reference_guards_validate(c.byref(mapped_reader), guards, builder.count)
            < 0
        )
        rows.append(
            {
                "switch": switch,
                "selector": selector,
                "original_bank": expected,
                "changed_bank": alternate,
                "stale_nibble_rejections": len(dependencies),
                "guards": builder.count,
                "runtime_plan": True,
                "prepare_failure_controls": 36,
            }
        )

    for switch, selector, expected in ((0x22E83, 1, 2), (0x22E99, 3, 4)):
        verify_selector(switch, selector, expected)
    entries: list[dict[str, Any]] = []
    native_reader, rom_reader = Reader(native, None), Reader(physical_rom, None)
    qualified = Profile(**profile)
    sources = Sources(
        c.pointer(reader),
        c.pointer(native_reader),
        c.pointer(rom_reader),
        c.pointer(qualified),
        1,
        2,
        3,
        0,
        0x40000,
        0x860CC,
    )
    observed: dict[tuple[int, int], int] = {}

    def capture_impl(_: object, mapping: int, address: int, value: int) -> int:
        key = (mapping, address)
        if key in observed and observed[key] != value:
            return -73
        observed[key] = value
        return 0

    capture = plan_dependency(capture_impl)

    for index in range(16):
        switch = read(0x26BBB + index * 7)
        observed.clear()
        plan, workspace = Plan(), Workspace()
        c.memset(c.byref(plan), 0xA5, c.sizeof(plan))
        before = bytes(plan)
        result = lib.hpclang_rpl_bank_plan_prepare(
            c.byref(sources), switch, c.byref(workspace), c.byref(plan), capture, None
        )
        shift = TransitionWorkspace()
        check_shift = lib.hpclang_rpl_bank_check_ram_shift
        shift_result = check_shift(
            c.byref(sources), switch, 0x8611D, 0x100000, c.byref(shift), capture, None
        )
        if banks[index]["populated"]:
            assert shift_result == 0 and shift.selected.program.selector == 0x860B8
            assert shift.selected.bank == 2
            assert (
                check_shift(
                    c.byref(sources), switch, 0x860CC, 0x100000, c.byref(shift), capture, None
                )
                == -3
            )
            assert result == 0 and plan.bank == index, (index, hex(switch), result)
            assert plan.program.selector == 0x860CC + index * 5
            assert plan.configuration == read(plan.program.selector)
            assert (plan.geometry.physical, plan.geometry.bytes) == (
                banks[index]["physical"],
                banks[index]["valid_bytes"],
            )
            assert plan.effects.map.upper == index
            # Remove the catalog page's RAM ownership while preserving switch
            # code and selector bytes. An ordinary plan can still select the
            # bank, but a move touching this page must now be refused.
            catalog_page = 0x8611D >> 12
            for offset, width, value in (
                (0x808 + catalog_page, 2, 0),
                (0xBD0, 8, (index + 1) % 14),
            ):
                for j in range(width):
                    changed[(2, offset * 2 + j)] = (value >> (4 * j)) & 15
            observed.clear()
            assert (
                check_shift(
                    c.byref(sources), switch, 0x8611D, 0x100000, c.byref(shift), capture, None
                )
                == -3
            )
            assert (
                shift.planning.prior.map.pages[catalog_page]
                != shift.selected.effects.map.pages[catalog_page]
            )
            # Overlay the original read page again, with a different write
            # mapping. Check just this page so its neighbour cannot mask a bug.
            original = shift.planning.prior.map.pages[catalog_page]
            for offset, value in (
                (0xC48, catalog_page),
                (0xC5C, original),
                (0x404 + 4 * catalog_page, original ^ 0x800),
            ):
                for j in range(8):
                    changed[(2, offset * 2 + j)] = (value >> (4 * j)) & 15
            observed.clear()
            assert (
                check_shift(
                    c.byref(sources), switch, 0x8611D, 0x87000, c.byref(shift), capture, None
                )
                == -3
            )
            assert shift.selected.effects.map.pages[catalog_page] == original
            assert shift.selected.effects.writes[catalog_page] == original
            assert shift.planning.prior.writes[catalog_page] == original ^ 0x800
            changed.clear()
            # A valid predicted payload does not authorize remapping the body.
            # Force a transition and an unowned body page with a different
            # incoming physical address; all syntax and geometry stay valid.
            body_page = plan.program.body >> 12
            for offset, width, value in (
                (body_page * 4, 8, 0x08070000),
                (0x808 + body_page, 2, 0),
                (0xBD0, 8, (index + 1) % 14),
            ):
                for j in range(width):
                    changed[(2, offset * 2 + j)] = (value >> (4 * j)) & 15
            observed.clear()
            c.memset(c.byref(plan), 0xA5, c.sizeof(plan))
            assert (
                lib.hpclang_rpl_bank_plan_prepare(
                    c.byref(sources), switch, c.byref(workspace), c.byref(plan), capture, None
                )
                < 0
            )
            assert bytes(plan) == before
            assert workspace.next.effects.map.pages[body_page] != 0x08070000
            changed.clear()
            observed.clear()
            assert (
                lib.hpclang_rpl_bank_plan_prepare(
                    c.byref(sources), switch, c.byref(workspace), c.byref(plan), capture, None
                )
                == 0
            )
        else:
            assert shift_result < 0 and result < 0 and bytes(plan) == before
        entries.append(
            {
                "bank": index,
                "entry": switch,
                "result": result,
                "populated": banks[index]["populated"],
                "dependencies": len(observed),
                "body_remap_rejected": bool(banks[index]["populated"]),
                "ram_shift_result": shift_result,
            }
        )
    # Exercise the complete exit planner against the original interpreter,
    # including entries whose P=0 target bank is unpopulated.
    import struct

    from arm_emulator import Uc
    from unicorn import UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_ARM
    from unicorn.arm_const import UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R7, UC_ARM_REG_SP

    def verify_transition(item: dict[str, Any], context_p: int, known_return: bool) -> None:
        observed.clear()
        plan, workspace = Plan(), Workspace()
        switch = item["entry"]
        assert (
            lib.hpclang_rpl_bank_plan_prepare_p(
                c.byref(sources),
                switch,
                context_p,
                c.byref(workspace),
                c.byref(plan),
                capture,
                None,
            )
            == 0
        )
        expected_bank = 2 if context_p else item["bank"]
        expected_selector = 0x860B8 if context_p else 0x860CC + 5 * expected_bank
        assert plan.bank == expected_bank and plan.program.selector == expected_selector
        assert plan.configuration == read(expected_selector)
        # Retain the original sentinel-return cases and add a return to the
        # syntax inspector's proven first body-instruction boundary. Stop before
        # executing that continuation; this does not qualify arbitrary callers.
        continuation = plan.program.body if known_return else 0x3130
        uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        for address, data in ((0, flash), (0x08000000, ram)):
            uc.mem_map(address, len(data))
            uc.mem_write(address, data)
        uc.mem_map(0x300000, 0x10000)
        for reg, value in (
            (UC_ARM_REG_R4, cpu),
            (UC_ARM_REG_R5, 0xFFFFF),
            (UC_ARM_REG_SP, 0x308000),
            (UC_ARM_REG_R7, switch),
        ):
            uc.reg_write(reg, value)
        for offset, value in ((0x998, 1), (0x978, continuation), (0x95C, context_p), (0x970, 0)):
            uc.mem_write(cpu + offset, struct.pack("<I", value))
        uc.mem_write(cpu + 0xC24, bytes(4))
        for offset, value in (
            (0x998, 1),
            (0x978, continuation),
            (0x95C, context_p),
            (0x970, 0),
            (0xC24, 0),
        ):
            for j in range(8):
                changed[(2, offset * 2 + j)] = value >> (4 * j) & 15
        transition, transition_workspace = Transition(), TransitionWorkspace()
        observed.clear()
        assert (
            lib.hpclang_rpl_bank_transition_prepare(
                c.byref(sources),
                switch,
                context_p,
                c.byref(transition_workspace),
                c.byref(transition),
                capture,
                None,
            )
            == 0
        )
        assert bytes(transition.mapping) == bytes(plan)
        assert {(2, at) for at in range(0x90C * 2, 0x99C * 2)} <= set(observed)
        assert {(2, at) for at in range(0xC24 * 2, 0xC28 * 2)} <= set(observed)
        # Neither half may publish if a later CPU observation fails.
        failed = Transition()
        c.memset(c.byref(failed), 0xA5, c.sizeof(failed))
        sentinel = bytes(failed)
        for address, value in ((0xC24 * 2, 1), (0x95C * 2, context_p ^ 1)):
            saved = changed[(2, address)]
            changed[(2, address)] = value
            assert (
                lib.hpclang_rpl_bank_transition_prepare(
                    c.byref(sources),
                    switch,
                    context_p,
                    c.byref(transition_workspace),
                    c.byref(failed),
                    capture,
                    None,
                )
                < 0
            )
            assert bytes(failed) == sentinel
            changed[(2, address)] = saved

        for fault in (-73, 73):

            def fail_cpu_impl(
                _: object, mapping: int, address: int, value: int, *, fault: int = fault
            ) -> int:
                return fault if mapping == 2 and address == 0x99C * 2 - 1 else 0

            fail_cpu = plan_dependency(fail_cpu_impl)

            status = lib.hpclang_rpl_bank_transition_prepare(
                c.byref(sources),
                switch,
                context_p,
                c.byref(transition_workspace),
                c.byref(failed),
                fail_cpu,
                None,
            )
            assert status < 0 and (status == -73 if fault < 0 else status != 73)
            assert bytes(failed) == sentinel
        changed.clear()
        returned = []

        def stop(_: object, pc: int, size: int, user: object) -> None:
            if (
                pc == 0x28898
                and uc.reg_read(UC_ARM_REG_R7) == continuation
                and struct.unpack("<I", uc.mem_read(cpu + 0x998, 4))[0] == 0
            ):
                returned.append(True)
                uc.emu_stop()

        uc.hook_add(UC_HOOK_CODE, stop)
        uc.emu_start(0x28828, 0x400000, count=100000)
        assert returned
        assert list(plan.effects.map.pages) == list(struct.unpack("<256I", uc.mem_read(cpu, 1024)))
        assert struct.unpack("<I", uc.mem_read(cpu + 0x95C, 4))[0] == 0
        assert bytes(transition.cpu.state) == bytes(uc.mem_read(cpu + 0x90C, 0x90))
        assert transition.cpu.continuation == continuation
        fetch = None
        if known_return:
            reads, dependencies = [], []

            def instruction_read_impl(_: object, address: int, value: c._Pointer[c.c_uint8]) -> int:
                reads.append(address)
                value[0] = read(address, 1)
                return 1

            instruction_read = read_fn(instruction_read_impl)

            def instruction_dependency_impl(_: object, address: int, value: int) -> int:
                dependencies.append((address, value))
                return 0

            instruction_dependency = dependency_fn(instruction_dependency_impl)

            instruction_reader = Reader(instruction_read, None)
            length = c.c_uint32(99)
            prior = transition_workspace.planning.prior.map.pages
            predicted = transition.mapping.effects.map.pages
            assert (
                lib.hpclang_rpl_execution_instruction_preserved(
                    c.byref(instruction_reader),
                    prior,
                    predicted,
                    continuation,
                    29,
                    c.byref(length),
                    instruction_dependency,
                    None,
                )
                == 0
            )
            # Reviewed body starts P=0, independently required by its inspector.
            assert length.value == 2 and dependencies == [(continuation, 2), (continuation + 1, 0)]
            assert reads == [continuation, continuation + 1]
            remapped = (c.c_uint32 * 256)(*predicted)
            page = continuation >> 12
            remapped[page] = 0x08000000 if prior[page] != 0x08000000 else 0x08000800
            reads.clear()
            dependencies.clear()
            length.value = 99
            assert (
                lib.hpclang_rpl_execution_instruction_preserved(
                    c.byref(instruction_reader),
                    prior,
                    remapped,
                    continuation,
                    29,
                    c.byref(length),
                    instruction_dependency,
                    None,
                )
                < 0
            )
            assert length.value == 99 and not reads and not dependencies
            fetch = {
                "address": continuation,
                "instruction_nibbles": 2,
                "remap_rejected_before_read": True,
                "scope": "Controlled return to inspected bank-body boundary; not arbitrary continuation qualification",
            }
        key = "exit_p1" if context_p else "entry_p0"
        if known_return:
            key += "_known_continuation"
        item[key] = {
            "bank": plan.bank,
            "selector": plan.program.selector,
            "dependencies": len(observed),
            "original_mapping_match": True,
            "composed_cpu_match": True,
            "combined_output_failures_preserved": 4,
            "continuation_fetch": fetch,
        }
        # No unsupported incoming context may publish a plan or dependencies.
        for p in (2, 15, 16):
            observed.clear()
            c.memset(c.byref(plan), 0xA5, c.sizeof(plan))
            before = bytes(plan)
            assert (
                lib.hpclang_rpl_bank_plan_prepare_p(
                    c.byref(sources), switch, p, c.byref(workspace), c.byref(plan), capture, None
                )
                < 0
            )
            assert bytes(plan) == before and not observed

    for item, context_p, known_return in (
        (item, p, known)
        for item in entries
        for p in (0, 1)
        if p or item["populated"]
        for known in (False, True)
    ):
        verify_transition(item, context_p, known_return)

    from startup_configs import verify_startup_configurations

    def select_startup(switch: int) -> list[int]:
        plan, workspace = Plan(), Workspace()
        accept = plan_dependency(lambda *_: 0)
        assert (
            lib.hpclang_rpl_bank_plan_prepare(
                c.byref(sources), switch, c.byref(workspace), c.byref(plan), accept, None
            )
            == 0
        )
        return list(plan.effects.map.pages)

    startup = verify_startup_configurations(lib, read, ram, flash, cpu, profile, select_startup)
    return rows, entries, startup
