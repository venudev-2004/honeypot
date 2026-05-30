#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include "logger.h"

#define LOG_PATH "logs/honeypot.log"

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void log_event(const char *service, const char *attacker_ip,
               int attacker_port, const char *event_type,
               const char *payload) {

    time_t now = time(NULL);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%S", gmtime(&now));

    pthread_mutex_lock(&log_mutex);

    FILE *f = fopen(LOG_PATH, "a");
    if (f) {
        fprintf(f,
            "{\"timestamp\":\"%s\",\"service\":\"%s\","
            "\"src_ip\":\"%s\",\"src_port\":%d,"
            "\"event\":\"%s\",\"payload\":\"%s\"}\n",
            timestamp, service, attacker_ip,
            attacker_port, event_type, payload);
        fclose(f);
    }

    pthread_mutex_unlock(&log_mutex);

    // also print to terminal in real time
    printf("[%s] %-4s | %-15s:%-5d | %-12s | %s\n",
           timestamp, service, attacker_ip,
           attacker_port, event_type, payload);
}
