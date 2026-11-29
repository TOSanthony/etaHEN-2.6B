#include "nanodns_service.h"

#include <stddef.h>
#include <string.h>
#include <unistd.h>

#include "nanodns_core.h"

#define LISTENER_READY_WAIT_MS 4000

static void *nanodns_thread_main(void *argument) {
    nanodns_service *service = (nanodns_service *)argument;
    (void)nanodns_run();

    pthread_mutex_lock(&service->mutex);
    service->running = 0;
    pthread_mutex_unlock(&service->mutex);
    return NULL;
}

/* nanodns_run() creates /data/nanodns and its own log/config on first run and can take a
 * moment to open its listeners (slower storage, a still-settling network link): give it a
 * few seconds, same budget as the FTP plugin gives its own listener. */
static int wait_for_listener(nanodns_service *service) {
    for (int waited = 0; waited < LISTENER_READY_WAIT_MS; waited += 50) {
        if (nanodns_is_listening()) return 1;

        pthread_mutex_lock(&service->mutex);
        const int active = service->running;
        pthread_mutex_unlock(&service->mutex);
        if (!active) return 0;
        usleep(50 * 1000);
    }
    return nanodns_is_listening() != 0;
}

int nanodns_service_init(nanodns_service *service) {
    if (!service) return 0;
    memset(service, 0, sizeof(*service));
    if (pthread_mutex_init(&service->mutex, NULL) != 0) return 0;
    service->initialized = 1;
    return 1;
}

void nanodns_service_stop(nanodns_service *service) {
    if (!service || !service->initialized) return;

    pthread_t thread = {0};
    int join_thread = 0;
    pthread_mutex_lock(&service->mutex);
    if (service->thread_created) {
        nanodns_stop();
        thread = service->thread;
        join_thread = 1;
    }
    pthread_mutex_unlock(&service->mutex);

    if (join_thread) pthread_join(thread, NULL);

    pthread_mutex_lock(&service->mutex);
    service->running = 0;
    service->thread_created = 0;
    pthread_mutex_unlock(&service->mutex);
}

void nanodns_service_destroy(nanodns_service *service) {
    if (!service || !service->initialized) return;
    nanodns_service_stop(service);
    pthread_mutex_destroy(&service->mutex);
    memset(service, 0, sizeof(*service));
}

int nanodns_service_start(nanodns_service *service) {
    if (!service || !service->initialized) return 0;
    nanodns_service_stop(service);

    pthread_mutex_lock(&service->mutex);
    service->running = 1;
    const int result = pthread_create(
        &service->thread, NULL, nanodns_thread_main, service);
    if (result == 0) {
        service->thread_created = 1;
    } else {
        service->running = 0;
    }
    pthread_mutex_unlock(&service->mutex);

    if (result != 0 || !wait_for_listener(service)) {
        nanodns_service_stop(service);
        return 0;
    }
    return 1;
}

int nanodns_service_restart(nanodns_service *service) {
    if (!service || !service->initialized) return 0;
    return nanodns_service_start(service);
}

int nanodns_service_running(nanodns_service *service) {
    if (!service || !service->initialized) return 0;
    pthread_mutex_lock(&service->mutex);
    const int running = service->running;
    pthread_mutex_unlock(&service->mutex);
    return running && nanodns_is_listening();
}
