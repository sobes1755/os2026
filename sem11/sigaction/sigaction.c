// #define _POSIX_C_SOURCE 1
#define _GNU_SOURCE

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

static void
handler(int sig)
{
    printf("\nProcess %d caught signal:\n\tsig = %d (\"%s\").\n", getpid(), sig, strsignal(sig));
    return;
}

static void
fpehandler([[maybe_unused]] int sig, siginfo_t *si, [[maybe_unused]] void *ucontext)
{
    printf("\nProcess %d caught signal:\n\tsi_signo = %d (\"%s\"),\n\tsi_code = %d (%s),\n\tsi_addr = %p.\n",
        getpid(), si->si_signo, strsignal(si->si_signo), si->si_code,
        (si->si_code == SI_USER) ? "SI_USER" :
        (si->si_code == FPE_INTDIV) ? "FPE_INTDIV" : "OTHER", si->si_addr);

    if (si->si_code == FPE_INTDIV) {
        exit(EXIT_FAILURE);
    }

    return;
}

[[noreturn]] void
bye(char *msg)
{
    if (errno > 0) {
        fprintf(stderr, "%s (errno = %d, errmsg = \"%s\")!\n", msg, errno, strerror(errno));
    } else {
        fprintf(stderr, "%s!\n", msg);
    }

    exit(EXIT_FAILURE);
}

int
main(void)
{
    struct sigaction sa = {};
    sigemptyset(&sa.sa_mask);

    sa.sa_handler = handler;
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGINT, &sa, NULL) == -1)
        bye("Sigaction (SIGINT) failed");

    sa.sa_handler = handler;
    sa.sa_flags = 0;
    if (sigaction(SIGQUIT, &sa, NULL) == -1)
        bye("Sigaction (SIGQUIT) failed");

    sa.sa_flags = SA_RESTART | SA_SIGINFO;
    sa.sa_sigaction = fpehandler;
    if (sigaction(SIGFPE, &sa, NULL) == -1)
        bye("Sigaction (SIGFPE) failed");

    printf("Process %d is ready to distinguish SIGFPEs.\n", getpid());

    for (;;) {

        int a, b, c;

        printf("Enter a: ");
        scanf("%d", &a);
        printf("Scanned: a = %d.\n", a);
        printf("Enter b: ");
        scanf("%d", &b);
        printf("Scanned: b = %d.\n", b);

        c = a / b;

        printf("Calculated: c = a / b = %d.\n", c);

    }

    return EXIT_SUCCESS;
}
