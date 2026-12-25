```sh
cd /mnt/c/Users/artem/projects/OS &&
mkdir -p build/KP &&
gcc -std=gnu11 -O2 -Wall -Wextra -Wpedantic KP/server.c -o build/KP/server &&
gcc -std=gnu11 -O2 -Wall -Wextra -Wpedantic KP/client.c -o build/KP/client &&
cd build/KP &&
./server
```


```sh
cd /mnt/c/Users/artem/projects/OS/build/KP &&
./client alice
```

