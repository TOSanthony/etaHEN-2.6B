#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/mman.h>

#include "../shared/platform_kernel.h"

#include "../shared/dynlib.h"
#include "../shared/debug.h"
#include "../shared/server_data.h"
#include "../shared/app_metadata.h"
#include "../shared/app_info.h"
#include "../shared/macro.h"
#include "../shared/memory.h"
#include "../shared/stringid.hpp"

#include "../shared/notify.h"
#include "../shared/proc_rw.h"
#include "../shared/patch_frame_context.h"
#include "patch_reg.hpp"

#include <libgen.h>
#include "patch_user_xml.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>

#include <pthread.h>
#include <pthread_np.h>

#include "../shared/my_assert.h"
#include "../shared/sigqueue.h"

void run_patch(int signo, pid_t pid);

/* etaHEN glue (plugins/neopro/source/main.c): flips the main thread's run flag so
 * run_event_loop() exits and stop_plugin()/neo_core_stop() can unhook ShellCore and
 * restore the GPU/CPU clock + 8 GiB memory overrides before the process exits. This
 * sigaction(SIGTERM) install (sigqueue_subscribe below) replaces main.c's own
 * signal(SIGTERM, ...), so without this call SIGTERM would be swallowed here with no
 * effect and the daemon's later SIGKILL would hit the process mid-hook. */
extern "C" void neo_main_request_stop(void);

static bool quit = false;

/**
 * Callback function invoked by the sigqueue when signals are consumed.
 **/
static void on_signal(const siginfo_t* si)
{
    switch (si->si_signo)
    {
        case SIGUSR1:
        case SIGUSR2:
        {
            run_patch(si->si_signo, si->si_pid);
            break;
        }
        case SIGTERM:
        {
            neo_main_request_stop();
            quit = true;
            break;
        }
    }
}

void setup_main_thread(void)
{
    // initialize the global signal queue
    sigqueue_init();
    sigqueue_subscribe(SIGUSR1);
    sigqueue_subscribe(SIGUSR2);
    sigqueue_subscribe(SIGTERM);

    while (!quit)
    {
        int r = 0;
        perror_on_less_zero(r = sigqueue_consume(&on_signal, 5 * 1000), r);
        if (r < 0)
        {
            break;
        }
    }
    sigqueue_fini();
}

