# Лабораторные работы №6–8, вариант 34

Зависимости для Ubuntu / WSL.

```sh
sudo apt update
sudo apt install build-essential libzmq3-dev strace
```

```sh
cd /mnt/c/Users/artem/projects/OS &&
mkdir -p build/lab678 &&
gcc -std=gnu11 -O2 -Wall -Wextra -Wpedantic lab678/main.c lab678/ipc.c -o build/lab678/main -lzmq -pthread &&
gcc -std=gnu11 -O2 -Wall -Wextra -Wpedantic lab678/worker.c lab678/ipc.c -o build/lab678/worker -lzmq -pthread &&
cd build/lab678 &&
./main
```

Управляющий процесс ищет `./worker` в текущем каталоге. После `exec id` введите текст и образец на отдельных строках. Позиции считаются с нуля, ответы на запросы могут приходить в другом порядке. Для выхода введите `exit` или нажмите Ctrl+D.

```text
create 10
create 5
pingall
exec 5
abracadabra
abra
exec 10
aaaaa
aaa
remove 5
pingall
exit
```

Ожидаемые результаты поиска — `Ok:5:0;7` и `Ok:10:0;1;2`. Если все узлы доступны, `pingall` выводит `Ok: -1`. При создании узла программа выводит его PID.

```sh
cd /mnt/c/Users/artem/projects/OS/build/lab678 &&
strace -f -tt -yy -s 80 -o strace.log \
    -e trace=%process,%network,read,write,poll,ppoll,epoll_wait,futex ./main
```

Повторите контрольный ввод под `strace`. В журнал попадут запуск `worker`, создание потоков, обмен по TCP и завершение процессов.

```sh
grep -E 'clone3?\(|vfork\(|execve\(|bind\(|connect\(|sendto\(|recvfrom\(|wait4\(' strace.log | head -80
```

[Отчёт](report_34_simple.pdf)
