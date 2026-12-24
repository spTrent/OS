```sh
cd /mnt/c/Users/artem/projects/OS &&
mkdir -p build &&
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -pthread lab3/main.c -lm -o build/gauss &&
./build/gauss -t 4 < data/system.txt &&
strace -f ./build/gauss -t 4 < data/system.txt
```
