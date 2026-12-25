#include "common.h"

int main(void) {
    int fd = open(FILE_NAME, O_RDWR | O_CREAT, 0600);
    if (fd == -1 || ftruncate(fd, sizeof(Chat)) == -1) {
        perror(FILE_NAME);
        return 1;
    }

    Chat *chat = mmap(NULL, sizeof(Chat), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (chat == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    flock(fd, LOCK_EX);
    chat->server = getpid();
    flock(fd, LOCK_UN);
    puts("Сервер запущен");
    fflush(stdout);

    while (1) {
        flock(fd, LOCK_EX);
        long long now = now_ms();

        for (int i = 0; i < chat->count; i++) {
            Message *m = &chat->messages[i];
            if (m->recipient == -1 && m->send_at <= now)
                m->recipient = find_user(chat, m->to);
        }

        flock(fd, LOCK_UN);
        usleep(INTERVAL_MS * 1000);
    }
}
