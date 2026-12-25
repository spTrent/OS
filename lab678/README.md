```sh
cd /mnt/c/Users/artem/projects/OS &&
mkdir -p build/lab678 &&
gcc -std=gnu11 -O2 -Wall -Wextra -Wpedantic lab678/main.c lab678/ipc.c -o build/lab678/main -lzmq -pthread &&
gcc -std=gnu11 -O2 -Wall -Wextra -Wpedantic lab678/worker.c lab678/ipc.c -o build/lab678/worker -lzmq -pthread &&
cd build/lab678 &&
./main
```

```
create 10
exec 10
abracadabra
abra
pingall
exit
```

```sh
cd /mnt/c/Users/artem/projects/OS/build/lab678 &&
strace -f -yy -o strace.log -e trace=%process,%network ./main
```

