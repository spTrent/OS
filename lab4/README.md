```sh
cd /mnt/c/Users/artem/projects/OS &&
mkdir -p build/lab4 &&
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -O2 -Wall -Wextra -Wpedantic lab4/parent.c -o build/lab4/parent &&
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -O2 -Wall -Wextra -Wpedantic lab4/child.c -o build/lab4/child &&
cd build/lab4 &&
printf '%s\n' '../../data/numbers.txt' | ./parent
```

```sh
cd /mnt/c/Users/artem/projects/OS/build/lab4 &&
printf '%s\n' '../../data/numbers.txt' | strace -f -yy ./parent
```

```sh
strace -f -y -e trace=mmap ./parent
```