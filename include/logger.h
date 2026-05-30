#ifndef LOGGER_H
#define LOGGER_H

#include <netinet/in.h>

typedef struct {
    int fd;
    struct sockaddr_in addr;
} client_args_t;

void log_event(const char *service, const char *attacker_ip,
               int attacker_port, const char *event_type,
               const char *payload);

#endif

