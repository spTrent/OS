#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s size\n", argv[0]);
        return 1;
    }
    char *end;
    errno = 0;
    long size = strtol(argv[1], &end, 10);
    if (argv[1] == end || *end != '\0' || errno == ERANGE || size < 1 || size > 10000) {
        fprintf(stderr, "Matrix size must be from 1 to 10000\n");
        return 1;
    }
    int n = (int)size;
    srand(1);
    printf("%d\n", n);
    for (int i = 0; i < n; i++) {
        long long right = 0;
        for (int j = 0; j < n; j++) {
            int value = rand() % 11 - 5;
            if (i == j)
                value += 5 * n + 1;
            right += (long long)value * (j % 10 + 1);
            printf("%d ", value);
        }
        printf("%lld\n", right);
    }
    if (fflush(stdout) == EOF) {
        perror("fflush");
        return 1;
    }
    return 0;
}
