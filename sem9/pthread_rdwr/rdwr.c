/*

NAME

rdwr -- experiment with pthreads and readers-writers problem

SYNOPSIS

rdwr

DESCRIPTION

A pair of writers writes chars to buffer.
A pair of readers reads chars from buffer.

To eliminate race conditions pthread_rwlock_t rwlock are used
(or aren't used if WITHOUT_RW_LOCK is defined).

Graceful termination is implemented using a shared shutdown flag.

*/

#define _POSIX_C_SOURCE 200112L // strerror_r and rwlock
#define _XOPEN_SOURCE 500 // usleep

#include <stdatomic.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { SIZE = 8 * 120 + 1 };
static char buffer[SIZE] = {};

static atomic_int should_close = 0;

#ifndef WITHOUT_RW_LOCK
static pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;
#endif

static void
exit_on_pthread_error(int rc, const char *msg)
{
    char str[256];
    strerror_r(rc, str, sizeof(str));
    fprintf(stderr, "Fatal Error. %s (rc = %d, str = '%s')\n", msg, rc, str);
    exit(EXIT_FAILURE);
}

void *
wr_start(void *)
{
    while (!should_close) {

        char c = rand();

        if ((('A' <= c) && (c <= 'Z')) || (('a' <= c) && (c <= 'z'))) {

#ifndef WITHOUT_RW_LOCK
            int rc;

            if ((rc = pthread_rwlock_wrlock(&rwlock)) != 0) {
                exit_on_pthread_error(rc, "Writer: pthread_rwlock_wrlock failed");
            }
#endif

            for (int i = 0; i < SIZE - 1; ++i) {
                buffer[i] = c;
            }

#ifndef WITHOUT_RW_LOCK
            if ((rc = pthread_rwlock_unlock(&rwlock)) != 0) {
                exit_on_pthread_error(rc, "Writer: pthread_rwlock_unlock failed");
            }
#endif

            usleep(1E3 * rand() / RAND_MAX);

        }
    }

    return nullptr;
}

void *
rd_start(void *)
{
    for (int count = 0; count < 8; ++count) {

#ifndef WITHOUT_RW_LOCK
        int rc;

        if ((rc = pthread_rwlock_rdlock(&rwlock)) != 0) {
            exit_on_pthread_error(rc, "Reader: pthread_rwlock_rdlock failed");
        }
#endif

        printf("%s\n\n", buffer);

#ifndef WITHOUT_RW_LOCK
        if ((rc = pthread_rwlock_unlock(&rwlock)) != 0) {
            exit_on_pthread_error(rc, "Reader: pthread_rwlock_unlock failed");
        }
#endif

        usleep(1E6 * rand() / RAND_MAX);
    }

    return nullptr;
}

int
main(void)
{
    pthread_t wr1;  // writer 1
    pthread_t wr2;  // writer 2
    pthread_t rd1;  // reader 1
    pthread_t rd2;  // reader 2

    int rc;

    if ((rc = pthread_create(&wr1, nullptr, wr_start, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_create (writer 1) failed");
    }
    if ((rc = pthread_create(&wr2, nullptr, wr_start, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_create (writer 2) failed");
    }
    if ((rc = pthread_create(&rd1, nullptr, rd_start, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_create (reader 1) failed");
    }
    if ((rc = pthread_create(&rd2, nullptr, rd_start, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_create (reader 2) failed");
    }

    if ((rc = pthread_join(rd2, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_join (reader 2) failed");
    }
    if ((rc = pthread_join(rd1, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_join (reader 1) failed");
    }

    should_close = 1;

    if ((rc = pthread_join(wr2, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_join (writer 2) failed");
    }
    if ((rc = pthread_join(wr1, nullptr)) != 0) {
        exit_on_pthread_error(rc, "Main: pthread_join (writer 1) failed");
    }

    return EXIT_SUCCESS;
}
