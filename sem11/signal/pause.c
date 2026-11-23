//#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t caughtQUIT = 0;
static volatile sig_atomic_t caughtINT = 0;

static void
handler(int sig)
{
    // signal(sig, handler);

    if (sig == SIGINT) {
        ++caughtINT;
    } else if (sig == SIGQUIT) {
        ++caughtQUIT;
    }
}

static void
bye(const char *msg)
{
    if (errno > 0) {
        fprintf(stderr, "%s (errno = %d, errmsg = \"%s\")!\n",
                msg, errno, strerror(errno));
    } else {
        fprintf(stderr, "%s!\n", msg);
    }
    exit(EXIT_FAILURE);
}

int
main(void)
{
    if (signal(SIGINT, handler) == SIG_ERR)
        bye("signal(SIGINT) failed");
    if (signal(SIGQUIT, handler) == SIG_ERR)
        bye("signal(SIGQUIT) failed");

    for (;;) {
        pause();

        printf("Process %jd caught %d SIGINTs, %d SIGQUITs.\n",
               (intmax_t)getpid(), caughtINT, caughtQUIT);
    }
}
