"""Run from the repository root in Linux/WSL after building build/gauss."""
import csv
import os
import random
import re
import statistics
import subprocess
from pathlib import Path

GAUSS = os.environ.get('GAUSS', './build/gauss')

def make_system(n):
    rng = random.Random(1)
    x = [j % 10 + 1 for j in range(n)]
    lines = [str(n)]
    for i in range(n):
        row = [rng.randint(-5, 5) for _ in range(n)]
        row[i] += 5 * n + 1
        right = sum(a * b for a, b in zip(row, x))
        lines.append(' '.join(map(str, row + [right])))
    return '\n'.join(lines) + '\n', x


def solve(data, threads, expected):
    run = subprocess.run([GAUSS, '-t', str(threads)], input=data,
                         text=True, capture_output=True, check=True, timeout=120)
    got = [float(v) for v in re.findall(r'^x\d+ = (\S+)', run.stdout, re.M)]
    if len(got) != len(expected) or any(abs(a-b) > 1e-7 for a,b in zip(got, expected)):
        raise RuntimeError('Incorrect solution')
    return float(re.search(r'Time: (\S+) s', run.stdout)[1])


if __name__ == '__main__':
    Path('results').mkdir(exist_ok=True)
    raw, medians = [], []
    for n in (128, 512, 1024):
        data, expected = make_system(n)
        baseline = None
        for p in (1, 2, 4, 8):
            solve(data, p, expected)  # Warm-up is not included in the median.
            times = [solve(data, p, expected) for _ in range(3)]
            raw.extend((n, p, i+1, t) for i, t in enumerate(times))
            elapsed = statistics.median(times)
            if p == 1:
                baseline = elapsed
            speedup = baseline / elapsed
            medians.append((n, p, elapsed, speedup, speedup/p))
            print(f'n={n}, p={p}: {elapsed:.6f} s, S={speedup:.3f}, E={speedup/p:.3f}', flush=True)
    for name, header, rows in [
        ('benchmark-raw.csv', ('n', 'threads', 'run', 'seconds'), raw),
        ('benchmark.csv', ('n', 'threads', 'seconds', 'speedup', 'efficiency'), medians),
    ]:
        for folder in ('results', 'output/reports/lab3/inc'):
            with open(Path(folder) / name, 'w', newline='') as file:
                writer = csv.writer(file)
                writer.writerow(header)
                writer.writerows(rows)
