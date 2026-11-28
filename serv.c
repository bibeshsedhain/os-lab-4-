#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <limits.h>
#include "list.h"

#define PORT 9001
#define SIZE 1024

/* Validate and convert a string into an integer. */
static int number(char *s, int *v) {
    if (!s)
        return 0;

    char *end;
    errno = 0;

    long n = strtol(s, &end, 10);

    if (errno || *end || end == s ||
        n < INT_MIN || n > INT_MAX)
        return 0;

    *v = (int)n;
    return 1;
}

/* Ensure that the entire response is transmitted. */
static int send_all(int fd, const char *buf, size_t len) {
    while (len) {
        ssize_t n = send(fd, buf, len, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        buf += n;
        len -= (size_t)n;
    }

    return 0;
}

int main(void) {
    signal(SIGPIPE, SIG_IGN);

    int server = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;

    if (server < 0) {
        perror("socket");
        return 1;
    }

    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &yes, sizeof(yes));

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server, (struct sockaddr *)&addr,
             sizeof(addr)) < 0 ||
        listen(server, 1) < 0) {

        perror("bind/listen");
        close(server);
        return 1;
    }

    int client = accept(server, NULL, NULL);

    if (client < 0) {
        perror("accept");
        close(server);
        return 1;
    }

    list_t *l = list_alloc();

    if (!l) {
        close(client);
        close(server);
        return 1;
    }

    char buf[SIZE];
    char out[SIZE];

    while (1) {
        ssize_t n = recv(client, buf, sizeof(buf) - 1, 0);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            break;

        buf[n] = '\0';
        memset(out, 0, sizeof(out));

        char *cmd = strtok(buf, " \t\r\n");
        char *a = strtok(NULL, " \t\r\n");
        char *b = strtok(NULL, " \t\r\n");
        char *extra = strtok(NULL, " \t\r\n");

        int value;
        int index;

        if (!cmd || extra) {
            strcpy(out, "ERROR: Invalid command");
        }

        else if (!strcmp(cmd, "exit") && !a) {
            break;
        }

        else if (!strcmp(cmd, "menu") && !a) {
            list_format(l, out, sizeof(out));
        }

        else if (!strcmp(cmd, "print") && !a) {
            list_format(l, out, sizeof(out));
        }

        else if (!strcmp(cmd, "get_length") && !a) {
            snprintf(out, sizeof(out),
                     "Length = %d", list_length(l));
        }

        else if (!strcmp(cmd, "add_front") &&
                 !b && number(a, &value)) {

            list_add_to_front(l, value);
            snprintf(out, sizeof(out), "ACK%d", value);
        }

        else if (!strcmp(cmd, "add_back") &&
                 !b && number(a, &value)) {

            list_add_to_back(l, value);
            snprintf(out, sizeof(out), "ACK%d", value);
        }

        else if (!strcmp(cmd, "add_position") &&
                 number(a, &index) &&
                 number(b, &value)) {

            if (index < 1 || index > list_length(l) + 1) {
                strcpy(out, "ACK-1");
            } else {
                list_add_at_index(l, value, index);
                snprintf(out, sizeof(out), "ACK%d", value);
            }
        }

        else if (!strcmp(cmd, "remove_front") && !a) {
            value = list_remove_from_front(l);

            snprintf(out, sizeof(out), "ACK%d", value);
        }

        else if (!strcmp(cmd, "remove_back") && !a) {
            value = list_remove_from_back(l);

            snprintf(out, sizeof(out), "ACK%d", value);
        }

        else if (!strcmp(cmd, "remove_position") &&
                 !b && number(a, &index)) {

            value = list_remove_at_index(l, index);

            snprintf(out, sizeof(out), "ACK%d", value);
        }

        else if (!strcmp(cmd, "get") &&
                 !b && number(a, &index)) {

            value = list_get_elem_at(l, index);

            snprintf(out, sizeof(out), "VALUE = %d", value);
        }

        else {
            strcpy(out, "ERROR: Invalid command or arguments");
        }

        if (send_all(client, out, sizeof(out)) < 0)
            break;
    }

    /* Release memory and close sockets. */
    list_free(l);
    close(client);
    close(server);

    return 0;
}