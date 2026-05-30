#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "logger.h"
#include "ssh_honey.h"

#define SSH_PORT   2222
#define SSH_BANNER "SSH-2.0-OpenSSH_8.9p1 Ubuntu-3ubuntu0.6\r\n"
#define BACKLOG    10

static void *handle_client(void *arg) {
    client_args_t *c = (client_args_t *)arg;
    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &c->addr.sin_addr, ip, sizeof(ip));
    int port = ntohs(c->addr.sin_port);

    log_event("SSH", ip, port, "CONNECT", "new connection");

    // Send a realistic SSH banner
    send(c->fd, SSH_BANNER, strlen(SSH_BANNER), 0);

    // Read whatever the attacker sends (usually their SSH client version)
    char buf[1024] = {0};
    int n = recv(c->fd, buf, sizeof(buf) - 1, 0);
    if (n > 0) {
        // strip newlines for clean JSON
        for (int i = 0; i < n; i++)
            if (buf[i] == '\r' || buf[i] == '\n') buf[i] = ' ';
        log_event("SSH", ip, port, "CLIENT_VER", buf);
    }

    // Pretend to negotiate, then drop — keep attacker guessing
    sleep(2);
    log_event("SSH", ip, port, "DISCONNECT", "session ended");

    close(c->fd);
    free(c);
    return NULL;
}

void *ssh_honeypot(void *arg) {
    (void)arg;
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("ssh socket"); return NULL; }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family      = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port        = htons(SSH_PORT)
    };

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("ssh bind"); close(server_fd); return NULL;
    }
    listen(server_fd, BACKLOG);
    printf("[*] Fake SSH listening on port %d\n", SSH_PORT);

    while (1) {
        client_args_t *c = malloc(sizeof(client_args_t));
        socklen_t len = sizeof(c->addr);
        c->fd = accept(server_fd, (struct sockaddr *)&c->addr, &len);
        if (c->fd < 0) { free(c); continue; }

        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, c);
        pthread_detach(tid);
    }
    return NULL;
}
