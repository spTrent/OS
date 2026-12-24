"""Functional checks; run from the repository root in Linux/WSL."""
import subprocess
from benchmark_lab3 import GAUSS, make_system, solve

checks = 0
for n in (1, 2, 3, 8, 32, 128):
    data, expected = make_system(n)
    for threads in (1, 2, 4, 8, 1000000):
        solve(data, threads, expected)
        checks += 1

for data, expected in [
    ('2\n0 1 3\n1 1 5\n', [2, 3]),
    ('2\n1e-13 0 1e-13\n0 1e-13 2e-13\n', [1, 2]),
    ('2\n1e-200 0 1e-200\n0 1e-200 2e-200\n', [1, 2]),
    ('3\n2 1 -1 8\n-3 -1 2 -11\n-2 1 2 -3\n', [2, 3, -1]),
]:
    for threads in (1, 2, 4, 8):
        solve(data, threads, expected)
        checks += 1

for args, data in [
    ([], '1\n2 4\n'), (['4'], '1\n2 4\n'),
    (['-x', '4'], '1\n2 4\n'),
    *[(['-t', p], '1\n2 4\n') for p in ('0', '-1', 'abc', '2x', '999999999999999999999')],
    *[(['-t', '2'], data) for data in (
        '', '0\n', '-1\n', '10001\n', 'abc\n', '999999999999999999999\n',
        '1\n2\n', '1\nnan 1\n', '1\ninf 1\n', '1\n1 2 junk\n',
        '2\n1 2 3\n2 4 6\n', '2\n0 0 1\n0 0 2\n',
        '1\n1e-308 1e308\n',
    )],
]:
    run = subprocess.run([GAUSS, *args], input=data, text=True,
                         capture_output=True, timeout=10)
    assert run.returncode > 0 and run.stderr and 'x1 =' not in run.stdout, (args, data, run)
    checks += 1

print(f'{checks} checks passed')
