#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char *line = NULL;
    size_t size = 0;
    int error = 0;

    while (getline(&line, &size, stdin) != -1) {
        int sum = 0;
        char *number = strtok(line, " \t\r\n\v\f");
        while (number != NULL) {
            sum += atoi(number);
            number = strtok(NULL, " \t\r\n\v\f");
        }
        if (printf("%d\n", sum) < 0) {
            perror("printf");
            error = 1;
            break;
        }
    }
    if (ferror(stdin)) {
        perror("getline");
        error = 1;
    }
    if (fflush(stdout) == EOF) {
        perror("fflush");
        error = 1;
    }
    free(line);
    return error;
}