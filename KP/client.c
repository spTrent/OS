#include "common.h"
#include <poll.h>
#include <signal.h>
#include <stdlib.h>

static Message inbox[MAX_MESSAGES];

int login(Chat *chat, const char *name) {
    int id = find_user(chat, name);
    if (id != -1)
        return id;

    if (chat->user_count == MAX_USERS)
        return -1;

    id = chat->user_count++;
    snprintf(chat->users[id], sizeof(chat->users[id]), "%s", name);
    return id;
}

static int parse_message(const char *line, Message *m, int *delay) {
    const char *p = line + strspn(line, " \t");
    size_t len = strcspn(p, " \t\r\n");
    if (len == 0 || len >= sizeof(m->to))
        return 0;
    memcpy(m->to, p, len);
    m->to[len] = '\0';

    p += len;
    p += strspn(p, " \t");
    char *end;
    long seconds = strtol(p, &end, 10);
    if (end == p || end - p > 9 || seconds < 0 ||
        seconds > 999999999L || (*end != ' ' && *end != '\t'))
        return 0;
    *delay = (int)seconds;

    p = end + strspn(end, " \t");
    len = strcspn(p, "\r\n");
    if (len == 0 || len >= sizeof(m->text))
        return 0;
    memcpy(m->text, p, len);
    m->text[len] = '\0';
    return 1;
}

void send_message(Chat *chat, int fd, int id, const char *line) {
    Message m = {0};
    int delay;
    if (!parse_message(line, &m, &delay)) {
        puts("Формат ввода — логин секунды текст");
        return;
    }

    m.from = id;
    m.send_at = now_ms() + delay * 1000LL;
    m.recipient = -1;

    flock(fd, LOCK_EX);
    if (chat->count == MAX_MESSAGES) {
        flock(fd, LOCK_UN);
        puts("Очередь заполнена");
        return;
    }
    chat->messages[chat->count++] = m;
    flock(fd, LOCK_UN);
}

void receive_messages(Chat *chat, int fd, int id) {
    int received = 0;
    int left = 0;

    flock(fd, LOCK_EX);
    for (int i = 0; i < chat->count; i++) {
        Message *m = &chat->messages[i];
        if (m->recipient == id)
            inbox[received++] = *m;
        else
            chat->messages[left++] = *m;
    }

    chat->count = left;
    flock(fd, LOCK_UN);

    for (int i = 0; i < received; i++)
        printf("[%s] %s\n", chat->users[inbox[i].from], inbox[i].text);
}

int main(int argc, char *argv[]) {
    if (argc != 2 || strlen(argv[1]) >= 32 || argv[1][0] == 0) {
        puts("Запуск — ./client логин");
        return 1;
    }

    int fd = open(FILE_NAME, O_RDWR);
    if (fd == -1) {
        puts("Сначала запустите сервер");
        return 1;
    }

    Chat *chat = mmap(NULL, sizeof(Chat), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (chat == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    flock(fd, LOCK_EX);
    if (chat->server == 0 || kill(chat->server, 0) == -1) {
        flock(fd, LOCK_UN);
        puts("Сначала запустите сервер");
        return 1;
    }
    int id = login(chat, argv[1]);
    flock(fd, LOCK_UN);
    if (id == -1) {
        puts("Нет места для нового логина");
        return 1;
    }

    setbuf(stdin, NULL);
    setbuf(stdout, NULL);
    puts("Введите логин, задержку в секундах и текст через пробел. Выход — /exit");
    struct pollfd input = {STDIN_FILENO, POLLIN, 0};
    char line[320];

    while (1) {
        receive_messages(chat, fd, id);
        if (poll(&input, 1, INTERVAL_MS) == 0)
            continue;
        if (!fgets(line, sizeof(line), stdin) || strcmp(line, "/exit\n") == 0)
            break;
        send_message(chat, fd, id, line);
    }

    munmap(chat, sizeof(Chat));
    close(fd);
    return 0;
}
