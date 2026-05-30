#include <stdio.h>
#include <pthread.h>
#include <signal.h>
#include "ssh_honey.h"
#include "ftp_honey.h"

static volatile int running = 1;

void handle_sigint(int sig) {
    (void)sig;
    printf("\n[!] Shutting down honeypot...\n");
    running = 0;
}

int main(void) {
    signal(SIGINT, handle_sigint);

    printf("=== Mini Honeypot Starting ===\n");

    pthread_t ssh_tid, ftp_tid;
    pthread_create(&ssh_tid, NULL, ssh_honeypot, NULL);
    pthread_create(&ftp_tid, NULL, ftp_honeypot, NULL);

    pthread_join(ssh_tid, NULL);
    pthread_join(ftp_tid, NULL);

    return 0;
}
