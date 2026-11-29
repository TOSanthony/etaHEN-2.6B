#pragma once

#include <pthread.h>

typedef struct nanodns_service {
    pthread_mutex_t mutex;
    pthread_t thread;
    int initialized;
    int running;
    int thread_created;
} nanodns_service;

int nanodns_service_init(nanodns_service *service);
void nanodns_service_destroy(nanodns_service *service);
int nanodns_service_start(nanodns_service *service);
void nanodns_service_stop(nanodns_service *service);
int nanodns_service_restart(nanodns_service *service);
int nanodns_service_running(nanodns_service *service);
