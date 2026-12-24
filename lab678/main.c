#include "common.h"
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <time.h>

extern char **environ;

typedef struct Node {
    int id, pid, port, paused, online, ready, pong, pending;
    void *socket;
    struct Node *left, *right;
} Node;

static Node *root;
static void *answers;
static int port, pending, round_id, waiting;
static volatile sig_atomic_t stopped;

static void stop(int sig) {
    stopped = sig;
}

static long long now(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) < 0) fail("clock_gettime");
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

// Возвращаем место в дереве, куда записывается указатель на узел.
static Node **find(int id, Node **parent) {
    Node **p = &root;
    while (*p && (*p)->id != id) {
        if (parent) *parent = *p;
        if (id < (*p)->id) p = &(*p)->left;
        else p = &(*p)->right;
    }
    return p;
}

static void check_process(Node *node) {
    if (!node->pid) return;
    int status;
    int rc = waitpid(node->pid, &status, WNOHANG | WUNTRACED | WCONTINUED);
    if (rc < 0 && errno != EINTR) fail("waitpid");
    if (rc > 0) {
        node->paused = WIFSTOPPED(status);
        if (WIFEXITED(status) || WIFSIGNALED(status)) node->pid = 0;
    }
}

// При потере родителя недоступна вся ветка. Возвращаем число доступных узлов.
static int check(Node *node, int path) {
    if (!node) return 0;
    check_process(node);
    node->online = path && node->pid && !node->paused;
    while (!node->online && node->pending) {
        printf("Error:%d: Node is unavailable\n", node->id);
        node->pending--;
        pending--;
    }
    return node->online + check(node->left, node->online) + check(node->right, node->online);
}

static void result(int id, char *found, size_t n) {
    printf("Ok:%d:", id);
    int first = 1;
    for (size_t i = 0; i < n; i++) {
        if (!found[i]) continue;
        if (!first) putchar(';');
        printf("%zu", i);
        first = 0;
    }
    if (first) printf(" -1");
    putchar('\n');
}

static void answer(void) {
    zmq_msg_t packet;
    Message msg = receive(answers, &packet);
    Node *node = *find(msg.id, NULL);
    if (node && msg.type == READY) {
        node->port = msg.number;
        node->ready = 1;
    } else if (node && msg.type == PING) {
        if (msg.number == round_id && node->pong != round_id) {
            node->pong = round_id;
            waiting--;
        }
    } else if (node && node->pending) {
        node->pending--;
        pending--;
        if (msg.type == RESULT)
            result(msg.id, data(&packet), zmq_msg_size(&packet) - sizeof(msg));
        else if (msg.number) printf("Error:%d: %s\n", msg.id, strerror(msg.number));
        else printf("Error:%d: Node is unavailable\n", msg.id);
    }
    release(&packet);
}

// Одновременно следим за вводом и ответами вычислительных узлов.
static int events(int input) {
    zmq_pollitem_t items[] = {
        {answers, 0, ZMQ_POLLIN, 0},
        {NULL, STDIN_FILENO, ZMQ_POLLIN, 0}
    };
    if (zmq_poll(items, input ? 2 : 1, 25) < 0 && errno != EINTR) fail("zmq_poll");
    if (items[0].revents) answer();
    check(root, 1);
    return items[1].revents;
}

static int ready(Node *node) {
    long long end = now() + 2000;
    while (!node->ready && node->pid && !stopped && now() < end) events(0);
    return node->ready && node->pid;
}

static int links(Node *node) {
    if (!node) return 1;
    Message msg = {.type = LINKS};
    if (node->left && node->left->pid) msg.left = node->left->port;
    if (node->right && node->right->pid) msg.right = node->right->port;
    node->ready = 0;
    send_msg(node->socket, msg);
    return ready(node);
}

static void destroy(Node *node) {
    if (node->pid && !node->paused && node->socket) {
        Message stop = {.type = STOP};
        if (zmq_send(node->socket, &stop, sizeof(stop), 0) < 0) perror("zmq_send");
        long long end = now() + 1000;
        while (node->pid && now() < end) {
            check_process(node);
            if (node->pid && usleep(5000) < 0 && errno != EINTR) perror("usleep");
        }
    }
    if (node->pid) {
        if (kill(node->pid, SIGKILL) < 0 && errno != ESRCH) perror("kill");
        int rc;
        do {
            rc = waitpid(node->pid, NULL, 0);
        } while (rc < 0 && errno == EINTR);
        if (rc < 0) perror("waitpid");
    }
    close_socket(node->socket);
    free(node);
}

static void clear(Node *node) {
    if (!node) return;
    clear(node->left);
    clear(node->right);
    destroy(node);
}

static void cleanup(void) {
    clear(root);
    close_socket(answers);
    if (zmq_ctx_term(context) < 0) perror("zmq_ctx_term");
}

static void create(int id, Node **place, Node *parent) {
    if (*place) {
        puts("Error: Already exists");
        return;
    }
    if (parent && !parent->online) {
        puts("Error: Parent is unavailable");
        return;
    }
    Node *node = calloc(1, sizeof(Node));
    if (!node) fail("calloc");
    char key[24], owner[24];
    sprintf(key, "%d", id);
    sprintf(owner, "%d", port);
    char *args[] = {"./worker", key, owner, NULL};
    int err = posix_spawn(&node->pid, args[0], NULL, NULL, args, environ);
    if (err) {
        printf("Error: %s\n", strerror(err));
        free(node);
        return;
    }
    node->id = id;
    *place = node;
    if (ready(node)) node->socket = connect_to(node->port);
    if (node->socket && links(parent)) {
        printf("Ok: %d\n", node->pid);
    } else {
        puts(node->socket ? "Error: Parent is unavailable" : "Error: Cannot start node");
        *place = NULL;
        destroy(node);
    }
}

static void remove_node(Node **place, Node *parent) {
    Node *node = *place;
    Node *min = node->right;
    // Если есть обе ветки, присоединяем левую к минимуму правой.
    if (node->left && node->right) {
        while (min->left) min = min->left;
        min->left = node->left;
        if (!min->online || !links(min)) {
            min->left = NULL;
            puts("Error: Node is unavailable");
            return;
        }
    }
    *place = node->right ? node->right : node->left;
    if (!links(parent)) {
        *place = node;
        if (min && node->left) {
            min->left = NULL;
            links(min);
        }
        puts("Error: Parent is unavailable");
        return;
    }
    destroy(node);
    puts("Ok");
}

static int missing(Node *node, int first) {
    if (!node) return first;
    first = missing(node->left, first);
    if (!node->online || node->pong != round_id) {
        if (!first) putchar(';');
        printf("%d", node->id);
        first = 0;
    }
    return missing(node->right, first);
}

static void pingall(void) {
    round_id++;
    waiting = check(root, 1);
    if (waiting) {
        send_msg(root->socket, (Message){.type = PING, .number = round_id});
        long long end = now() + 1000;
        while (waiting && !stopped && now() < end) events(0);
    }
    printf("Ok: ");
    if (missing(root, 1)) printf("-1");
    putchar('\n');
}

// Читаем блоками. Если ввод закончился, обрабатываем ответы до следующего блока.
static char *read_line(void) {
    static char buffer[8192];
    static int pos, end;
    size_t n = 0, size = 128;
    char *s = malloc(size);
    if (!s) fail("malloc");
    while (!stopped) {
        if (pos == end) {
            if (!events(1)) continue;
            end = read(STDIN_FILENO, buffer, sizeof(buffer));
            pos = 0;
            if (end < 0 && errno != EINTR) fail("read");
            if (end <= 0) {
                if (n) break;
                free(s);
                return NULL;
            }
        }
        char c = buffer[pos++];
        if (c == '\n') break;
        if (n + 1 == size) {
            size *= 2;
            char *tmp = realloc(s, size);
            if (!tmp) fail("realloc");
            s = tmp;
        }
        if (c != '\r') s[n++] = c;
    }
    s[n] = 0;
    return s;
}

static void execute(Node *node, char *text, char *pattern) {
    size_t n = strlen(text) + 1, m = strlen(pattern) + 1;
    size_t size = sizeof(Message) + n + m;
    Message *msg = malloc(size);
    if (!msg) fail("malloc");
    *msg = (Message){.type = EXEC, .id = node->id};
    char *body = (char *)(msg + 1);
    memcpy(body, text, n);
    memcpy(body + n, pattern, m);
    if (zmq_send(root->socket, msg, size, 0) < 0) fail("zmq_send");
    free(msg);
    node->pending++;
    pending++;
}

static void command(char *line) {
    char cmd[16];
    int id;
    int fields = sscanf(line, "%15s%d", cmd, &id);
    if (fields < 1) return;
    if (!strcmp(cmd, "pingall")) {
        pingall();
        return;
    }
    if (fields != 2) {
        puts("Error: Unknown command");
        return;
    }
    Node *parent = NULL;
    Node **place = find(id, &parent);
    check(root, 1);
    if (!strcmp(cmd, "create")) {
        create(id, place, parent);
    } else if (!strcmp(cmd, "remove")) {
        while (pending && !stopped) events(0);
        if (!*place) puts("Error: Not found");
        else if (!(*place)->online) puts("Error: Node is unavailable");
        else remove_node(place, parent);
    } else if (!strcmp(cmd, "exec")) {
        char *text = read_line();
        char *pattern = text ? read_line() : NULL;
        check(root, 1);
        if (!pattern || !*pattern) printf("Error:%d: Empty pattern\n", id);
        else if (!*place) printf("Error:%d: Not found\n", id);
        else if (!(*place)->online) printf("Error:%d: Node is unavailable\n", id);
        else execute(*place, text, pattern);
        free(text);
        free(pattern);
    } else puts("Error: Unknown command");
}

int main(void) {
    struct sigaction action = {.sa_handler = stop};
    if (sigemptyset(&action.sa_mask) < 0 || sigaction(SIGINT, &action, NULL) < 0 ||
        sigaction(SIGTERM, &action, NULL) < 0) fail("sigaction");
    if (setvbuf(stdout, NULL, _IOLBF, 0) != 0) fail("setvbuf");
    context = zmq_ctx_new();
    if (!context) fail("zmq_ctx_new");
    answers = listen_on(&port);
    if (atexit(cleanup) != 0) fail("atexit");
    char *line;
    while (!stopped && (line = read_line())) {
        if (!strcmp(line, "exit")) {
            free(line);
            break;
        }
        command(line);
        free(line);
    }
    while (pending && !stopped) events(0);
    return 0;
}
