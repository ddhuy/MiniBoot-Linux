import argparse
import struct
import zlib

from pathlib import Path


def _package_image(input_path: Path, output_path: Path, magic: int, version: int,
                   img_type: int, load_addr: int) -> None:
    payload = input_path.read_bytes()
    payload_size = len(payload)

    if not payload:
        raise ValueError("Payload file is empty!")

    if payload_size < 8:
        raise ValueError("Payload file size too small!")

    _, entry_addr = struct.unpack_from("<II", payload)
    payload_crc = zlib.crc32(payload)

    header = struct.pack(
        "<7I",
        magic,
        version,
        img_type,
        payload_size,
        load_addr,
        entry_addr,
        payload_crc
    )
    header_crc = zlib.crc32(header)
    header = header + struct.pack("<I", header_crc)

    if len(header) != 32:
        raise ValueError("Invalid image header size!")

    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_bytes(header + payload)

    print(f"Header size   : {len(header)} bytes")
    print(f"Package size  : {len(header) + payload_size} bytes")
    print(f"Payload size  : {payload_size} bytes")
    print(f"Magic         : 0x{magic:08X}")
    print(f"Version       : {version}")
    print(f"Image type    : {img_type}")
    print(f"Load address  : 0x{load_addr:08X}")
    print(f"Entry address : 0x{entry_addr:08X}")
    print(f"Payload CRC32 : 0x{payload_crc:08X}")
    print(f"Header CRC32  : 0x{header_crc:08X}")


def main() -> None:
    argparser = argparse.ArgumentParser(
        description="Package an SDRAM application image for the Bootloader."
    )

    argparser.add_argument("input", type=Path,
                           help="Input binary file path")
    argparser.add_argument("output", type=Path,
                           help="Output image file path")
    argparser.add_argument("--magic", type=lambda s: int(s, 0),
                           help="Magic number", required=True)
    argparser.add_argument("--version", type=int,
                           help="Version number", required=True)
    argparser.add_argument("--type", type=int, choices=[1],
                           help="Image type (1 = bare-metal)", required=True)
    argparser.add_argument("--load-address", type=lambda s: int(s, 0),
                           help="Load address", required=True)

    args = argparser.parse_args()

    _package_image(args.input, args.output, args.magic,
                   args.version, args.type, args.load_address)


if __name__ == '__main__':
    main()
