"""Inspect the suspended Stock caller around an HP49g+ or HP50g application."""

from verify import native_words, require, require_stock_pc
from call_roots import attachment_records, port1_word


def snapshot(state, flash):
    require_stock_pc(state)
    require((state / "flash").read_bytes() == flash, "Application changed Flash")
    ram = (state / "sram").read_bytes()
    return native_words(ram, flash), ram[0x20000:0x40000]


def attachment_bindings(read, exclude=()):
    # Growing the catalog can move RAM wrappers. Compare their contents.
    def table(field):
        return read(field, 15) if field >= 0x80000 else field

    return [(n, table(a), table(b)) for n, a, b in attachment_records(read) if n not in exclude]


def occupied(bank):
    # The launcher can use free ERAM. Compare only native records, up to the terminator.
    at = 0x40000
    while prologue := port1_word(bank, at):
        size = 5 + port1_word(bank, at + 5)
        require(prologue in (0x2B40, 0x2B62) and size >= 24, "Invalid Port 1 record")
        at += size
    require(port1_word(bank, at, 6) == 0, "Invalid Port 1 terminator")
    return "".join(f"{port1_word(bank, i, 1):x}" for i in range(0x40000, at))


def verify_stack(read):
    top = read(0x806F8)
    require(read(0x806FD) == top + 15 and not read(top + 10), "Unexpected caller stack depth")
    for slot, text in ((top, b"CallerB"), (top + 5, b"CallerA")):
        obj = read(slot)
        require(read(obj) == 0x2A2C and read(obj + 5) == 5 + 2 * len(text), "Expected string")
        value = bytes(read(obj + 10 + i * 2, 2) for i in range(len(text)))
        require(value == text, "Caller stack changed")
