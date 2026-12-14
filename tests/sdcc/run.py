"""Check a linked Z80 image and run it with uCsim for CTest."""
import argparse
import re
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("simulator")
    parser.add_argument("image", type=Path)
    parser.add_argument("--timeout", type=int, default=60)
    args = parser.parse_args()
    image = args.image
    output = image.with_name(image.stem + "-output.log")
    simulator_log = image.with_name(image.stem + "-simulator.log")
    for log in (output, simulator_log):
        log.unlink(missing_ok=True)

    # Reject overlaps with other linker areas, the heap and the simulator port.
    areas = {}
    symbols = {}
    for line in image.with_suffix(".map").read_text().splitlines():
        match = re.match(
            r"^(_CODE|_HOME|_GSINIT|_GSFINAL|_INITIALIZER|_DATA|_INITIALIZED)"
            r"\s+([0-9A-F]+)\s+([0-9A-F]+)", line)
        if match:
            area, address, size = match.groups()
            start, length = int(address, 16), int(size, 16)
            if length:
                areas[area] = (start, start + length)
        match = re.match(r"^\s*([0-9A-F]+)\s+(___sdcc_heap(?:_end)?|_simif)\s", line)
        if match:
            symbols[match[2]] = int(match[1], 16)

    if "_CODE" not in areas or len(symbols) != 3:
        raise SystemExit("Missing code, heap or simulator interface in linker map")
    simif = symbols["_simif"]
    areas["heap"] = (symbols["___sdcc_heap"], symbols["___sdcc_heap_end"])
    areas["simulator interface"] = (simif, simif + 1)
    areas["stack reserve"] = (0xf400, 0x10000)
    previous_end = 0
    for area, (start, end) in sorted(areas.items(), key=lambda item: item[1]):
        if not start < end <= 0x10000 or start < previous_end:
            raise SystemExit(f"{area} overlaps another region or exceeds Z80 memory")
        previous_end = end

    command = [args.simulator, "-t", "Z80", "-q", "-c", "-",
               "-I", f"if=rom[0x{simif:04x}],out={output}", str(image)]
    with simulator_log.open("w") as log:
        result = subprocess.run(command, input="run\nquit\n", text=True,
                                stdout=log, stderr=subprocess.STDOUT, timeout=args.timeout)
    transcript = output.read_text() if output.exists() else ""
    print(transcript, end="")
    if result.returncode or "CBUTIL TEST PASS" not in transcript.splitlines():
        raise SystemExit(f"Z80 test failed; see {simulator_log}")


if __name__ == "__main__":
    main()
