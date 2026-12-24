"""Print a diagonally dominant system with a known solution."""
import sys
from benchmark_lab3 import make_system

if len(sys.argv) != 2 or not sys.argv[1].isdigit() or not 1 <= int(sys.argv[1]) <= 10000:
    sys.exit('Usage: python3 scripts/generate_lab3.py size (1..10000)')
print(make_system(int(sys.argv[1]))[0], end='')
