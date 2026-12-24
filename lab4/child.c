#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

void error(const char *message) {
    perror(message);
    exit(1);
}

int main(void) {
    struct stat st;
    if (fstat(STDIN_FILENO, &st) == -1) error("fstat");

    size_t size = (st.st_size + 1) * sizeof(long long);
    if (ftruncate(STDOUT_FILENO, size) == -1) error("ftruncate");

    long long *data = mmap(NULL, size, PROT_READ | PROT_WRITE,
                           MAP_SHARED, STDOUT_FILENO, 0);
    if (data == MAP_FAILED) error("mmap");

    char *line = NULL;
    size_t capacity = 0;
    long long count = 0;

    while (getline(&line, &capacity, stdin) != -1) {
        long long sum = 0;
        int number, n;
        char *p = line;

        while (sscanf(p, "%d%n", &number, &n) == 1) {
            sum += number;
            p += n;
        }

        data[++count] = sum;
    }
    if (!feof(stdin) || ferror(stdin)) error("getline");

    data[0] = count;
    free(line);
    if (munmap(data, size) == -1) error("munmap");

    return 0;
}
