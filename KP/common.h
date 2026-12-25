#ifndef COMMON_H
#define COMMON_H

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#define FILE_NAME "chat.dat"
#define MAX_USERS 32
#define MAX_MESSAGES 100
#define INTERVAL_MS 20

typedef struct {
    int from;
    char to[32];
    char text[256];
    long long send_at;
    int recipient;
} Message;

typedef struct {
    pid_t server;
    int user_count;
    char users[MAX_USERS][32];
    int count;
    Message messages[MAX_MESSAGES];
} Chat;

static long long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static int find_user(Chat *chat, const char *name) {
    for (int i = 0; i < chat->user_count; i++) {
        if (strcmp(chat->users[i], name) == 0)
            return i;
    }
    return -1;
}

#endif
