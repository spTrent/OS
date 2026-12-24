#include "common.h"

void *context;

void fail(const char *where) {
    perror(where);
    exit(1);
}

static void *new_socket(int type) {
    void *s = zmq_socket(context, type);
    int ms = 1000;
    if (!s || zmq_setsockopt(s, ZMQ_LINGER, &ms, sizeof(ms)) < 0 ||
        zmq_setsockopt(s, ZMQ_SNDTIMEO, &ms, sizeof(ms)) < 0)
        fail("ZeroMQ socket");
    return s;
}

// ОС выбирает свободный порт.
void *listen_on(int *port) {
    char address[64];
    size_t size = sizeof(address);
    void *s = new_socket(ZMQ_PULL);
    if (zmq_bind(s, "tcp://127.0.0.1:*") < 0 ||
        zmq_getsockopt(s, ZMQ_LAST_ENDPOINT, address, &size) < 0)
        fail("ZeroMQ bind");
    *port = atoi(strrchr(address, ':') + 1);
    return s;
}

void *connect_to(int port) {
    if (!port) return NULL;
    char address[64];
    sprintf(address, "tcp://127.0.0.1:%d", port);
    void *s = new_socket(ZMQ_PUSH);
    if (zmq_connect(s, address) < 0) fail("zmq_connect");
    return s;
}

void close_socket(void *s) {
    if (s && zmq_close(s) < 0) fail("zmq_close");
}

void send_msg(void *s, Message msg) {
    if (zmq_send(s, &msg, sizeof(msg), 0) < 0) fail("zmq_send");
}

Message receive(void *s, zmq_msg_t *packet) {
    Message msg;
    if (zmq_msg_init(packet) < 0 || zmq_msg_recv(packet, s, 0) < 0)
        fail("zmq_msg_recv");
    if (zmq_msg_size(packet) < sizeof(msg)) {
        errno = EPROTO;
        fail("message");
    }
    memcpy(&msg, zmq_msg_data(packet), sizeof(msg));
    return msg;
}

char *data(zmq_msg_t *packet) {
    return (char *)zmq_msg_data(packet) + sizeof(Message);
}

void release(zmq_msg_t *packet) {
    if (zmq_msg_close(packet) < 0) fail("zmq_msg_close");
}
