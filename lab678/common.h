#ifndef COMMON_H
#define COMMON_H
#include <zmq.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

enum { READY, LINKS, PING, EXEC, RESULT, ERROR, STOP };

typedef struct {
    int type, id;
    int left, right;
    int number;
} Message;

extern void *context;
void fail(const char *where);
void *listen_on(int *port);
void *connect_to(int port);
void close_socket(void *s);
void send_msg(void *s, Message msg);
Message receive(void *s, zmq_msg_t *packet);
char *data(zmq_msg_t *packet);
void release(zmq_msg_t *packet);
#endif
