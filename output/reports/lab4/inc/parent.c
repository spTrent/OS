#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>

void error(const char *message) {
    perror(message);
    exit(1);
}

int main(void) {
    char filename[4096];
    if (!fgets(filename, sizeof(filename), stdin))
        return 1;
    filename[strcspn(filename, "\n")] = '\0';

    int input = open(filename, O_RDONLY);
    if (input == -1) error("open");

    char temp[] = "/tmp/lab4-XXXXXX";
    int output = mkstemp(temp);
    if (output == -1) error("mkstemp");
    if (unlink(temp) == -1) error("unlink");

    pid_t pid = fork();
    if (pid == -1) error("fork");

    if (pid == 0) {
        if (dup2(input, STDIN_FILENO) == -1) error("dup2");
        if (dup2(output, STDOUT_FILENO) == -1) error("dup2");
        if (close(input) == -1) error("close");
        if (close(output) == -1) error("close");
        execl("./child", "child", NULL);
        error("execl");
    }

    if (close(input) == -1) error("close");

    int status;
    if (waitpid(pid, &status, 0) == -1) error("waitpid");
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return 1;

    struct stat st;
    if (fstat(output, &st) == -1) error("fstat");

    long long *data = mmap(NULL, st.st_size, PROT_READ,
                           MAP_SHARED, output, 0);
    if (data == MAP_FAILED) error("mmap");
    if (close(output) == -1) error("close");

    for (long long i = 1; i <= data[0]; i++) {
        if (printf("%lld\n", data[i]) < 0) error("printf");
    }
    if (fflush(stdout) == EOF) error("fflush");
    if (munmap(data, st.st_size) == -1) error("munmap");

    return 0;
}
