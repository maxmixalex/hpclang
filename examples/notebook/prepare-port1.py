"""Adjust a downloaded HP49g+/HP50g Notebook DATA.HP for an occupied Port 1."""

import argparse
from pathlib import Path


def prepare(data, offset):
    signature = b"HPHP49-C"
    header_end = len(signature) + 5
    if not data.startswith(signature) or len(data) < header_end:
        raise ValueError("expected a binary HP49/50 transfer file")
    header = int.from_bytes(data[len(signature) : header_end], "little")
    payload = data[header_end:]
    if header & 0xFFFFF != 0x2A2C or header >> 20 != 5 + 2 * len(payload):
        raise ValueError("expected a complete Stock string")

    # The named NBLSE backup and the string header use 34 nibbles before the
    # payload. In the empty-port download the image starts on the next 4 KiB page.
    page = 8192
    empty_pad = (page - 34) // 2
    image = payload[empty_pad:]
    if not image or len(image) % 4096 or any(payload[:empty_pad]):
        raise ValueError("expected the original empty-Port-1 DATA.HP")

    pad = -(offset + 34) % page
    payload_nibbles = pad + 2 * len(image) + (pad % 2)
    if offset < 0 or offset + 34 + payload_nibbles + 10 + 6 > 0x40000:
        raise ValueError("Port 1 has insufficient space at this offset")
    if pad % 2:
        # Stock stores the low nibble first. Leave one trailing nibble so
        # the string still contains a whole number of bytes.
        image = (int.from_bytes(image, "little") << 4).to_bytes(len(image) + 1, "little")
    header = 0x2A2C | ((5 + payload_nibbles) << 20)
    return signature + header.to_bytes(5, "little") + bytes(pad // 2) + image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="DATA.HP from the matching empty-Port-1 download")
    parser.add_argument("output", type=Path, help="new transfer file to create")
    parser.add_argument(
        "--offset",
        required=True,
        type=lambda value: int(value, 0),
        help="Port 1 append offset in nibbles",
    )
    args = parser.parse_args()
    try:
        data = prepare(args.input.read_bytes(), args.offset)
        with args.output.open("xb") as output:
            try:
                output.write(data)
                output.flush()
            except OSError:
                output.close()
                args.output.unlink()
                raise
    except (OSError, ValueError) as exc:
        parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
