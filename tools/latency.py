"""Decode Wokwi UART RX (idle high, 8N1) and match commands with GPIO17."""
from bisect import bisect_right
from pathlib import Path
import sys
from timing import extract


def frames(edges):
    bit = 1000 / 115200
    end = 0
    for start in edges[::2]:
        if start < end:
            continue
        def level(offset):
            return 1 - bisect_right(edges, start + offset * bit) % 2
        if not level(9.5):
            raise ValueError(f"Invalid stop bit at {start} ms")
        value = sum(level(i + 1.5) << i for i in range(8))
        yield start + 10 * bit, value
        end = start + 9.5 * bit


def commands(text):
    pulses = extract(text, "D1")
    line = bytearray()
    for stop, value in frames(extract(text, "D2")):
        if value not in (10, 13):
            line.append(value)
            continue
        if not line:
            continue
        i = bisect_right(pulses, stop)
        if i + 1 >= len(pulses) or pulses[i] - stop > 100:
            raise ValueError(f"Missing marker for {line} at {stop}")
        yield line.decode(), stop, pulses[i] - stop, pulses[i+1] - stop
        line.clear()


if __name__ == "__main__":
    text = Path(sys.argv[1]).read_text()
    print("command,stop_ms,start_delay_ms,end_delay_ms")
    for cmd, t, a, b in commands(text):
        print(f"{cmd},{t:.6f},{a:.6f},{b:.6f}")
