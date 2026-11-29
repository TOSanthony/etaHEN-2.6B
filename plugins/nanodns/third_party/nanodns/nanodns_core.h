#pragma once
/* Thin public surface over nanodns_core.c (vendored from drakmor/nanoDNS, GPLv3), adapted to
 * run as a worker thread inside the nanoDNS plugin instead of its own standalone payload.
 * See nanodns_service.c for the thread that calls these. */

#ifdef __cplusplus
extern "C" {
#endif

/* Blocks until nanodns_stop() is called (or startup fails), serving DNS on port 53 per
 * /data/nanodns/nanodns.ini (created with defaults on first run). Returns 0 on a clean
 * stop, non-zero if it could not start at all. Safe to call again after it returns. */
int nanodns_run(void);

/* Asks the loop inside nanodns_run() to return, the same way SIGINT/SIGTERM would for the
 * standalone payload. */
void nanodns_stop(void);

/* True while nanodns_run() is between start and its final cleanup. */
int nanodns_is_running(void);

/* True once at least one listener (IPv4 and/or IPv6) is actually bound and serving. */
int nanodns_is_listening(void);

#ifdef __cplusplus
}
#endif
