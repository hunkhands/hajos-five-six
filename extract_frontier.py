"""Verify and extract one saved order-13 shard for the order-15 search."""

import argparse
import gzip
import hashlib
import json
import sys
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("degree", type=int, choices=(7, 8))
    parser.add_argument("part", type=int, help="1-based part number in frontier/manifest.json")
    parser.add_argument("--verify-only", action="store_true")
    args = parser.parse_args()
    directory = Path(__file__).with_name("frontier")
    records = json.loads((directory / "manifest.json").read_text())
    record = next(row for row in records if row["degree"] == args.degree)
    if not 1 <= args.part <= len(record["shards"]):
        parser.error(f"part must be between 1 and {len(record['shards'])}")
    shard = record["shards"][args.part - 1]
    path = directory / shard["file"]
    digest = hashlib.sha256()
    line_count = 0
    with path.open("rb") as source, tempfile.TemporaryFile() as verified:
        for chunk in iter(lambda: source.read(1 << 20), b""):
            digest.update(chunk)
        if digest.hexdigest() != shard["gzip_sha256"]:
            raise ValueError(f"compressed checksum differs for {path.name}")
        source.seek(0)
        contents = hashlib.sha256()
        with gzip.GzipFile(fileobj=source) as rows:
            for chunk in iter(lambda: rows.read(1 << 20), b""):
                contents.update(chunk)
                line_count += chunk.count(b"\n")
                if not args.verify_only:
                    verified.write(chunk)
        if (contents.hexdigest(), line_count) != (shard["sha256"], shard["rows"]):
            raise ValueError(f"contents or record count differs for {path.name}")
        if not args.verify_only:
            verified.seek(0)
            for chunk in iter(lambda: verified.read(1 << 20), b""):
                sys.stdout.buffer.write(chunk)
    print(f"Verified {line_count:,} records in {path.name}", file=sys.stderr)


if __name__ == "__main__":
    main()
