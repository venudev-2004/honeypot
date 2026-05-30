#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "logger.h"
#include "ftp_honey.h"

#define FTP_PORT 2121
#define BACKLOG  10

static void send_line(int fd, const char *msg) {
    send(fd, msg, strlen(msg), 0);
}

static void *handle_ftp_client(void *arg) {
    client_args_t *c = (client_args_t *)arg;
    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &c->addr.sin_addr, ip, sizeof(ip));
    int port = ntohs(c->addr.sin_port);

    log_event("FTP", ip, port, "CONNECT", "new connection");

    // Realistic FTP banner
    send_line(c->fd, "220-########################################\r\n");
send_line(c->fd, "220-#                                      #\r\n");
send_line(c->fd, "220-#        SECURE FTP SERVER v2.1        #\r\n");
send_line(c->fd, "220-#       Authorized Access Only         #\r\n");
send_line(c->fd, "220-#                                      #\r\n");
send_line(c->fd, "220-########################################\r\n");
send_line(c->fd, "220-\r\n");
send_line(c->fd, "220- WARNING: This system is for authorized\r\n");
send_line(c->fd, "220- users only. All activity is monitored\r\n");
send_line(c->fd, "220- and logged. Unauthorized access will\r\n");
send_line(c->fd, "220- be reported to authorities.\r\n");
send_line(c->fd, "220-\r\n");
send_line(c->fd, "220-+-------- AVAILABLE COMMANDS ----------+\r\n");
send_line(c->fd, "220-| USER <username>  - Enter username    |\r\n");
send_line(c->fd, "220-| PASS <password>  - Enter password    |\r\n");
send_line(c->fd, "220-| QUIT             - Disconnect        |\r\n");
send_line(c->fd, "220-+--------------------------------------+\r\n");
send_line(c->fd, "220-\r\n");
send_line(c->fd, "220 Please authenticate to continue.\r\n");

    char buf[512] = {0};
    char username[128] = {0};

    // Simple command loop — collect USER + PASS then pretend to fail
    for (int round = 0; round < 6; round++) {
        memset(buf, 0, sizeof(buf));
        int n = recv(c->fd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;

        // strip \r\n
        buf[strcspn(buf, "\r\n")] = 0;

        if (strncasecmp(buf, "USER ", 5) == 0) {
            strncpy(username, buf + 5, sizeof(username) - 1);
            log_event("FTP", ip, port, "USERNAME", username);
            send_line(c->fd, "331 Password required\r\n");

        } else if (strncasecmp(buf, "PASS ", 5) == 0) {
            char payload[256];
            snprintf(payload, sizeof(payload), "%s:%s", username, buf + 5);
            log_event("FTP", ip, port, "CREDENTIAL", payload);
            // Always deny — we want them to keep trying
            send_line(c->fd, "530 Login incorrect\r\n");

        } else if (strncasecmp(buf, "QUIT", 4) == 0) {
            send_line(c->fd, "221 Goodbye\r\n");
            break;
        } else {
            log_event("FTP", ip, port, "COMMAND", buf);
            send_line(c->fd, "530 Please login first\r\n");
        }
    }

    log_event("FTP", ip, port, "DISCONNECT", "session ended");
    close(c->fd);
    free(c);
    return NULL;
}

void *ftp_honeypot(void *arg) {
    (void)arg;
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("ftp socket"); return NULL; }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family      = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port        = htons(FTP_PORT)
    };

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("ftp bind"); close(server_fd); return NULL;
    }
    listen(server_fd, BACKLOG);
    printf("[*] Fake FTP listening on port %d\n", FTP_PORT);

    while (1) {
        client_args_t *c = malloc(sizeof(client_args_t));
        socklen_t len = sizeof(c->addr);
        c->fd = accept(server_fd, (struct sockaddr *)&c->addr, &len);
        if (c->fd < 0) { free(c); continue; }

        pthread_t tid;
        pthread_create(&tid, NULL, handle_ftp_client, c);
        pthread_detach(tid);
    }
    return NULL;
}
