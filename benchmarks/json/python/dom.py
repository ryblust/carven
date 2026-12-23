"""CPython owning-tree comparison on the finite, unique-key event fixture."""

import json
from pathlib import Path
import sys
import time


def reject_constant(text):
    raise ValueError(f"non-JSON numeric constant: {text}")


def fields(data):
    records = json.loads(data.decode("utf-8", "strict"), parse_constant=reject_constant)["records"]
    return sum(len(record) for record in records)


def text_bytes(data):
    records = json.loads(data.decode("utf-8", "strict"), parse_constant=reject_constant)["records"]
    result = 0
    for record in records:
        for name, value in record.items():
            result += len(name.encode("utf-8"))
            if isinstance(value, str):
                result += len(value.encode("utf-8"))
            elif type(value) in (int, float):
                result += 1
            else:
                raise ValueError("unexpected event field")
    return result


def main():
    name, count = sys.argv[1:]
    count = int(count)
    operation = {"events_32_dom": fields, "events_32_tree": text_bytes}[name]
    data = Path("json/events_32.json").read_bytes()
    checksum = 0
    started = time.perf_counter_ns()
    for _ in range(count):
        checksum += operation(data)
    elapsed = time.perf_counter_ns() - started
    print(count, elapsed, checksum)


if __name__ == "__main__":
    main()
