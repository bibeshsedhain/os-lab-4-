#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>

#define PORT 9001
#define SIZE 1024

/* Send the complete command to the server. */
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

    int fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(fd, (struct sockaddr *)&addr,
                sizeof(addr)) < 0) {

        perror("connect");
        close(fd);
        return 1;
    }

    char buf[SIZE];
    char response[SIZE + 1];

    while (1) {
        printf("Enter Command (or menu): ");
        fflush(stdout);

        if (!fgets(buf, sizeof(buf), stdin))
            break;

        /* Reject commands that exceed the buffer capacity. */
        if (!strchr(buf, '\n') && !feof(stdin)) {
            int c;

            while ((c = getchar()) != '\n' && c != EOF) {
            }

            puts("ERROR: Command too long");
            continue;
        }

        /* Remove newline characters. */
        buf[strcspn(buf, "\r\n")] = '\0';

        /* Remove leading and trailing whitespace. */
        char *cmd = buf + strspn(buf, " \t");

        if (!*cmd)
            continue;

        size_t len = strlen(cmd);

        while (len &&
               (cmd[len - 1] == ' ' ||
                cmd[len - 1] == '\t')) {

            cmd[--len] = '\0';
        }

        if (send_all(fd, cmd, len) < 0) {
            perror("send");
            break;
        }

        if (!strcmp(cmd, "exit"))
            break;

        if (!strcmp(cmd, "menu")) {
            puts(
                "COMMANDS:\n"
                "---------\n"
                "1. print\n"
                "2. get_length\n"
                "3. add_back <value>\n"
                "4. add_front <value>\n"
                "5. add_position <index> <value>\n"
                "6. remove_back\n"
                "7. remove_front\n"
                "8. remove_position <index>\n"
                "9. get <index>\n"
                "10. exit"
            );
        }

        /* Receive the complete server response. */
        size_t used = 0;

        while (used < SIZE) {
            ssize_t n = recv(
                fd,
                response + used,
                SIZE - used,
                0
            );

            if (n < 0 && errno == EINTR)
                continue;

            if (n <= 0)
                break;

            used += (size_t)n;
        }

        if (!used)
            break;

        response[used] = '\0';

        printf("\nSERVER RESPONSE: %s\n", response);

        if (used < SIZE)
            break;
    }

    close(fd);

    return 0;
}