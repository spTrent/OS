
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    char *name = NULL;
    size_t size = 0;

    if (getline(&name, &size, stdin) == -1) {
        fprintf(stderr, "Cannot read file name\n");
        free(name);
        return 1;
    }
    name[strcspn(name, "\r\n")] = '\0';

    int file = open(name, O_RDONLY);
    free(name);
    if (file == -1) {
        perror("open");
        return 1;
    }

    int p[2];
    if (pipe(p) == -1) {
        perror("pipe");
        close(file);
        return 1;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        close(file);
        close(p[0]);
        close(p[1]);
        return 1;
    }

    if (pid == 0) {
        close(p[0]);

        if (dup2(file, STDIN_FILENO) == -1 ||
            dup2(p[1], STDOUT_FILENO) == -1) {
            perror("dup2");
            _exit(1);
        }

        close(file);
        close(p[1]);

        execl("./build/lab2_child", "lab2_child", (char *)NULL);
        perror("execl");
        _exit(1);
    }

    close(file);
    close(p[1]);

    char buffer[4096];
    ssize_t n;
    int error = 0;

    while ((n = read(p[0], buffer, sizeof(buffer))) > 0) {
        if (fwrite(buffer, 1, (size_t)n, stdout) != (size_t)n) {
            perror("fwrite");
            error = 1;
            break;
        }
    }

    if (n == -1) {
        perror("read");
        error = 1;
    }

    close(p[0]);

    if (fflush(stdout) == EOF) {
        perror("fflush");
        error = 1;
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return 1;
    }

    return error || !WIFEXITED(status) || WEXITSTATUS(status) != 0;
}
