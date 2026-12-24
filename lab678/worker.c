#define _GNU_SOURCE
#include "common.h"
#include <pthread.h>

static int id, manager;

// После совпадения сдвигаемся на один символ, чтобы находить пересечения.
static void search(char *text, void *out) {
    size_t n = strlen(text);
    char *pattern = text + n + 1;
    Message *answer = calloc(1, sizeof(Message) + n);
    if (!answer) {
        send_msg(out, (Message){.type = ERROR, .id = id, .number = ENOMEM});
        return;
    }
    answer->type = RESULT;
    answer->id = id;
    char *found = (char *)(answer + 1);
    char *p = strstr(text, pattern);
    while (p) {
        found[p - text] = 1;
        p = strstr(p + 1, pattern);
    }
    if (zmq_send(out, answer, sizeof(Message) + n, 0) < 0) fail("zmq_send");
    free(answer);
}

// Этот поток занят только поиском. Основной поток пересылает команды.
static void *calculate(void *arg) {
    (void)arg;
    fprintf(stderr, "Node %d: PID %d, TID %d\n", id, getpid(), gettid());
    void *in = zmq_socket(context, ZMQ_PULL);
    if (!in || zmq_bind(in, "inproc://jobs") < 0) fail("jobs bind");
    void *out = connect_to(manager);
    Message msg;
    do {
        zmq_msg_t packet;
        msg = receive(in, &packet);
        if (msg.type == EXEC) search(data(&packet), out);
        release(&packet);
    } while (msg.type != STOP);
    close_socket(in);
    close_socket(out);
    return NULL;
}

static void ping(void *child, Message msg) {
    if (child && zmq_send(child, &msg, sizeof(msg), ZMQ_DONTWAIT) < 0 && errno != EAGAIN)
        perror("ping");
}

int main(int argc, char **argv) {
    if (argc != 3) return 1;
    id = atoi(argv[1]);
    manager = atoi(argv[2]);
    context = zmq_ctx_new();
    if (!context) fail("zmq_ctx_new");
    int port;
    void *in = listen_on(&port);
    void *out = connect_to(manager);
    void *left = NULL, *right = NULL;
    pthread_t thread;
    errno = pthread_create(&thread, NULL, calculate, NULL);
    if (errno) fail("pthread_create");
    void *jobs = zmq_socket(context, ZMQ_PUSH);
    if (!jobs || zmq_connect(jobs, "inproc://jobs") < 0) fail("jobs connect");

    Message ready = {.type = READY, .id = id, .number = port};
    send_msg(out, ready);
    Message msg;
    do {
        zmq_msg_t packet;
        msg = receive(in, &packet);
        if (msg.type == LINKS) {
            close_socket(left);
            close_socket(right);
            left = connect_to(msg.left);
            right = connect_to(msg.right);
            send_msg(out, ready);
        } else if (msg.type == PING) {
            msg.id = id;
            send_msg(out, msg);
            ping(left, msg);
            ping(right, msg);
        } else if (msg.type == STOP) {
            send_msg(jobs, msg);
        } else {
            void *next = jobs;
            if (msg.id < id) next = left;
            if (msg.id > id) next = right;
            if (!next || zmq_msg_send(&packet, next, 0) < 0)
                send_msg(out, (Message){.type = ERROR, .id = msg.id});
        }
        release(&packet);
    } while (msg.type != STOP);

    errno = pthread_join(thread, NULL);
    if (errno) fail("pthread_join");
    close_socket(jobs);
    close_socket(left);
    close_socket(right);
    close_socket(in);
    close_socket(out);
    if (zmq_ctx_term(context) < 0) fail("zmq_ctx_term");
    return 0;
}
