"""Replay the saved subdivision witnesses against the published critical graphs.

Supply an existing data directory, or add --download to fetch missing catalog
files from Brendan McKay's ANU page. Only Python and a C++17 compiler are needed.
"""

import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import urllib.request

ROOT = Path(__file__).resolve().parent
CATALOG = "https://users.cecs.anu.edu.au/~bdm/data/crit/"


def unpack(source, destination):
    opener = gzip.open if source.suffix == ".gz" else open
    digest = hashlib.sha256()
    with opener(source, "rb") as incoming, destination.open("wb") as output:
        for chunk in iter(lambda: incoming.read(1024 * 1024), b""):
            digest.update(chunk)
            output.write(chunk)
    return digest.hexdigest()


def replay(data, download, colors):
    records = json.loads((ROOT / "critical-catalogue.json").read_text())
    with tempfile.TemporaryDirectory() as work:
        scratch = Path(work)
        checker = scratch / "verify_critical"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O3",
                        str(ROOT / "verify_critical.cpp"), "-o", str(checker)], check=True)
        for record in records:
            n, k = record["n"], record["k"]
            if k not in colors:
                continue
            source = data / record["file"]
            if not source.exists() and download:
                data.mkdir(parents=True, exist_ok=True)
                with urllib.request.urlopen(CATALOG + source.name, timeout=180) as incoming:
                    with tempfile.NamedTemporaryFile(dir=data, delete=False) as dest:
                        partial = Path(dest.name)
                        try:
                            shutil.copyfileobj(incoming, dest)
                        except BaseException:
                            partial.unlink(missing_ok=True)
                            raise
                partial.replace(source)
            if not source.exists():
                raise SystemExit(f"Missing {source}. Supply the catalog directory or use --download.")
            graphs = scratch / "graphs"
            proofs = scratch / "paths"
            if unpack(source, graphs) != record["graph6_sha256"]:
                raise ValueError(f"graph6 checksum differs for {source.name}")
            witness = ROOT / "critical-witnesses" / f"{n}-{k}.gz"
            if unpack(witness, proofs) != record["paths_sha256"]:
                raise ValueError(f"witness checksum differs for {witness.name}")
            subprocess.run([str(checker), str(n), str(k), str(record["graphs"]),
                            str(graphs), str(proofs)], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", required=True, type=Path)
    parser.add_argument("--download", action="store_true")
    parser.add_argument("--colors", nargs="+", type=int, choices=[5, 6], default=[5, 6])
    args = parser.parse_args()
    replay(args.data, args.download, args.colors)
