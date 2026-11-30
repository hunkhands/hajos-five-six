"""Check every prime quotient through a given order against nauty's graph generator."""
import argparse
import subprocess
from pathlib import Path

CONNECTED = {5: 21, 6: 112, 7: 853, 8: 11117, 9: 261080, 10: 11716571}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('geng', type=Path)
    p.add_argument('checker', type=Path)
    p.add_argument('colors', type=int, choices=(5, 6))
    p.add_argument('--start', type=int, default=5)
    p.add_argument('--through', type=int, default=9)
    a = p.parse_args()
    for n in range(a.start, a.through + 1):
        number = CONNECTED[n]
        generator = subprocess.Popen([a.geng, '-qc', str(n)], stdout=subprocess.PIPE)
        with generator.stdout:
            check = subprocess.run([a.checker, str(a.colors)], stdin=generator.stdout,
                                   text=True, capture_output=True)
        if generator.wait() or check.returncode or check.stdout or f'bases={number} ' not in check.stderr:
            raise RuntimeError(f'order {n}: {check.stdout} {check.stderr}')
        print(f'order {n}: {check.stderr.strip()}', flush=True)


if __name__ == '__main__':
    main()
